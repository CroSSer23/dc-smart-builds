'use strict';
const fs = require('node:fs');
const path = require('node:path');
const zlib = require('node:zlib');
const { createHash } = require('node:crypto');
const { Worker, isMainThread, workerData, parentPort } = require('node:worker_threads');

const heroes = new Set(('arc_warden axe bex crystal_maiden dark_seer dawnbreaker dazzle gyrocopter hoodwink invoker keeper_of_the_light kez kunkka largo legion_commander lina marci mars mirana muerta oracle shredder slark snapfire sniper spirit_breaker techies troll_warlord ursa venomancer void_spirit windrunner').split(' '));
const rooms = new Set(('giga_frog primal_beast undying clown_confluence gaolers holdout_stadium cogliacci cogliacci_transformed bubble_frogs cosmic_horrors melee_clowns cosmic_siphon ranged_clowns stun_frogs cosmic_impale cosmic_tentacle_valley frog_shaman giant_clowns life_stealer_automaton pugna_automaton tidehunter_automaton acrobat splitting_horrors submerge broodmother cosmic_ogre_seals pie_catapults cosmic_tusks frog_mystics jester_archers lich_automaton morphling_automaton sven_automaton rolling_globe player_battle').split(' '));
const summary = /^\[auto\] (win|loss|unknown|crash), round (\?|\d{1,2}), deaths (\d{1,4}), npc_dota_hero_([a-z_]+)$/;
const word = (v,re,max=64) => typeof v==='string' && v.length<=max && re.test(v) ? v : '';
const unit = v => word(v,/^[a-z][a-z0-9_]*$/);
const roomOf = v => { const r = String(v||'').replace(/^(?:combat_\d+|bonus|sideshow|minigame)_/,''); return rooms.has(r) ? r : ''; };

function journal(log, round) {
  const start = log.indexOf('===== SELFPLAY TRACE =====');
  if (start<0 || !round) return;
  const segment = log.slice(start).split('trace flush: game end').slice(0,-1).reverse().find(s=>s.includes(' j_room '));
  if (!segment) return;
  let list = [], shops = [], prev = 0;
  for (const m of segment.matchAll(/ j_(room|shop) ([^\n]*)/g)) {
    if (m[1]==='shop') {
      const x = /^round (\d{1,2}) gold (\d{1,7}) -> (\d{1,7}), .*?bought (\d{1,3})/.exec(m[2]);
      if (x) shops.push([Number(x[1]),Number(x[2])-Number(x[3]),Number(x[4])]);
      continue;
    }
    const x = /^(\w{1,64}) round (\d{1,2}) (.*)/.exec(m[2]);
    if (!x) continue;
    const r = Number(x[2]);
    if (r<prev) list = [], shops = [];
    prev = r;
    list.push(x);
  }
  if (!list.length || Number(list[list.length-1][2])!==round) return;
  const hurt = new Map(), rd = [];
  for (const m of list.slice(-30)) {
    const x = /^dur (\d{1,6})s idle \d+s dmg (\d{1,9}) deaths (\d{1,4}) .*?\| hurt:([^|]*)/.exec(m[3]);
    if (!x) continue;
    const tasks = new Set(Array.from((/\| tasks:([^|]*)/.exec(m[3])||['',''])[1].matchAll(/([a-z_]+) \d+s/g),t=>t[1]));
    const pairs = x[4].split(',').map(h=>/^\s*([a-z][a-z0-9_]{0,63}(?:\/[a-z][a-z0-9_]{0,63})?) (\d{1,9})\s*$/.exec(h)).filter(Boolean);
    if (!pairs.some(y=>tasks.has(y[1])))
      for (const y of pairs) hurt.set(y[1],(hurt.get(y[1])||0)+Number(y[2]));
    rd.push([roomOf(m[1]),Number(m[2]),Number(x[2]),Number(x[3]),Number(x[1])]);
  }
  return {room:roomOf(list[list.length-1][1]), rd:rd.length?rd:undefined, hurt:[...hurt].sort((a,b)=>b[1]-a[1]).slice(0,12), shop:shops.filter(x=>x[0]<=round&&x[1]>=0).slice(-30)};
}

function timeline(run, items) {
  const snaps = run.deaths.filter(d=>Array.isArray(d?.items)&&Number.isFinite(d.time)).map(d=>[Number(d.round)||0,d.time,d.items]);
  if (Number.isFinite(run.items_at)) snaps.push([Number(run.round)||0,run.items_at,items]);
  snaps.sort((a,b)=>a[1]-b[1]);
  const out = [];
  let prev = [];
  for (const [r,t,list] of snaps) {
    const now = [...new Set(list.map(x=>word(x,/^item_[a-z0-9_]+$/)).filter(Boolean))].slice(0,9);
    const add = now.filter(x=>!prev.includes(x)), rem = prev.filter(x=>!now.includes(x));
    if (add.length || rem.length) out.push([r,Math.round(t),add,rem]);
    prev = now;
  }
  return out.slice(-40);
}

const privateKey = /Telegram|Party|Bug Report|TG Key|Server URL|Config Name|Token|Note|[<>\\\u0000-\u001f]/;
const names = a => a.filter(x=>typeof x==='string' && x && x.length<=80 && !/[<>\u0000-\u001f]/.test(x)).slice(0,300).sort();
function setting(text) {
  try {
    const v = JSON.parse(text.replace(/^[+-](?=\[)/,''));
    if (typeof v==='boolean' || Number.isFinite(v)) return v;
    if (Array.isArray(v)) return text[0]==='+' ? {on:names(v)} : text[0]==='-' ? {off:names(v)} : undefined;
    if (!v || typeof v!=='object' || Object.values(v).some(x=>typeof x!=='boolean')) return;
    const on = Object.keys(v).filter(x=>v[x]), off = Object.keys(v).filter(x=>!v[x]);
    return off.length<on.length ? {off:names(off)} : {on:names(on)};
  } catch {}
}
function configs(log) {
  const out = new Map();
  const found = [...log.matchAll(/^\[CarnivalPilot\] config ([0-9a-f]{8}) [^\n]*? \(\d{1,4} settings\): ([^\n]*)/gm)];
  const last = new Set([...new Set(found.map(x=>x[1]).reverse())].slice(0,5));
  for (const [,id,text] of found) {
    if (!last.has(id)) continue;
    if (!out.has(id)) out.set(id,{cut:false,v:new Map()});
    const c = out.get(id);
    if (Buffer.byteLength(text)>=5990) c.cut = true;
    for (const part of text.split('; ')) {
      const k = part.slice(0,Math.max(0,part.indexOf('=')));
      const v = k && k.length<=160 && !privateKey.test(k) ? setting(part.slice(k.length+1)) : undefined;
      if (v===undefined || (!c.v.has(k) && c.v.size>=400)) continue;
      c.v.set(k,c.v.has(k) && JSON.stringify(c.v.get(k))!==JSON.stringify(v) ? null : v);
    }
  }
  return [...out].map(([id,c])=>({id,cut:c.cut,v:[...c.v].filter(x=>x[1]!==null)}));
}
function indexConfigs(folder, budget=25000) {
  const dir = path.join(folder,'.stats','configs'), mark = path.join(dir,'cursor2');
  fs.mkdirSync(dir,{recursive:true});
  const end = Date.now()+budget;
  let last = {at:'',n:0};
  try { last = JSON.parse(fs.readFileSync(mark,'utf8')); } catch {}
  const files = fs.readdirSync(folder).filter(n=>/^\d{8}T\d{6}-[a-f0-9]{6}\.json$/.test(n) && n.slice(0,15)>=last.at).sort();
  const same = at => files.filter(n=>n.startsWith(at)).length;
  if (!files.length || (files[files.length-1].startsWith(last.at) && last.at && files.length===last.n)) return;
  const put = (file,text) => { fs.writeFileSync(file+'.tmp',text,{mode:0o600}); fs.renameSync(file+'.tmp',file); };
  for (const [i,name] of files.entries()) {
    let ok = true;
    try {
      for (const {id,...c} of configs(JSON.parse(fs.readFileSync(path.join(folder,name),'utf8')).log)) {
        const file = path.join(dir,id+'.json');
        const old = fs.existsSync(file) ? JSON.parse(fs.readFileSync(file,'utf8')) : null;
        if (!old || (old.cut && !c.cut) || (old.cut===c.cut && c.v.length>old.v.length)) put(file,JSON.stringify(c));
      }
    } catch { ok = false; }
    const done = i===files.length-1, stop = Date.now()>=end, at = name.slice(0,15);
    if (done || stop || i%100===99) put(mark,JSON.stringify({at,n:done && ok ? same(at) : 0}));
    if (stop) return;
  }
}

function parse(doc) {
  const m = summary.exec(doc.comment);
  if (doc.manual || !m || !heroes.has(m[4]) || doc.hero !== 'npc_dota_hero_' + m[4] || typeof doc.log !== 'string') return;
  const [,result,num,deaths,hero] = m;
  const round = Number(num) || 0;
  const at = Date.parse(doc.at);
  if (!Number.isFinite(at) || round>50) return;
  let pos = doc.log.indexOf('\n');
  if (pos < 0 || doc.log.slice(0,pos).trim() !== '===== RUNS dc_pilot_runs.jsonl =====') return;
  let run;
  while (pos < doc.log.length) {
    let next = doc.log.indexOf('\n',pos+1);
    if (next < 0) next = doc.log.length;
    const l = doc.log.slice(pos+1,next);
    pos = next;
    if (!l.trim()) continue;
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
  const j = journal(doc.log, round);
  const room = roomOf(Number(last.round ?? round) === round ? last.room : '') || j?.room || '';
  const items = (Array.isArray(run.items) ? run.items : []).map(x=>word(x,/^item_[a-z0-9_]+$/)).filter(Boolean).slice(0,9);
  const real = run.deaths.filter(d=>!(d?.minigame===true || d?.context==='minigame' || /^(bonus|sideshow|minigame)_/.test(String(d?.room||''))));
  const dd = real.slice(-40).map(d=>[roomOf(d?.room),unit(d?.source),unit(d?.ability),word(d?.task,/^[a-z][a-z_]*$/,32),Number(d?.round)||0,Math.round(Number(d?.time))||0]);
  const key = word(run.key,/^[\w.:-]+$/,80);
  const mid = word(String(run.match_id ?? ''),/^\w+$/,40);
  const id = createHash('sha256').update(JSON.stringify(key ? ['k',key] : mid ? [hero,run.started,mid] : [hero,run.started])).digest('hex');
  const legacy = createHash('sha256').update(JSON.stringify([hero,run.started])).digest('hex');
  const ver = word(run.version,/^\d{1,3}(?:\.\d{1,4}){1,3}$/,20) || word(doc.version,/^\d{1,3}(?:\.\d{1,4}){1,3}$/,20);
  const out = {id,legacy,at:new Date(at).toISOString().slice(0,16)+'Z',day:new Date(at).toISOString().slice(0,10),hero,level,round,room,result,deaths:real.length,ver,items,dd,it:timeline(run,items),dur:Math.round(Number(run.last))||0};
  if (run.cfg && typeof run.cfg === 'object') {
    const cid = word(run.cfg.id,/^[0-9a-f]{8}$/,8);
    const cname = [...String(run.cfg.name || '').replace(/[\u0000-\u001f]/g,'').trim()].slice(0,40).join('');
    out.cfg = cid || 'none';
    if (cname) out.cfgn = cname;
  }
  if (j?.rd) { out.rd = j.rd; out.hurt = j.hurt; }
  if (j?.shop.length) out.shop = j.shop;
  return out;
}

const honest = x => x.result==='win' && x.level && x.round<14 ? {...x,result:x.round ? 'loss' : 'unknown'} : x;
const decisive = x => x.result==='win' || x.result==='loss';
const better = (a,b) => !b || decisive(a)>decisive(b) || (decisive(a)===decisive(b) && a.at>=b.at);

function index(folder) {
  const data = path.join(folder,'.stats');
  const file = path.join(data,'runs-v6.json');
  const old = ['runs-v5.json','runs-v4.json'].map(n=>path.join(data,n)).find(n=>fs.existsSync(n));
  fs.mkdirSync(data,{recursive:true});
  const saved = fs.existsSync(file) ? JSON.parse(fs.readFileSync(file,'utf8'))
    : old ? {seen:[],entries:JSON.parse(fs.readFileSync(old,'utf8')).entries,migrate:true} : {seen:[],entries:[]};
  const seen = new Set(saved.seen);
  const games = new Map(saved.entries.map(x=>[x.id,x]));
  const files = fs.readdirSync(folder).filter(n=>/^\d{8}T\d{6}-[a-f0-9]{6}\.json$/.test(n)).sort();
  const save = migrate => {
    fs.writeFileSync(file+'.tmp',JSON.stringify({seen:files.filter(n=>seen.has(n)),entries:[...games.values()],migrate}),{mode:0o600});
    fs.renameSync(file+'.tmp',file);
  };
  let changed = false, fresh = 0;
  for (const name of files) {
    if (seen.has(name)) continue;
    if (++fresh % 200 === 0) save(saved.migrate);
    try {
      const meta = path.join(folder,name.replace('.json','.meta.json'));
      if (!fs.existsSync(meta) || summary.test(JSON.parse(fs.readFileSync(meta,'utf8')).comment)) {
        const {legacy,...x} = parse(JSON.parse(fs.readFileSync(path.join(folder,name),'utf8'))) || {};
        if (saved.migrate && legacy !== x.id) games.delete(legacy);
        if (x.id && better(x,games.get(x.id))) games.set(x.id,JSON.parse(JSON.stringify(x)));
      }
      seen.add(name);
      changed = true;
    } catch { console.warn('Stats: unreadable report, will retry'); }
  }
  if (changed || saved.migrate || saved.seen.length !== files.length) save();
  return [...games.values()].sort((a,b)=>a.at<b.at?1:-1).map(({id,...x})=>honest(x));
}

function mount(folder) {
  let body, gz, updated=0, running=false;
  const assets = new Map([['/stats',['index.html','text/html']],['/stats/app.js',['app.js','text/javascript']],['/stats/style.css',['style.css','text/css']]]);
  for (const [name,type] of Object.entries({'portal.css':'text/css','portal.js':'text/javascript','dialogs.css':'text/css','dialogs.js':'text/javascript','midnight.svg':'image/svg+xml','settings.json':'application/json'}))
    assets.set('/stats/'+name,[name,type]);
  const read = name=>fs.readFileSync(path.join(__dirname,name),'utf8');
  const header = read('index.html').replace('<!--GUIDE-->',()=>read('guide.html'));
  const latest = read('../pilot/latest.txt').trim();
  const portal = header.replace('PILOT_VERSION', /^\d+\.\d+\.\d+$/.test(latest) ? 'v'+latest : 'Pilot');
  function refresh() {
    if (running) return;
    const worker = new Worker(__filename,{workerData:{folder},resourceLimits:{maxOldGenerationSizeMb:512}});
    running=true;
    worker.on('message',runs=>{updated=Date.now();body=JSON.stringify({asOf:new Date(updated).toISOString(),runs});gz=zlib.gzipSync(body);});
    worker.on('error',e=>console.warn('Stats index unavailable',e.code||e.message));
    worker.on('exit',()=>{running=false;});
  }
  refresh();
  setInterval(refresh,30000).unref();
  return (req,res,url)=>{
    if (url==='/stats/') url='/stats';
    const cfg = /^\/stats\/config\/([0-9a-f]{8})\.json$/.exec(url);
    if (!assets.has(url) && !cfg && url!=='/stats/data.json') return false;
    res.setHeader('Cache-Control','no-store');
    res.setHeader('X-Content-Type-Options','nosniff');
    res.setHeader('Referrer-Policy','no-referrer');
    res.setHeader('Content-Security-Policy',"default-src 'self'; script-src 'self'; style-src 'self' 'unsafe-inline'; img-src 'self' https://cdn.cloudflare.steamstatic.com https://cdn.akamai.steamstatic.com; object-src 'none'; base-uri 'none'; frame-ancestors 'none'");
    if (!['GET','HEAD'].includes(req.method)) {res.writeHead(405);res.end();return true;}
    if (cfg) {
      fs.readFile(path.join(folder,'.stats','configs',cfg[1]+'.json'),(e,data)=>{
        res.writeHead(!e ? 200 : e.code==='ENOENT' ? 404 : 500,{'Content-Type':'application/json; charset=utf-8'});
        res.end(e ? '{}' : data);
      });
      return true;
    }
    if (assets.has(url)) {
      const [name,type] = assets.get(url);
      res.setHeader('Content-Type',type+'; charset=utf-8');
      if(name==='index.html'){res.end(portal);return true;}
      fs.createReadStream(path.join(__dirname,name)).on('error',()=>{res.statusCode=500;res.end();}).pipe(res);
    } else {
      const ok = body && Date.now()-updated<=100000;
      const zip = ok && /\bgzip\b/.test(req.headers['accept-encoding']||'');
      res.writeHead(ok ? 200:503,{'Content-Type':'application/json','Vary':'Accept-Encoding',...(zip?{'Content-Encoding':'gzip'}:{})});
      res.end(zip ? gz : ok ? body : '{}');
    }
    return true;
  };
}
if (!isMainThread && workerData?.folder) {
  parentPort.postMessage(index(workerData.folder));
  indexConfigs(workerData.folder);
}
module.exports={mount,parse,index,configs,indexConfigs};
