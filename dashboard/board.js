'use strict';

const { randomBytes, scrypt, timingSafeEqual, createHash, createHmac } = require('node:crypto');
const derive = require('node:util').promisify(scrypt);
const { openBoard } = require('./board-db');

const PREFIX = '/stats/api/';
const ACTIONS = new Set(['register', 'login', 'logout', 'post', 'edit', 'vote', 'comment', 'moderate']);
const TTL = 14 * 86400;
const MB = 1024 * 1024;
const canonical = name => name.normalize('NFKC').trim().toLowerCase();
const sha = value => createHash('sha256').update(value).digest();

class BoardError extends Error {
  constructor(status, message) {
    super(message);
    this.status = status;
  }
}

function check(ok, message, status = 400) {
  if (!ok) throw new BoardError(status, message);
}

function field(value = '', label, min = 0, max = 1500, trim = true) {
  check(typeof value === 'string' && value.isWellFormed() && !value.includes('\0'),
    'Некорректное поле «' + label + '».');
  const s = trim ? value.trim() : value;
  const length = s.length <= max * 2 ? [...s].length : Infinity;
  check(length >= min && length <= max, 'Поле «' + label + '» должно содержать от ' + min + ' до ' + max + ' символов.');
  return s;
}

function attachment(value) {
  if (value === undefined) return undefined;
  if (value === '') return null;
  const error = 'Нужен файл PNG, JPEG или WebP размером до 1 МБ.';
  check(typeof value === 'string', error);
  const match = /^data:(image\/(?:png|jpeg|webp));base64,/.exec(value);
  check(match, error);
  const mime = match[1];
  const encoded = value.slice(match[0].length);
  const data = Buffer.from(encoded, 'base64');
  check(data.length <= MB && data.toString('base64') === encoded, error);
  const starts = hex => data.subarray(0, hex.length / 2).equals(Buffer.from(hex, 'hex'));
  if (mime === 'image/png') {
    check(data.length >= 45 && starts('89504e470d0a1a0a0000000d49484452') &&
      data.subarray(-12).toString('hex') === '0000000049454e44ae426082', error);
  } else if (mime === 'image/jpeg') {
    check(starts('ffd8ff') && data.subarray(-2).toString('hex') === 'ffd9', error);
  } else {
    check(data.length >= 20 && starts('52494646') && data.readUInt32LE(4) === data.length - 8 &&
      ['WEBPVP8 ', 'WEBPVP8L', 'WEBPVP8X'].includes(data.toString('latin1', 8, 16)), error);
  }
  return { mime, data };
}

function change(db, action, user, input) {
  check(user, 'Сначала войдите в аккаунт.', 401);
  const id = action === 'post' ? null : input.id;
  if (action !== 'post') {
    check(Number.isSafeInteger(id) && id > 0, 'Некорректный номер публикации.');
    const owner = db.owner(id);
    check(owner, 'Публикация не найдена.', 404);
    if (action === 'edit') check(owner === user.id, 'Редактировать публикацию может только автор.', 403);
  }
  if (action === 'vote') return db.vote(user.id, id);
  if (action === 'comment') return db.comment(user, id, field(input.body, 'Комментарий', 1));
  if (action === 'moderate') {
    check(user.dev, 'Недостаточно прав.', 403);
    const { status, pinned = false } = input;
    check(['new', 'accepted', 'doing', 'done', 'declined'].includes(status), 'Неизвестный статус.');
    check(typeof pinned === 'boolean', 'Некорректный признак закрепления.');
    const reply = field(input.reply, 'Ответ');
    check(status !== 'declined' || reply, 'Укажите причину отклонения.');
    return db.moderate(user.id, id, status, reply, pinned, field(input.version, 'Версия', 0, 30));
  }
  const { type } = input;
  check(['idea', 'bug', 'improvement'].includes(type), 'Неизвестный тип публикации.');
  const min = type === 'bug' ? 1 : 0;
  db.save(user.id, id, [
    field(input.title, 'Заголовок', 5, 110), field(input.body, 'Описание', 10, 4000), type,
    field(input.bugVersion, 'Версия скрипта', min, 30), field(input.steps, 'Шаги', min),
    field(input.expected, 'Ожидаемый результат', min), field(input.actual, 'Фактический результат', min)
  ], attachment(input.image));
}

function secure(req) {
  return !!req.socket.encrypted || req.headers['x-forwarded-proto'] === 'https';
}

function verifyRequest(req) {
  const h = req.headers;
  const error = 'Запрос с другого сайта запрещён.';
  check(h['x-board'] === '1' && (!h['sec-fetch-site'] || ['same-origin', 'none'].includes(h['sec-fetch-site'])), error, 403);
  if (h.origin !== undefined) {
    const scheme = secure(req) ? 'https://' : 'http://';
    check(h.origin.toLowerCase() === scheme + h.host?.toLowerCase(), error, 403);
  }
  check(/^application\/json(?:\s*;|$)/i.test(h['content-type'] || ''), 'Ожидается JSON.', 415);
}

async function body(req, limit) {
  const error = 'Слишком большой запрос.';
  check(Number(req.headers['content-length'] || 0) <= limit, error, 413);
  const chunks = [];
  let size = 0;
  for await (const chunk of req.iterator({ destroyOnReturn: false })) {
    size += chunk.length;
    check(size <= limit, error, 413);
    chunks.push(chunk);
  }
  let input;
  try {
    input = JSON.parse(new TextDecoder('utf-8', { fatal: true }).decode(Buffer.concat(chunks)));
  } catch {
    throw new BoardError(400, 'Не удалось прочитать JSON.');
  }
  check(input && typeof input === 'object' && !Array.isArray(input), 'Ожидается объект JSON.');
  return input;
}

function rateLimiter() {
  const buckets = new Map();
  return (key, max, period = 60000) => {
    const now = Date.now();
    let bucket = buckets.get(key);
    if (!bucket || now >= bucket.until) {
      if (buckets.size >= 10000) buckets.delete(buckets.keys().next().value);
      bucket = { count: 0, until: now + period };
      buckets.set(key, bucket);
    }
    check(++bucket.count <= max, 'Слишком много запросов. Повторите позже.', 429);
  };
}

function json(res, status, data) {
  res.setHeader('Content-Type', 'application/json; charset=utf-8');
  res.statusCode = status;
  res.end(JSON.stringify(data));
}

/**
 * @param {string} reports
 * @returns {(req: import('node:http').IncomingMessage, res: import('node:http').ServerResponse, url: string | URL) => boolean}
 */
function mount(reports) {
  const db = openBoard(reports);
  const devs = new Set((process.env.BOARD_DEVS || '').split(/[,;\s]+/).filter(Boolean).map(canonical));
  const admin = process.env.BOARD_ADMIN_PASSWORD || '';
  const enabled = [...admin].length >= 10 && [...admin].length <= 128;
  const limit = rateLimiter();
  let running = 0;

  function digest(token) {
    if (!token) return '';
    if (token.startsWith('a.')) return enabled ? createHmac('sha256', admin).update(token).digest('hex') : '';
    return sha(token).toString('hex');
  }

  function identity(account) {
    if (!account) return null;
    return { id: account.id, name: account.name, dev: account.canonical === 'admin' || devs.has(account.canonical) };
  }

  async function authenticate(input, register, old, ip, req, res) {
    const name = field(input.name, 'Имя', 3, 24).normalize('NFKC');
    check(/^[a-zA-Zа-яА-ЯёЁ0-9_.-]{3,24}$/u.test(name) && /[a-zA-Zа-яА-ЯёЁ0-9]/u.test(name),
      'Используйте русские или латинские буквы, цифры, точку, дефис и подчёркивание.');
    const key = canonical(name);
    const password = field(input.password, 'Пароль', 10, 128, false);
    const isAdmin = key === 'admin';
    const account = db.account(key);
    if (register) {
      check(!isAdmin && !devs.has(key) && !account, 'Имя занято или зарезервировано.', 409);
      limit('register:' + ip, 10, 3600000);
    }
    const denied = 'Неверное имя или пароль.';
    let credentials = account;
    if (isAdmin) {
      check(enabled && timingSafeEqual(sha(password), sha(admin)), denied, 401);
    } else {
      check(running < 3, 'Сервер занят. Повторите позже.', 429);
      const salt = account?.salt ?? randomBytes(16);
      let hash;
      running++;
      try {
        hash = await derive(password, salt, 64, { N: 32768, r: 8, p: 3, maxmem: 64 * MB });
      } finally {
        running--;
      }
      if (register) credentials = { name, canonical: key, salt, hash };
      else check(account && timingSafeEqual(hash, account.hash), denied, 401);
    }
    if (res.destroyed) return null;
    const token = (isAdmin ? 'a.' : 'u.') + randomBytes(32).toString('hex');
    const user = db.signIn(credentials, old, digest(token), Date.now() + TTL * 1000);
    check(user, 'Имя уже занято.', 409);
    cookie(req, res, token);
    return identity(user);
  }

  function cookie(req, res, token) {
    res.setHeader('Set-Cookie', 'board_sid=' + token + '; Path=' + PREFIX +
      '; HttpOnly; SameSite=Strict; Max-Age=' + (token ? TTL : 0) + (secure(req) ? '; Secure' : ''));
  }

  async function handle(req, res, route) {
    res.setHeader('Cache-Control', 'no-store');
    res.setHeader('X-Content-Type-Options', 'nosniff');
    res.setHeader('Cross-Origin-Resource-Policy', 'same-origin');
    const image = /^image\/([1-9]\d*)$/.exec(route);
    const read = route === 'board' || image;
    check(read || ACTIONS.has(route), 'Адрес не найден.', 404);
    check(req.method === (read ? 'GET' : 'POST'), 'Метод не поддерживается.', 405);
    if (image) {
      const id = Number(image[1]);
      const file = Number.isSafeInteger(id) && db.image(id);
      check(file, 'Изображение не найдено.', 404);
      res.setHeader('Content-Type', file.mime);
      res.setHeader('Content-Security-Policy', "default-src 'none'; sandbox");
      return res.end(file.data);
    }
    const token = /(?:^|;\s*)board_sid=([au]\.[0-9a-f]{64})(?:;|$)/.exec(req.headers.cookie || '')?.[1];
    const old = digest(token);
    let user;
    if (read) user = identity(db.session(old));
    else {
      verifyRequest(req);
      const ip = req.socket.remoteAddress;
      const auth = route === 'register' || route === 'login';
      limit((auth ? 'auth:' : 'write:') + ip, auth ? 30 : 180);
      const input = await body(req, route === 'post' || route === 'edit' ? 1500000 : 20000);
      if (auth) user = await authenticate(input, route === 'register', old, ip, req, res);
      else if (route === 'logout') {
        db.logout(old);
        cookie(req, res, '');
        user = null;
      } else {
        user = identity(db.session(old));
        if (user) limit(route + ':' + user.id, route === 'post' ? 10 : 60);
        change(db, route, user, input);
      }
    }
    if (!res.destroyed) json(res, 200, db.snapshot(user));
  }

  return (req, res, url) => {
    const path = typeof url === 'string' ? url.split('?')[0] : url.pathname;
    if (!path.startsWith(PREFIX)) return false;
    handle(req, res, path.slice(PREFIX.length)).catch(err => {
      if (!req.complete) req.resume();
      if (res.destroyed || res.headersSent) return;
      if (err instanceof BoardError) json(res, err.status, { error: err.message });
      else {
        console.error('Ошибка доски', err.code || err.name);
        json(res, 500, { error: 'Внутренняя ошибка доски.' });
      }
    });
    return true;
  };
}

module.exports = { mount };
