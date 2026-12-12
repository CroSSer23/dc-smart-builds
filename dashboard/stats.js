'use strict';
const fs = require('node:fs');
const path = require('node:path');
const { createHash } = require('node:crypto');
const { Worker, isMainThread, workerData, parentPort } = require('node:worker_threads');

const heroes = new Set(('arc_warden axe bex crystal_maiden dark_seer dawnbreaker dazzle gyrocopter hoodwink invoker keeper_of_the_light kez kunkka largo legion_commander lina marci mars mirana muerta oracle shredder slark snapfire sniper spirit_breaker techies troll_warlord ursa venomancer void_spirit windrunner').split(' '));
const rooms = new Set(('giga_frog primal_beast undying clown_confluence gaolers holdout_stadium cogliacci cogliacci_transformed bubble_frogs cosmic_horrors melee_clowns cosmic_siphon ranged_clowns stun_frogs cosmic_impale cosmic_tentacle_valley frog_shaman giant_clowns life_stealer_automaton pugna_automaton tidehunter_automaton acrobat splitting_horrors submerge broodmother cosmic_ogre_seals pie_catapults cosmic_tusks frog_mystics jester_archers lich_automaton morphling_automaton sven_automaton rolling_globe player_battle').split(' '));
const summary = /^\[auto\] (win|loss), round (\?|\d{1,2}), deaths (\d{1,4}), npc_dota_hero_([a-z_]+)$/;
function parse(doc) {
  const m = summary.exec(doc.comment);
  if (doc.manual || !m || !heroes.has(m[4]) || doc.hero !== 'npc_dota_hero_' + m[4] || typeof doc.log !== 'string') return;
  const [,result,num,deaths,hero] = m;
  const round = Number(num) || 0;
  const at = Date.parse(doc.at);
  if (!Number.isFinite(at) || round>50) return;
  const lines = doc.log.slice(0,1050000).split('\n');
  if (lines[0].trim() !== '===== RUNS dc_pilot_runs.jsonl =====') return;
  let run;
  for (const l of lines.slice(1)) {
    if (!l.startsWith('{')) break;
    let x;
    try { x = JSON.parse(l); } catch { continue; }
    if (x.hero === doc.hero && x.result === result && String(x.round ?? '?') === num &&
        Array.isArray(x.deaths) && x.deaths.length === Number(deaths)) run = x;
  }
  if (!run || !Number.isSafeInteger(run.started) || run.started < 1 ||
      String(run.match_id || '').startsWith('test_') || run.damage_source === 'Test') return;
  const difficulty = Number(run.difficulty);
  const level = Number.isInteger(difficulty) && difficulty>=1 && difficulty<=100 ? difficulty : 0;
  const last = run.last_alive || {};
  let room = Number(last.round ?? round) === round ? last.room : '';
  if (!room && round) {
    const start = doc.log.indexOf('===== SELFPLAY TRACE =====');
    if (start>=0) {
      const tail = doc.log.slice(start).split('trace flush: game end');
      const segment = tail.slice(0,-1).reverse().find(s=>s.includes(' j_room '));
      const matches = segment?.matchAll(/ j_room (\w+) round (\d+) /g);
      const lastRoom = matches && Array.from(matches).pop();
      if (lastRoom && Number(lastRoom[2])===round) room = lastRoom[1];
    }
  }
  room = String(room || '').replace(/^(?:combat_\d+|bonus|sideshow|minigame)_/,'');
  if (!rooms.has(room)) room = '';
  const id = createHash('sha256').update(JSON.stringify([hero,run.started,run.first ?? null])).digest('hex');
  return {id,day:new Date(at).toISOString().slice(0,10),hero,level,round,room,result};
}

function aggregate(entries) {
  const groups = new Map();
  for (const {day,hero,level,round,room,result} of entries) {
    const key = [day,hero,level,round,room].join(':');
    if (!groups.has(key)) groups.set(key,{day,hero,level,round,room,w:0,l:0});
    groups.get(key)[result==='win'?'w':'l']++;
  }
  return Array.from(groups.values());
}

function index(folder) {
  const data = path.join(folder,'.stats');
  const file = path.join(data,'runs-v1.json');
  fs.mkdirSync(data,{recursive:true});
  const saved = fs.existsSync(file) ? JSON.parse(fs.readFileSync(file,'utf8')) : {seen:[],entries:[]};
  const seen = new Set(saved.seen);
  const games = new Map(saved.entries.map(x=>[x.id,x]));
  const files = fs.readdirSync(folder).filter(n=>/^\d{8}T\d{6}-[a-f0-9]{6}\.json$/.test(n)).sort();
  let changed = false;
  for (const name of files) {
    if (seen.has(name)) continue;
    try {
      const meta = path.join(folder,name.replace('.json','.meta.json'));
      if (!fs.existsSync(meta) || summary.test(JSON.parse(fs.readFileSync(meta,'utf8')).comment)) {
        const x = parse(JSON.parse(fs.readFileSync(path.join(folder,name),'utf8')));
        if (x && !games.has(x.id)) games.set(x.id,x);
      }
      seen.add(name);
      changed = true;
    } catch { console.warn('Stats: unreadable report, will retry'); }
  }
  if (changed || saved.seen.length !== files.length) {
    fs.writeFileSync(file+'.tmp',JSON.stringify({seen:files.filter(n=>seen.has(n)),entries:[...games.values()]}),{mode:0o600});
    fs.renameSync(file+'.tmp',file);
  }
  return aggregate(games.values());
}

function mount(folder) {
  let body, updated=0, running=false;
  const assets = new Map([['/stats',['index.html','text/html']],['/stats/app.js',['app.js','text/javascript']],['/stats/style.css',['style.css','text/css']]]);
  function refresh() {
    if (running) return;
    const worker = new Worker(__filename,{workerData:{folder}});
    running=true;
    worker.on('message',rows=>{updated=Date.now();body=JSON.stringify({asOf:new Date(updated).toISOString(),rows});});
    worker.on('error',()=>console.warn('Stats index unavailable'));
    worker.on('exit',()=>{running=false;});
  }
  refresh();
  setInterval(refresh,30000).unref();
  return (req,res,url)=>{
    if (url==='/stats/') url='/stats';
    if (!assets.has(url) && url!=='/stats/data.json') return false;
    res.setHeader('Cache-Control','no-store');
    res.setHeader('X-Content-Type-Options','nosniff');
    res.setHeader('Referrer-Policy','no-referrer');
    res.setHeader('Content-Security-Policy',"default-src 'self'; script-src 'self'; style-src 'self' 'unsafe-inline'; img-src 'self' https://cdn.cloudflare.steamstatic.com https://cdn.akamai.steamstatic.com; object-src 'none'; base-uri 'none'; frame-ancestors 'none'");
    if (!['GET','HEAD'].includes(req.method)) {res.writeHead(405);res.end();return true;}
    if (assets.has(url)) {
      const [name,type] = assets.get(url);
      res.setHeader('Content-Type',type+'; charset=utf-8');
      fs.createReadStream(path.join(__dirname,name)).on('error',()=>{res.statusCode=500;res.end();}).pipe(res);
    } else {
      const stale = Date.now()-updated>100000;
      res.writeHead(body && !stale ? 200:503,{'Content-Type':'application/json'});
      res.end(body || '{}');
    }
    return true;
  };
}
if (!isMainThread && workerData?.folder) parentPort.postMessage(index(workerData.folder));
module.exports={mount,parse,index,aggregate};
