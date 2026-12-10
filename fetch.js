const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');
const unflatten = require('./unflatten.js');

const BASE = 'https://battlepass.ru/dota2/temnyy-karnaval/balagan-bezumiya/geroi';
const OUT = process.argv[2] || path.join(process.env.APPDATA, 'vRbhTYRd', 'assets', 'data', 'dc_smart_builds.json');
const ALIAS = { timbersaw: 'shredder', windranger: 'windrunner', 'bex-and-bogg': 'bex' };

function get(url) {
  for (let k = 0; k < 4; k++) {
    try {
      const body = execFileSync('curl.exe', ['-s', '--retry', '3', '-A', 'Mozilla/5.0', url], { maxBuffer: 64 << 20 }).toString('utf8');
      if (body.length > 1000) return body;
    } catch (e) {}
    Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, 1500);
  }
  throw new Error('fetch failed ' + url);
}

const ids = list => (list || []).map(x => x && x.id).filter(Boolean);
const pick = list => (list || []).filter(x => x && x.id).map(x => ({ id: x.id, pct: x.pct, lift: x.lift }));
const augs = list => (list || []).filter(x => x && x.id).map(x => ({ id: x.id, target: x.target, pct: x.pct }));

const index = get(BASE);
const slugs = [...new Set([...index.matchAll(/balagan-bezumiya\/geroi\/([a-z-]+)"/g)].map(m => m[1]))];
const heroes = {};
let asc = null;
for (const slug of slugs) {
  const raw = JSON.parse(get(`${BASE}/${slug}/__data.json?x-sveltekit-invalidated=001`));
  const node = raw.nodes.find(n => n && n.type === 'data' && n.data && n.data[0] && n.data[0].hero !== undefined);
  if (!node) continue;
  const o = unflatten(node.data);
  const mv = o.metaView || {};
  if (!mv.builds || !mv.builds.length) continue;
  asc = asc || mv.ascName;
  const npc = 'npc_dota_hero_' + (ALIAS[slug] || slug.replace(/-/g, '_'));
  heroes[npc] = {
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
}
const doc = { source: BASE, difficulty: asc, generated: new Date().toISOString(), heroes };
fs.mkdirSync(path.dirname(OUT), { recursive: true });
fs.writeFileSync(OUT, JSON.stringify(doc));
console.log('heroes', Object.keys(heroes).length, 'builds', Object.values(heroes).reduce((a, h) => a + h.builds.length, 0), '->', OUT, fs.statSync(OUT).size, 'bytes');