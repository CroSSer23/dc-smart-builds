'use strict';

const assert = require('node:assert/strict');
const { fork } = require('node:child_process');
const { randomBytes } = require('node:crypto');
const { once } = require('node:events');
const fs = require('node:fs');
const { createServer } = require('node:http');
const os = require('node:os');
const path = require('node:path');

const password = randomBytes(16).toString('hex');
const admin = { name: 'admin', password: randomBytes(18).toString('hex') };
const idea = {
  title: 'Поиск по версии', body: 'Добавьте фильтр по версии исправления.',
  type: 'idea', bugVersion: '', steps: '', expected: '', actual: ''
};
const bug = {
  ...idea, type: 'bug', title: 'Сброс фильтра', body: 'При обновлении сбрасывается фильтр.',
  bugVersion: '1.4.0', steps: 'Обновить страницу',
  expected: 'Фильтр сохраняется', actual: 'Показаны все записи'
};
const png = 'data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mNk+A8AAQUBAScY42YAAAAASUVORK5CYII=';
const decision = { status: 'accepted', pinned: true, reply: 'Добавим фильтр', version: '' };

// У mount нет метода закрытия SQLite. Завершение процесса освобождает базу и на Windows.
function serve(dir) {
  const route = require('./board').mount(dir);
  const server = createServer((req, res) => {
    const handled = route(req, res, new URL(req.url, 'http://127.0.0.1'));
    assert.equal(typeof handled, 'boolean');
    if (!handled) res.writeHead(404).end();
  });
  process.on('disconnect', () => server.close());
  server.listen(0, '127.0.0.1', () => process.send(server.address().port));
}

async function fixture(t) {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'dc-board-'));
  let child, base;
  async function stop() {
    if (!child || child.exitCode !== null || child.signalCode !== null) return;
    const exited = once(child, 'exit');
    child.kill();
    await exited;
  }
  t.after(async () => {
    await stop();
    fs.rmSync(dir, { recursive: true, force: true, maxRetries: 3 });
  });
  async function restart() {
    await stop();
    const env = { ...process.env, BOARD_ADMIN_PASSWORD: admin.password };
    delete env.NODE_TEST_CONTEXT;
    child = fork(__filename, ['--board-server', dir], { env, execArgv: [] });
    const port = await new Promise((resolve, reject) => {
      const timer = setTimeout(() => reject(new Error('Сервер не запустился')), 10000);
      child.once('error', reject);
      child.once('exit', code => {
        clearTimeout(timer);
        reject(new Error('Сервер завершился с кодом ' + code));
      });
      child.once('message', value => {
        clearTimeout(timer);
        resolve(value);
      });
    });
    base = 'http://127.0.0.1:' + port + '/stats/api/';
  }
  await restart();

  function client() {
    const cookies = new Map();
    async function request(action, data, marker = true) {
      const headers = {};
      if (cookies.size) headers.cookie = [...cookies.values()].join('; ');
      const options = { headers, signal: AbortSignal.timeout(5000), redirect: 'error' };
      if (data !== undefined) {
        options.method = 'POST';
        headers['content-type'] = 'application/json';
        if (marker) headers['X-Board'] = '1';
        options.body = typeof data === 'string' ? data : JSON.stringify(data);
      }
      const res = await fetch(base + action, options);
      for (const cookie of res.headers.getSetCookie()) {
        const pair = cookie.split(';')[0];
        cookies.set(pair.split('=')[0], pair);
      }
      return res;
    }
    async function send(action = 'board', data) {
      const res = await request(action, data);
      const board = await res.json();
      assert.ok(res.ok, action + ' ' + res.status + ' ' + board.error);
      assert.ok(Array.isArray(board.posts));
      assert.ok(board.user === null ||
        (typeof board.user.name === 'string' && typeof board.user.dev === 'boolean'));
      return board;
    }
    async function invalid(action, data, marker) {
      const res = await request(action, data, marker);
      const result = await res.json();
      assert.ok(res.status >= 400 && res.status < 500, action + ' ' + res.status);
      assert.match(result.error, /[а-яё]/i, action);
    }
    return { request, send, invalid };
  }
  async function register(name) {
    const user = client();
    const board = await user.send('register', { name, password });
    assert.deepEqual(board.user, { name, dev: false });
    return user;
  }
  async function developer() {
    const dev = client();
    assert.deepEqual((await dev.send('login', admin)).user, { name: 'admin', dev: true });
    return dev;
  }
  return { client, register, developer, restart };
}

function only(board) {
  assert.equal(board.posts.length, 1);
  return board.posts[0];
}

function checkDate(value) {
  assert.match(value, /^\d{4}-\d\d-\d\dT/);
  assert.ok(Number.isFinite(Date.parse(value)));
}

if (process.argv[2] === '--board-server' && process.send) {
  serve(process.argv[3]);
} else {
  const test = require('node:test');

  test('Пустая доска, регистрация, вход, выход и защита роли разработчика', async t => {
    const { client, register } = await fixture(t);
    const guest = client();
    assert.deepEqual(await guest.send(), { user: null, posts: [] });
    await guest.invalid('register', { name: 'admin', password });
    await guest.invalid('login', { name: 'admin', password });
    const user = await register('Mira');
    await guest.invalid('register', { name: 'Mira', password });
    assert.equal((await user.send('logout', {})).user, null);
    assert.equal((await user.send()).user, null);
    await user.invalid('post', idea);
    await user.invalid('login', { name: 'Mira', password: password + 'x' });
    assert.equal((await user.send()).user, null);
    const board = await user.send('login', { name: 'Mira', password });
    assert.deepEqual(board.user, { name: 'Mira', dev: false });
    assert.equal((await guest.send()).user, null);
  });

  test('Права гостя, автора и другого пользователя, обязательный X-Board', async t => {
    const { client, register } = await fixture(t);
    const author = await register('Mira');
    const other = await register('Oleg');
    const guest = client();
    await author.invalid('post', idea, false);
    const post = only(await author.send('post', idea));
    const { id } = post;
    assert.ok(Number.isInteger(id));
    checkDate(post.created);
    assert.equal(post.author, 'Mira');
    assert.equal(post.status, 'new');
    assert.equal(post.pinned, false);
    assert.equal(post.image, false);
    assert.equal(post.type, 'idea');
    assert.equal(post.title, idea.title);
    assert.equal(post.body, idea.body);
    const edit = { ...idea, id, title: 'Фильтр версий', type: 'improvement' };
    for (const [action, data] of Object.entries({
      post: idea, edit, vote: { id }, comment: { id, body: 'Поддерживаю' },
      moderate: { id, ...decision }
    })) await guest.invalid(action, data);
    await other.invalid('edit', edit);
    await author.invalid('moderate', { id, ...decision });
    await other.invalid('vote', { id }, false);
    assert.deepEqual(only(await author.send()), post);
    const updated = only(await author.send('edit', edit));
    assert.equal(updated.title, edit.title);
    assert.equal(updated.type, edit.type);
    assert.equal(updated.id, id);
    assert.equal(updated.author, post.author);
    assert.equal(updated.created, post.created);
    assert.equal(only(await guest.send()).title, edit.title);
  });

  test('Голоса независимы для пользователей и публикаций, повторный голос снимается', async t => {
    const { client, register } = await fixture(t);
    const author = await register('Mira');
    const a = await register('Oleg');
    const b = await register('Anna');
    const { id } = only(await author.send('post', idea));
    const posts = (await author.send('post', bug)).posts;
    assert.equal(posts.length, 2);
    const second = posts.find(p => p.id !== id).id;
    function check(board, votes, voted) {
      const p = board.posts.find(item => item.id === id);
      assert.deepEqual([p.votes, p.voted], [votes, voted]);
      const other = board.posts.find(item => item.id === second);
      assert.deepEqual([other.votes, other.voted], [0, false]);
    }
    check(await a.send('vote', { id }), 1, true);
    check(await b.send(), 1, false);
    check(await b.send('vote', { id }), 2, true);
    check(await client().send(), 2, false);
    check(await a.send('vote', { id }), 1, false);
    check(await b.send(), 1, true);
  });

  test('Комментарии, роли, история решений и голоса сохраняются после перезапуска', async t => {
    const { client, register, developer, restart } = await fixture(t);
    const author = await register('Mira');
    const reader = await register('Oleg');
    const dev = await developer();
    const initial = only(await author.send('post', idea));
    const { id } = initial;
    await reader.send('vote', { id });
    await reader.send('comment', { id, body: 'Поддерживаю' });
    const post = only(await dev.send('comment', { id, body: 'Уточните версию' }));
    assert.equal(post.comments.length, 2);
    for (const [name, role, body] of [['Oleg', false, 'Поддерживаю'], ['admin', true, 'Уточните версию']]) {
      const comment = post.comments.find(c => c.author === name);
      checkDate(comment.created);
      assert.equal(comment.dev, role);
      assert.equal(comment.body, body);
    }
    await dev.invalid('moderate', { id, ...decision, status: 'declined', reply: '   ' });
    assert.deepEqual(only(await dev.send()), post);
    const changes = [
      decision,
      { status: 'doing', pinned: true, reply: 'Проверяем поиск', version: '' },
      { status: 'done', pinned: false, reply: 'Готово', version: '1.4.2' }
    ];
    let current = post;
    for (const change of changes) {
      current = only(await dev.send('moderate', { id, ...change }));
      for (const field of ['status', 'version', 'pinned']) assert.equal(current[field], change[field]);
    }
    assert.equal(current.history.length, initial.history.length + changes.length);
    for (const { status, reply, version } of changes) {
      const event = current.history.find(h => h.status === status);
      checkDate(event.created);
      assert.deepEqual([event.author, event.reply, event.version], ['admin', reply, version]);
    }
    assert.deepEqual(current.comments, post.comments);
    await restart();
    assert.deepEqual(only(await client().send()), current);
    const board = await client().send('login', { name: 'Oleg', password });
    assert.deepEqual(only(board), { ...current, voted: true, votes: 1 });
  });

  test('Отклонение сохраняет публичную причину', async t => {
    const { register, developer, client } = await fixture(t);
    const author = await register('Mira');
    const { id } = only(await author.send('post', idea));
    const dev = await developer();
    const reply = 'Такой фильтр уже есть';
    await dev.send('moderate', { id, status: 'declined', reply, pinned: false, version: '' });
    const post = only(await client().send());
    assert.equal(post.status, 'declined');
    assert.equal(post.history.find(h => h.status === 'declined').reply, reply);
  });

  test('Поля бага, получение, сохранение и удаление скриншота', async t => {
    const { client, register } = await fixture(t);
    const author = await register('Mira');
    const guest = client();
    const post = only(await author.send('post', { ...bug, image: png }));
    const { id } = post;
    for (const key of Object.keys(bug)) assert.equal(post[key], bug[key]);
    assert.equal(post.image, true);
    async function checkImage() {
      const res = await guest.request('image/' + id);
      assert.equal(res.status, 200);
      assert.match(res.headers.get('content-type'), /^image\/png\b/);
      assert.deepEqual(Buffer.from(await res.arrayBuffer()), Buffer.from(png.split(',')[1], 'base64'));
    }
    await checkImage();
    const edit = { ...bug, id, steps: 'Нажать кнопку обновления' };
    const changed = only(await author.send('edit', edit));
    assert.equal(changed.steps, edit.steps);
    assert.equal(changed.image, true);
    await checkImage();
    assert.equal(only(await author.send('edit', { ...edit, image: '' })).image, false);
    const missing = await guest.request('image/' + id);
    assert.equal(missing.status, 404);
    await missing.arrayBuffer();
  });

  test('Неверный JSON, длины полей, типы, обязательные сведения о баге и формат изображения', async t => {
    const { client, register } = await fixture(t);
    const guest = client();
    const chars = n => 'a'.repeat(n);
    for (const name of ['ab', chars(25)]) await guest.invalid('register', { name, password });
    for (const n of [9, 129]) await guest.invalid('register', { name: 'Mira', password: chars(n) });
    const user = await register('Mira');
    await user.invalid('post', '{');
    const oversized = Buffer.alloc(1024 * 1024 + 1);
    Buffer.from(png.split(',')[1], 'base64').copy(oversized);
    for (const patch of [
      { title: chars(4) }, { title: chars(111) }, { body: chars(9) },
      { body: chars(4001) }, { type: 'other' }, { title: '      ' },
      { image: 'data:text/plain;base64,SGVsbG8=' },
      { image: 'data:image/png;base64,' + oversized.toString('base64') }
    ]) await user.invalid('post', { ...idea, ...patch });
    for (const field of ['bugVersion', 'steps', 'expected', 'actual']) {
      await user.invalid('post', { ...bug, [field]: '' });
      await user.invalid('post', { ...bug, [field]: chars(field === 'bugVersion' ? 31 : 1501) });
    }
    assert.deepEqual((await user.send()).posts, []);
  });

  test('Допустимые границы длины включены, текст не обрезается', async t => {
    const { client, developer } = await fixture(t);
    const author = client();
    await author.send('register', { name: 'Max', password: password.slice(0, 10) });
    const reader = client();
    await reader.send('register', { name: 'a'.repeat(24), password: password.repeat(4) });
    const min = { ...idea, title: 'Поиск', body: 'я'.repeat(10) };
    const { id } = only(await author.send('post', min));
    const long = 'я'.repeat(1500);
    const version = '1'.repeat(30);
    const max = {
      ...bug, title: 'я'.repeat(110), body: 'я'.repeat(4000),
      steps: long, expected: long, actual: long, bugVersion: version
    };
    const edited = only(await author.send('edit', { ...max, id }));
    for (const key of Object.keys(max)) assert.equal(edited[key], max[key]);
    const commented = only(await reader.send('comment', { id, body: long }));
    assert.equal(commented.comments[0].body, long);
    const dev = await developer();
    const done = only(await dev.send('moderate', { id, status: 'done', reply: long, version, pinned: false }));
    assert.equal(done.version, version);
    assert.equal(done.history.find(h => h.status === 'done').reply, long);
  });

  test('Ошибки изменений не портят запись, комментарии и историю', async t => {
    const { register, developer } = await fixture(t);
    const author = await register('Mira');
    const dev = await developer();
    const post = only(await author.send('post', idea));
    const { id } = post;
    const long = 'я'.repeat(1501);
    await author.invalid('edit', { id, ...idea, title: 'нет' });
    await author.invalid('edit', { id, ...idea, type: 'bug' });
    for (const body of ['  ', long]) await author.invalid('comment', { id, body });
    for (const patch of [{ status: 'unknown' }, { reply: long }, { version: '1'.repeat(31) }]) {
      await dev.invalid('moderate', { id, ...decision, ...patch });
    }
    const missing = id + 100;
    await author.invalid('vote', { id: missing });
    await author.invalid('comment', { id: missing, body: 'Комментарий' });
    await author.invalid('edit', { id: missing, ...idea });
    await dev.invalid('moderate', { id: missing, ...decision });
    assert.deepEqual(only(await author.send()), post);
  });
}
