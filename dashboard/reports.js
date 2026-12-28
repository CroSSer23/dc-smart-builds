'use strict';
const fs = require('node:fs');
const path = require('node:path');

const RAW = /^\d{8}T\d{6}-[a-f0-9]{6}\.json$/;
const json = (file, none) => { try { return JSON.parse(fs.readFileSync(file, 'utf8')); } catch { return none; } };

function counted(folder) {
  const seen = json(path.join(folder, '.stats', 'runs-v6.json'), {}).seen || [];
  const cursor = json(path.join(folder, '.stats', 'configs', 'cursor2'), { at: '', n: 0 });
  return new Set(seen.filter(n => n.slice(0, 15) < cursor.at || (n.slice(0, 15) === cursor.at && cursor.n > 0)));
}

function clear(folder, { version = '', keepManual = false, until = '' } = {}) {
  const ready = counted(folder);
  const out = { removed: 0, waiting: 0 };
  const list = fs.existsSync(folder) ? fs.readdirSync(folder).filter(n => RAW.test(n) && n.slice(0, -5) <= until) : [];
  const picked = [];
  for (const name of list) {
    const meta = path.join(folder, name.replace('.json', '.meta.json'));
    const r = json(meta, null) || json(path.join(folder, name), {});
    if ((version && r.version !== version) || (keepManual && !String(r.comment || '').startsWith('[auto]'))) continue;
    if (ready.has(name)) picked.push([path.join(folder, name), meta]); else out.waiting++;
  }
  if (!picked.length) return out;
  const stats = path.join(folder, '.stats', 'runs-v6.json');
  fs.copyFileSync(stats, stats + '.backup');
  for (const [file, meta] of picked) {
    fs.rmSync(file, { force: true });
    fs.rmSync(meta, { force: true });
    out.removed++;
  }
  return out;
}

const newest = (a, b) => b.localeCompare(a, 'en', { numeric: true });
const sameSite = h => {
  if (h['sec-fetch-site'] && h['sec-fetch-site'] !== 'same-origin') return false;
  try { return new URL(h.origin).host === h.host; } catch { return false; }
};

module.exports = { clear, counted, newest, sameSite };
