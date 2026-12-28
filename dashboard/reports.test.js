'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs'), path = require('node:path'), os = require('node:os');
const { spawn } = require('node:child_process');
const { index, indexConfigs } = require('./stats');
const { clear, newest, sameSite } = require('./reports');

const hero = 'npc_dota_hero_axe';
const name = n => '20261212T1000' + n + '-aaaaaa';
function folder(t) {
  const d = fs.mkdtempSync(path.join(os.tmpdir(), 'cp-reports-'));
  t.after(() => fs.rmSync(d, { recursive: true, force: true }));
  return d;
}
function put(d, n, version, manual) {
  const run = { hero, started: 1797100000 + n, key: 'run-' + n, difficulty: 5, result: 'loss', round: 14, deaths: [{}], version: version.replace('pilot-', '') };
  const doc = { at: '2026-12-12T10:00:' + n + 'Z', hero, version, manual: !!manual, comment: manual ? 'stuck at the gate' : '[auto] loss, round 14, deaths 1, ' + hero,
    log: '===== RUNS dc_pilot_runs.jsonl =====\n' + JSON.stringify(run) + '\n\n[CarnivalPilot] config 0000000' + (n % 10) + ' x (1 settings): A=true\n' };
  fs.writeFileSync(path.join(d, name(n) + '.json'), JSON.stringify(doc));
  const { log, ...meta } = doc;
  fs.writeFileSync(path.join(d, name(n) + '.meta.json'), JSON.stringify(meta));
}
const count = d => { const rows = index(d); indexConfigs(d); return rows; };
const left = d => fs.readdirSync(d).filter(n => /^\d.*(?<!meta)\.json$/.test(n)).map(n => n.slice(13, 15));

test('clearing every report keeps the statistics and the saved settings', t => {
  const d = folder(t);
  put(d, 11, 'pilot-1.5.9'); put(d, 12, 'pilot-1.6.0'); put(d, 13, 'pilot-1.6.0', true);
  const rows = count(d);
  assert.equal(rows.length, 2);
  assert.deepEqual(clear(d, { until: name(13) }), { removed: 3, waiting: 0 });
  assert.deepEqual(fs.readdirSync(d), ['.stats']);
  assert.deepEqual(count(d), rows);
  assert.equal(fs.readdirSync(path.join(d, '.stats', 'configs')).filter(n => n.endsWith('.json')).length, 3);
  assert.ok(fs.existsSync(path.join(d, '.stats', 'runs-v6.json.backup')));
  put(d, 14, 'pilot-1.6.0');
  assert.equal(count(d).length, 3);
});
test('a report the statistics have not counted yet is never deleted', t => {
  const d = folder(t);
  put(d, 11, 'pilot-1.6.0');
  assert.deepEqual(clear(d, { until: name(99) }), { removed: 0, waiting: 1 });
  index(d);
  assert.deepEqual(clear(d, { until: name(99) }), { removed: 0, waiting: 1 }, 'settings are not read yet');
  indexConfigs(d);
  put(d, 12, 'pilot-1.6.0');
  assert.deepEqual(clear(d, { until: name(99) }), { removed: 1, waiting: 1 });
  assert.deepEqual(left(d), ['12']);
  assert.equal(count(d).length, 2);
});
test('one version, manual complaints and later reports can be kept', t => {
  const d = folder(t);
  put(d, 11, 'pilot-1.5.9'); put(d, 12, 'pilot-1.6.0'); put(d, 13, 'pilot-1.6.0', true); put(d, 14, 'pilot-1.6.0');
  count(d);
  assert.equal(clear(d, {}).removed, 0);
  assert.equal(clear(d, { version: 'pilot-1.6.0', keepManual: true, until: name(13) }).removed, 1);
  assert.deepEqual(left(d), ['11', '13', '14']);
});
test('versions go from the newest and foreign pages are refused', () => {
  assert.deepEqual(['pilot-1.5.9', 'pilot-1.6.0', 'pilot-1.5.12'].sort(newest), ['pilot-1.6.0', 'pilot-1.5.12', 'pilot-1.5.9']);
  assert.ok(sameSite({ origin: 'https://a.b', host: 'a.b', 'sec-fetch-site': 'same-origin' }));
  for (const h of [{ host: 'a.b' }, { host: 'a.b', origin: 'null' }, { host: 'a.b', origin: 'https://evil.c' }, { host: 'a.b', origin: 'https://a.b', 'sec-fetch-site': 'cross-site' }]) assert.ok(!sameSite(h));
});
test('the admin page filters by version and clears only what it shows', async t => {
  const d = folder(t), port = 20000 + process.pid % 20000, at = 'http://127.0.0.1:' + port;
  put(d, 11, 'pilot-1.5.9'); put(d, 12, 'pilot-1.6.0'); put(d, 13, 'pilot-1.6.0" onx="');
  count(d);
  const p = spawn(process.execPath, ['-e', 'globalThis.fetch=async()=>{throw Error("off")};require(process.argv[1])', path.join(__dirname, '../server.js')],
    { env: { ...process.env, PORT: port, REPORTS_DIR: d, REPORTS_PASS: 'test-only', CACHE_FILE: path.join(d, 'cache.txt') }, stdio: ['ignore', 'pipe', 'inherit'] });
  try {
    await new Promise(done => p.stdout.on('data', x => String(x).includes('listening') && done()));
    const auth = { Authorization: 'Basic ' + Buffer.from('a:test-only').toString('base64') };
    const get = async q => (await fetch(at + '/reports' + q, { headers: auth })).text();
    const post = (body, headers) => fetch(at + '/reports/clear', { method: 'POST', redirect: 'manual', body: new URLSearchParams(body), headers });
    const page = await get('?version=pilot-1.6.0');
    assert.ok(page.includes(name(12)) && !page.includes(name(11)) && page.includes('Очистить pilot-1.6.0 (1)'));
    assert.ok(!(await get('')).includes('1.6.0" onx="'));
    const form = { version: 'pilot-1.6.0', until: name(12) };
    assert.equal((await post(form, { Origin: at })).status, 401);
    assert.equal((await post(form, { ...auth, Origin: 'https://evil.example' })).status, 403);
    assert.equal((await post(form, auth)).status, 403);
    assert.equal(left(d).length, 3);
    const ok = await post(form, { ...auth, Origin: at });
    assert.equal(ok.status, 303);
    assert.equal(ok.headers.get('location'), '/reports?removed=1&waiting=0');
    assert.deepEqual(left(d), ['11', '13']);
  } finally {
    await new Promise(done => { p.once('exit', done); p.kill(); });
  }
});
