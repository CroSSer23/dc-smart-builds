const http = require('http');
const fs = require('fs');
const path = require('path');
const unflatten = require('./unflatten.js');

const BASE = 'https://battlepass.ru/dota2/temnyy-karnaval/balagan-bezumiya/geroi';
const PORT = Number(process.env.PORT || 3000);
const REFRESH_MS = Number(process.env.REFRESH_MIN || 20) * 60000;
const CACHE = process.env.CACHE_FILE || path.join(__dirname, 'data', 'dc_smart_builds.json');
const ALIAS = { timbersaw: 'shredder', windranger: 'windrunner', 'bex-and-bogg': 'bex' };
const FILES = { '/fetch.js': true, '/unflatten.js': true };
const PILOT = { '/pilot/latest.txt': true, '/pilot/carnival_pilot.lua': true, '/pilot/manifest.txt': true, '/pilot/weights.txt': true, '/pilot/carnival_pilot_weights.txt': true };
const UA = { 'User-Agent': 'Mozilla/5.0 (dc-smart-builds)' };

let body = fs.existsSync(CACHE) ? fs.readFileSync(CACHE) : null;
let state = { ok: !!body, at: body ? fs.statSync(CACHE).mtime.toISOString() : null, error: null, heroes: 0 };

const sleep = ms => new Promise(r => setTimeout(r, ms));

async function get(url, json) {
  for (let k = 0; k < 4; k++) {
    try {
      const r = await fetch(url, { headers: UA, signal: AbortSignal.timeout(20000) });
      if (r.ok) return json ? await r.json() : await r.text();
    } catch (e) {}
    await sleep(1500 * (k + 1));
  }
  throw new Error('fetch failed ' + url);
}

const ids = list => (list || []).map(x => x && x.id).filter(Boolean);
const pick = list => (list || []).filter(x => x && x.id).map(x => ({ id: x.id, pct: x.pct, lift: x.lift }));
const augs = list => (list || []).filter(x => x && x.id).map(x => ({ id: x.id, target: x.target, pct: x.pct }));

async function build() {
  const index = await get(BASE, false);
  const slugs = [...new Set([...index.matchAll(/balagan-bezumiya\/geroi\/([a-z-]+)"/g)].map(m => m[1]))];
  const heroes = {};
  let asc = null;
  for (const slug of slugs) {
    const raw = await get(`${BASE}/${slug}/__data.json?x-sveltekit-invalidated=001`, true);
    const node = raw.nodes.find(n => n && n.type === 'data' && n.data && n.data[0] && n.data[0].hero !== undefined);
    if (!node) continue;
    const o = unflatten(node.data);
    const mv = o.metaView || {};
    if (!mv.builds || !mv.builds.length) continue;
    asc = asc || mv.ascName;
    heroes['npc_dota_hero_' + (ALIAS[slug] || slug.replace(/-/g, '_'))] = {
      name: o.hero && o.hero.nameEn,
      games: mv.n,
      pass: mv.pass,
      builds: mv.builds.map(b => ({
        id: b.id, name: b.name, share: b.share, pass: b.pass, delta: b.delta, n: b.n, verdict: b.verdict,
        boots: b.boots && b.boots.id ? { id: b.boots.id, pct: b.boots.pct } : null,
        items: pick(b.items),
        openers: ids(b.openers),
        core: augs(b.core),
        secondary: augs(b.secondary),
        generic: augs(b.generic),
        start: ids(b.start),
        souvenirs: ids(b.souvenirs),
      })),
    };
    await sleep(400);
  }
  if (Object.keys(heroes).length < 5) throw new Error('too few heroes: ' + Object.keys(heroes).length);
  return { source: BASE, difficulty: asc, generated: new Date().toISOString(), heroes };
}

async function refresh() {
  try {
    const doc = await build();
    const next = Buffer.from(JSON.stringify(doc));
    fs.mkdirSync(path.dirname(CACHE), { recursive: true });
    fs.writeFileSync(CACHE, next);
    body = next;
    state = { ok: true, at: doc.generated, error: null, heroes: Object.keys(doc.heroes).length };
    console.log('refreshed', state.heroes, 'heroes', next.length, 'bytes');
  } catch (e) {
    state.error = String(e && e.message || e);
    console.error('refresh failed', state.error);
  }
}


const crypto = require('crypto');
const { clear, newest, sameSite } = require('./dashboard/reports.js');
const REPORTS = process.env.REPORTS_DIR || path.join(__dirname, 'data', 'reports');
const PASS = process.env.REPORTS_PASS || '';
const MAX_BODY = Number(process.env.REPORTS_MAX_MB || 20) * 1024 * 1024;
const TTL_MS = Number(process.env.REPORTS_TTL_DAYS || 7) * 86400000;
const lastPost = new Map();

const esc = s => String(s == null ? '' : s).replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' })[c]);

function authed(req) {
  if (!PASS) return false;
  const h = req.headers.authorization || '';
  if (!h.startsWith('Basic ')) return false;
  const dec = Buffer.from(h.slice(6), 'base64').toString();
  const i = dec.indexOf(':');
  if (i < 0) return false;
  const pw = dec.slice(i + 1);
  const a = Buffer.from(pw || ''), b = Buffer.from(PASS);
  return a.length === b.length && crypto.timingSafeEqual(a, b);
}

function listReports() {
  if (!fs.existsSync(REPORTS)) return [];
  const names = fs.readdirSync(REPORTS);
  const metas = new Set(names.filter(n => n.endsWith('.meta.json')));
  return names.filter(n => n.endsWith('.json') && !n.endsWith('.meta.json')).sort().reverse().map(n => {
    const id = n.slice(0, -5);
    const src = metas.has(id + '.meta.json') ? id + '.meta.json' : n;
    try { const r = JSON.parse(fs.readFileSync(path.join(REPORTS, src), 'utf8')); return { id, ...r }; } catch (e) { return null; }
  }).filter(Boolean);
}

function pruneReports() {
  if (!fs.existsSync(REPORTS)) return;
  const cut = Date.now() - TTL_MS;
  let n = 0;
  for (const name of fs.readdirSync(REPORTS)) {
    const p = path.join(REPORTS, name);
    try { if (fs.statSync(p).mtimeMs < cut) { fs.unlinkSync(p); n++; } } catch (e) {}
  }
  if (n) console.log('pruned', n, 'report files older than', TTL_MS / 86400000, 'days');
}
pruneReports();
setInterval(pruneReports, 6 * 3600000);

function postReport(req, res) {
  const ip = String(req.headers['x-forwarded-for'] || req.socket.remoteAddress || '').split(',').pop().trim();
  const t = Date.now();
  if (t - (lastPost.get(ip) || 0) < 20000) { console.log('report rejected 429', ip.replace(/\d+$/, 'x')); res.writeHead(429); return res.end('{"error":"too fast"}'); }
  if (lastPost.size > 5000) for (const [k, v] of lastPost) if (t - v >= 20000) lastPost.delete(k);
  lastPost.set(ip, t);
  let size = 0; const chunks = [];
  req.on('data', c => { size += c.length; if (size > MAX_BODY) { console.log('report rejected 413', size); res.writeHead(413); res.end('{"error":"too big"}'); req.destroy(); } else chunks.push(c); });
  req.on('end', () => {
    if (size > MAX_BODY) return;
    let r;
    try { r = JSON.parse(Buffer.concat(chunks).toString('utf8')); } catch (e) { console.log('report rejected bad json', size, String(e.message).slice(0, 120)); res.writeHead(400); return res.end('{"error":"bad json"}'); }
    const comment = String(r.comment || '').slice(0, 4000).trim();
    if (!comment) { console.log('report rejected empty comment', size); res.writeHead(400); return res.end('{"error":"empty comment"}'); }
    const id = new Date(t).toISOString().replace(/[-:]/g, '').replace(/\..*/, '') + '-' + crypto.randomBytes(3).toString('hex');
    const doc = { at: new Date(t).toISOString(), manual: /dc-bugreport/i.test(req.headers['user-agent'] || ''), comment, version: String(r.version || '').slice(0, 40), hero: String(r.hero || '').slice(0, 80), state: String(r.state || '').slice(0, 200), log: String(r.log || '').slice(0, MAX_BODY), done: false };
    try {
      fs.mkdirSync(REPORTS, { recursive: true });
      fs.writeFileSync(path.join(REPORTS, id + '.json'), JSON.stringify(doc));
      const { log, ...meta } = doc;
      fs.writeFileSync(path.join(REPORTS, id + '.meta.json'), JSON.stringify({ ...meta, size: log.length }));
    } catch (e) { res.writeHead(500); return res.end('{"error":"write failed"}'); }
    console.log('report', id, doc.hero, comment.slice(0, 80));
    res.writeHead(200, { 'Content-Type': 'application/json' });
    res.end(JSON.stringify({ ok: true, id }));
  });
}

function splitLog(log) {
  const out = { runs: '', debug: '', trace: '' };
  let rest = String(log || '');
  const th = '===== SELFPLAY TRACE =====';
  const ti = rest.indexOf(th);
  if (ti >= 0) { out.trace = rest.slice(ti + th.length).replace(/^\n/, ''); rest = rest.slice(0, ti); }
  const rh = '===== RUNS dc_pilot_runs.jsonl =====';
  if (rest.startsWith(rh)) {
    const lines = rest.slice(rh.length).replace(/^\n/, '').split('\n');
    let k = 0;
    while (k < lines.length && lines[k].startsWith('{')) k++;
    out.runs = lines.slice(0, k).join('\n');
    rest = lines.slice(k).join('\n');
  }
  out.debug = rest.replace(/^\n+/, '').replace(/\n+$/, '');
  return out;
}
const PARTS = { runs: 'dc_pilot_runs.jsonl', debug: 'debug.log', trace: 'dc_selfplay_trace.log' };

function clearPage(req, res) {
  if (req.method !== 'POST' || !sameSite(req.headers)) { res.writeHead(403); return res.end('forbidden'); }
  let text = '';
  req.on('data', c => { text += c; if (text.length > 2000) req.destroy(); });
  req.on('end', () => {
    const form = new URLSearchParams(text), version = form.get('version') || '';
    let done;
    try { done = clear(REPORTS, { version, keepManual: form.has('keep'), until: form.get('until') || '' }); }
    catch (e) { console.error('reports clear failed', e.message); res.writeHead(500); return res.end('clear failed'); }
    console.log('reports cleared', version || 'all', done.removed, 'waiting', done.waiting);
    res.writeHead(303, { Location: '/reports?' + new URLSearchParams(done) });
    res.end();
  });
}

function adminPage(req, res, url) {
  if (!authed(req)) { res.writeHead(401, { 'WWW-Authenticate': 'Basic realm="reports"' }); return res.end('auth required'); }
  const query = new URL(req.url, 'http://x').searchParams;
  const version = query.get('version') || '';
  const back = version ? '?version=' + encodeURIComponent(version) : '';
  if (url === '/reports/clear') return clearPage(req, res);
  const m = url.match(/^\/reports\/([\w-]+)(\/(log|done|runs|debug|trace))?$/);
  if (m) {
    const file = path.join(REPORTS, m[1] + '.json');
    if (!fs.existsSync(file)) { res.writeHead(404); return res.end(); }
    let r;
    try { r = JSON.parse(fs.readFileSync(file, 'utf8')); } catch (e) { res.writeHead(500); return res.end('corrupt report'); }
    if (PARTS[m[3]]) {
      const part = splitLog(r.log)[m[3]];
      res.writeHead(200, { 'Content-Type': 'text/plain; charset=utf-8', 'Content-Disposition': 'attachment; filename=' + m[1] + '_' + PARTS[m[3]] });
      return res.end(part);
    }
    if (m[3] === 'log') { res.writeHead(200, { 'Content-Type': 'text/plain; charset=utf-8', 'Content-Disposition': 'attachment; filename=' + m[1] + '.log' }); return res.end(r.log); }
    if (m[3] === 'done' && req.method === 'POST') {
      r.done = !r.done;
      fs.writeFileSync(file, JSON.stringify(r));
      const { log, ...meta } = r;
      fs.writeFileSync(path.join(REPORTS, m[1] + '.meta.json'), JSON.stringify({ ...meta, size: log.length }));
      res.writeHead(303, { Location: '/reports' + back });
      return res.end();
    }
    const sp = splitLog(r.log);
    const links = Object.keys(PARTS).map(k => '<a href=/reports/' + m[1] + '/' + k + '>' + PARTS[k] + '</a> (' + Math.round(sp[k].length / 1024) + ' KB)').join(' &middot; ');
    const secs = Object.keys(PARTS).filter(k => sp[k]).map(k => '<h3>' + PARTS[k] + ' <small>(last 40 KB)</small></h3><pre>' + esc(sp[k].slice(-40000)) + '</pre>').join('');
    res.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8' });
    return res.end('<meta charset=utf-8><title>' + m[1] + '</title><style>body{font:14px system-ui;margin:24px;background:#111;color:#ddd}pre{white-space:pre-wrap;background:#1b1b1b;padding:12px;max-height:480px;overflow:auto}a{color:#8cf}</style><a href=/reports>&larr; all</a><h2>' + esc(r.at) + ' ' + esc(r.hero) + ' v' + esc(r.version) + '</h2><p><b>' + esc(r.comment) + '</b></p><p>' + esc(r.state) + '</p><p>' + links + ' &middot; <a href=/reports/' + m[1] + '/log>all in one</a> (' + Math.round(r.log.length / 1024) + ' KB)</p>' + secs);
  }
  const all = listReports();
  const count = new Map();
  for (const r of all) count.set(r.version, (count.get(r.version) || 0) + 1);
  const shown = version ? all.filter(r => r.version === version) : all;
  const manual = shown.filter(r => !r.comment.startsWith('[auto]')).length;
  const note = query.has('removed') ? '<p>Удалено: ' + (Number(query.get('removed')) || 0) + '. Статистика сохранена.' + (Number(query.get('waiting')) ? ' Ещё не посчитаны и оставлены: ' + Number(query.get('waiting')) + ', повторите через минуту.' : '') + '</p>' : '';
  const filter = '<form><select name=version onchange="this.form.submit()"><option value="">Все версии (' + all.length + ')</option>' + [...count].sort((a, b) => newest(a[0], b[0])).filter(x => x[0]).map(([v, n]) => '<option value="' + esc(v) + '"' + (v === version ? ' selected' : '') + '>' + esc(v) + ' (' + n + ')</option>').join('') + '</select></form>';
  const wipe = shown.length ? '<form method=post action=/reports/clear onsubmit="return confirm(\'Удалить показанные репорты? Вернуть их нельзя. Статистика на /stats останется.\')"><input type=hidden name=version value="' + esc(version) + '"><input type=hidden name=until value="' + shown[0].id + '"><button>' + (version ? 'Очистить ' + esc(version) : 'Очистить все') + ' (' + shown.length + ')</button>' + (manual ? ' <label><input type=checkbox name=keep value=1> оставить ручные жалобы (' + manual + ')</label>' : '') + '</form>' : '';
  const rows = shown.map(r => '<tr style="opacity:' + (r.done ? .45 : 1) + '"><td>' + esc(r.at.replace('T', ' ').slice(0, 16)) + '</td><td>' + esc(r.hero) + '</td><td>' + esc(r.version) + '</td><td><a href=/reports/' + r.id + '>' + esc(r.comment.slice(0, 140)) + '</a></td><td><form method=post action="/reports/' + r.id + '/done' + esc(back) + '"><button>' + (r.done ? 'reopen' : 'fixed') + '</button></form></td></tr>').join('');
  res.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8' });
  res.end('<meta charset=utf-8><title>Bug reports</title><style>body{font:14px system-ui;margin:24px;background:#111;color:#ddd}td{padding:6px 10px;border-bottom:1px solid #333;vertical-align:top}a{color:#8cf}.bar{display:flex;flex-wrap:wrap;gap:16px;align-items:center;margin:12px 0}select,button{font:inherit;color:inherit;background:#222;border:1px solid #444;border-radius:4px;padding:4px 8px}</style><h2>Bug reports</h2>' + note + '<div class=bar>' + filter + wipe + '</div><table>' + rows + '</table>');
}

const servePilot = require('./dashboard/pilot.js').mount(path.join(__dirname, 'pilot'));
const serveBoard = require('./dashboard/board.js').mount(REPORTS);
const serveStats = require('./dashboard/stats.js').mount(REPORTS);
http.createServer((req, res) => {
  const url = (req.url || '/').split('?')[0];
  if (serveBoard(req, res, url)) return;
  if (serveStats(req, res, url)) return;
  if (url === '/dc_smart_builds.json' || url === '/report') console.log('hit', req.method, url, String(req.headers['x-forwarded-for'] || req.socket.remoteAddress || '').split(',').pop().trim().replace(/\d+$/, 'x'), String(req.headers['user-agent'] || '').slice(0, 40));
  if (url === '/report' && req.method === 'POST') return postReport(req, res);
  if (url === '/reports' || url.startsWith('/reports/')) return adminPage(req, res, url);
  if (url === '/health') {
    res.writeHead(200, { 'Content-Type': 'application/json' });
    return res.end(JSON.stringify(state));
  }
  if (url === '/') {
    res.writeHead(200, { 'Content-Type': 'text/plain; charset=utf-8' });
    return res.end(['Dark Carnival Smart Build data', '', '/dc_smart_builds.json  builds (refresh every ' + REFRESH_MS / 60000 + ' min, last ' + state.at + ')', '/fetch.js  local updater: node fetch.js [out.json]', '/unflatten.js  helper for fetch.js', '/health  status', ''].join('\n'));
  }
  if (PILOT[url]) return servePilot(req, res, url);
  if (FILES[url]) {
    res.writeHead(200, { 'Content-Type': 'text/javascript; charset=utf-8', 'Content-Disposition': 'inline; filename=' + url.slice(1) });
    return res.end(fs.readFileSync(path.join(__dirname, url.slice(1))));
  }
  if (url === '/dc_smart_builds.json') {
    if (!body) {
      res.writeHead(503, { 'Content-Type': 'application/json', 'Retry-After': '60' });
      return res.end(JSON.stringify({ error: 'not ready', state }));
    }
    res.writeHead(200, { 'Content-Type': 'application/json; charset=utf-8', 'Cache-Control': 'public, max-age=300', 'Access-Control-Allow-Origin': '*' });
    return res.end(body);
  }
  res.writeHead(404);
  res.end();
}).listen(PORT, () => console.log('listening', PORT));

refresh();
setInterval(refresh, REFRESH_MS);