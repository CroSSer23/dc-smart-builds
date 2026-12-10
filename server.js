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

http.createServer((req, res) => {
  const url = (req.url || '/').split('?')[0];
  if (url === '/health') {
    res.writeHead(200, { 'Content-Type': 'application/json' });
    return res.end(JSON.stringify(state));
  }
  if (url === '/') {
    res.writeHead(200, { 'Content-Type': 'text/plain; charset=utf-8' });
    return res.end(['Dark Carnival Smart Build data', '', '/dc_smart_builds.json  builds (refresh every ' + REFRESH_MS / 60000 + ' min, last ' + state.at + ')', '/fetch.js  local updater: node fetch.js [out.json]', '/unflatten.js  helper for fetch.js', '/health  status', ''].join('\n'));
  }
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