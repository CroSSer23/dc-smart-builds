'use strict';
const fs = require('node:fs');
const path = require('node:path');

const fnv32 = buf => {
  let h = 2166136261;
  for (const b of buf) h = Math.imul(h ^ b, 16777619) >>> 0;
  return h.toString(16).padStart(8, '0');
};

function scriptManifest(dir) {
  const lua = fs.readFileSync(path.join(dir, 'carnival_pilot.lua'));
  return fs.readFileSync(path.join(dir, 'latest.txt'), 'utf8').trim() + ' ' + lua.length + ' ' + fnv32(lua) + '\n';
}
function weightsManifest(dir) {
  const w = fs.readFileSync(path.join(dir, 'carnival_pilot_weights.txt'));
  const head = /^carnival_weights (\d+) (\d+)\s/.exec(w.subarray(0, 64).toString('latin1'));
  if (!head) throw Error('bad weights');
  return [head[1], head[2], w.length, fnv32(w)].join(' ') + '\n';
}

function mount(dir) {
  return (req, res, url) => {
    let out;
    try {
      if (url === '/pilot/manifest.txt') {
        out = Buffer.from(scriptManifest(dir));
      } else if (url === '/pilot/weights.txt') {
        out = Buffer.from(weightsManifest(dir));
      } else {
        out = fs.readFileSync(path.join(dir, path.basename(url)));
      }
    } catch (e) { res.writeHead(404); return res.end(); }
    const q = new URL(req.url, 'http://x').searchParams;
    const big = url.endsWith('.lua') || url.endsWith('_weights.txt');
    const part = big && q.has('from');
    if (part) {
      const from = Math.max(0, parseInt(q.get('from'), 10) || 0);
      const len = Math.min(1 << 20, Math.max(4096, parseInt(q.get('len'), 10) || 262144));
      let end = Math.min(out.length, from + len);
      if (end < out.length) { const nl = out.lastIndexOf(10, end - 1); if (nl >= from) end = nl + 1; }
      out = out.subarray(Math.min(from, out.length), end);
    }
    res.writeHead(200, { 'Content-Type': part ? 'application/octet-stream' : 'text/plain; charset=utf-8', 'Cache-Control': 'no-cache', 'Content-Length': out.length });
    if (big) {
      const t0 = Date.now();
      res.on('close', () => console.log('pilot', url.endsWith('.lua') ? 'script' : 'weights', res.writableFinished ? 'sent' : 'aborted', part ? 'part ' + q.get('from') : 'full', out.length, (Date.now() - t0) + 'ms', String(req.headers['accept-encoding'] || '-').slice(0, 30), String(req.headers['user-agent'] || '-').slice(0, 40)));
    }
    res.end(out);
  };
}

module.exports = { mount, fnv32, scriptManifest, weightsManifest };

if (require.main === module) {
  const dir = path.join(__dirname, '../pilot');
  fs.writeFileSync(path.join(dir, 'manifest.txt'), scriptManifest(dir));
  fs.writeFileSync(path.join(dir, 'weights.txt'), weightsManifest(dir));
}
