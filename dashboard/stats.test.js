'use strict';
const test=require('node:test');
const assert=require('node:assert/strict');
const fs=require('node:fs'), path=require('node:path'), os=require('node:os');
const {parse,index,configs,indexConfigs}=require('./stats');
const hero='npc_dota_hero_shredder';
const run={hero,started:1797100000,first:49.1,difficulty:'5',result:'loss',round:14,deaths:[{}],last_alive:{room:'combat_15_cogliacci',round:14}};
const doc=(runs=[run])=>({
  hero, at:'2026-12-12T19:40:00Z', comment:'[auto] loss, round 14, deaths 1, '+hero,
  log:'===== RUNS dc_pilot_runs.jsonl =====\n'+runs.map(x=>JSON.stringify(x)).join('\n')+'\n\nPRIVATE\n===== SELFPLAY TRACE =====\n'
});
test('one result from last matching run only',()=>{
  const a=parse(doc([{...run,difficulty:1},run,{...run,difficulty:2,round:15}]));
  assert.equal(a.level,5);
  assert.equal(a.round,14);
  assert.equal(a.room,'cogliacci');
  assert.equal(a.hero,'shredder');
  assert.equal(parse(doc([{...run,result:'win'}])),undefined);
  assert.equal(parse(doc([{...run,deaths:[]}])),undefined);
});
test('manual, unrelated and synthetic reports cannot count',()=>{
  for(const change of [{manual:true},{comment:'review'},{hero:'npc_dota_hero_axe'},{log:'bad'}])
    assert.equal(parse({...doc(),...change}),undefined);
  for(const result of ['active','reload','safe_leave']){
    const r=doc([{...run,result}]);r.comment=r.comment.replace('loss',result);
    assert.equal(parse(r),undefined);
  }
  assert.equal(parse(doc([{...run,match_id:'test_1'}])),undefined);
});
test('unknown room and difficulty are not imputed',()=>{
  const r=doc([{...run,difficulty:0,last_alive:{room:'private_text'}}]);
  assert.equal(parse(r).room,'');
  assert.equal(parse(r).level,0);
  const z=doc([{...run,last_alive:null}]);
  z.log+='[SelfPlay] 200 j_room combat_15_cogliacci round 14 dur 60s\n[SelfPlay] 201 trace flush: game end\n';
  assert.equal(parse(z).room,'cogliacci');
});
test('unknown and crash runs kept for the feed',()=>{
  const r=doc([{...run,result:'crash',version:'1.3.0'}]);r.comment=r.comment.replace('loss','crash');
  const x=parse(r);
  assert.equal(x.result,'crash');
  assert.equal(x.ver,'1.3.0');
  assert.equal(x.at,'2026-12-12T19:40Z');
});
test('public fields are allowlisted',()=>{
  const x=parse(doc([{...run,items:['item_dc_khanda','C:\\Users\\me','item_black_king_bar'],version:'7656119812345678',
    deaths:[{room:'combat_15_cogliacci',source:'cogliacci_box_clown',ability:'Users/me',task:'escape'}]}]));
  assert.deepEqual(x.items,['item_dc_khanda','item_black_king_bar']);
  assert.deepEqual(x.dd,[['cogliacci','cogliacci_box_clown','','escape',0,0]]);
  assert.equal(x.ver,'');
  assert.ok(!JSON.stringify(x).includes('Users'));
});
test('room journal gives damage taken of the reported game only',()=>{
  const z=doc();
  const jr=(room,r,dmg,d,hurt)=>'[SelfPlay] 1 j_room '+room+' round '+r+' dur 60s idle 5s dmg '+dmg+' deaths '+d+' gold 1 -> 2 | tasks: fight 5s | idle_by:  | hurt: '+hurt+' \n';
  z.log+=jr('combat_9_sven_automaton',9,999,0,'x 999')+'[SelfPlay] 2 trace flush: game end\n'+
    jr('combat_13_gaolers',13,5000,1,'gaoler 4000, boss_cogliacci/cogliacci_spotlight 1000')+
    jr('combat_15_cogliacci',14,8000,1,'cogliacci_box_clown 6000, boss_cogliacci/cogliacci_spotlight 2000')+
    '[SelfPlay] 3 trace flush: game end\n'+jr('combat_1_bubble_frogs',1,10,0,'frog 10');
  const x=parse(z);
  assert.deepEqual(x.rd,[['gaolers',13,5000,1,60],['cogliacci',14,8000,1,60]]);
  assert.deepEqual(x.hurt,[['cogliacci_box_clown',6000],['boss_cogliacci/cogliacci_spotlight',3000],['gaoler',4000]].sort((a,b)=>b[1]-a[1]));
  const f=doc();
  f.log+=jr('combat_15_cogliacci',14,700,1,'fight 500, escape 200').replace('fight 5s','fight 5s, escape 2s')+'[SelfPlay] 4 trace flush: game end\n';
  assert.deepEqual(parse(f).rd,[['cogliacci',14,700,1,60]]);
  assert.deepEqual(parse(f).hurt,[]);
  const y=doc([{...run,round:12}]);y.comment=y.comment.replace('round 14','round 12');y.log+=z.log.slice(doc().log.length);
  assert.equal(parse(y).rd,undefined);
});
test('item timeline from death snapshots and shop journal',()=>{
  const r=doc([{...run,items:['item_boots','item_bfury','item_sange'],items_at:900.4,
    deaths:[{time:300.2,round:3,items:['item_boots']},{time:600,round:7,items:['item_boots','item_yasha','C:\\x']}]}]);
  r.comment=r.comment.replace('deaths 1','deaths 2');
  r.log+='[SelfPlay] 1 j_room combat_13_gaolers round 13 dur 60s\n[SelfPlay] 1 j_shop round 13 gold 907 -> 107, rerolls 0 paid + 0 free, bought 2, skipped 0 []\n'+
    '[SelfPlay] 2 j_room combat_15_cogliacci round 14 dur 60s\n[SelfPlay] 3 trace flush: game end\n';
  const x=parse(r);
  assert.deepEqual(x.it,[[3,300,['item_boots'],[]],[7,600,['item_yasha'],[]],[14,900,['item_bfury','item_sange'],['item_yasha']]]);
  assert.deepEqual(x.shop,[[13,800,2]]);
  assert.equal(x.rd,undefined);
});
test('ingestion, dedup, restart, pruning',t=>{
  const d=fs.mkdtempSync(path.join(os.tmpdir(),'cp-stats-'));
  t.after(()=>fs.rmSync(d,{recursive:true,force:true}));
  const put=(k,x)=>fs.writeFileSync(path.join(d,'20261212T1911'+k+'-aaaaaa.json'),JSON.stringify(x));
  put(10,{...doc(),comment:'manual'});
  assert.deepEqual(index(d),[]);
  put(11,doc());put(12,{...doc(),at:'2026-12-12T19:45:00Z'});
  const rows=index(d);
  assert.equal(rows.length,1);
  assert.equal(rows[0].at,'2026-12-12T19:45Z');
  assert.equal(rows[0].id,undefined);
  assert.deepEqual(index(d),rows);
  const u=doc([{...run,result:'unknown',first:99}]);u.comment=u.comment.replace('loss','unknown');u.at='2026-12-12T20:00:00Z';
  put(13,u);
  assert.equal(index(d)[0].result,'loss');
  for (const name of fs.readdirSync(d)) if(name.endsWith('.json')) fs.unlinkSync(path.join(d,name));
  assert.deepEqual(index(d),rows);
  const w=doc([{...run,started:run.started+1,result:'win'}]);
  w.comment=w.comment.replace('loss','win');
  put(14,w);
  assert.deepEqual(index(d).map(x=>x.result),['loss','win']);
  const k=doc([{...run,started:run.started+5,key:'abc-1'}]);
  put(15,k);put(16,{...k,log:k.log.replace(String(run.started+5),String(run.started+6))});
  assert.equal(index(d).length,3);
});
test('config without a valid id stays as unknown and keeps its name',()=>{
  const a=parse(doc([{...run,cfg:{id:'none',n:0,name:'Мой конфиг'}}]));
  assert.equal(a.cfg,'none');
  assert.equal(a.cfgn,'Мой конфиг');
  assert.equal(parse(doc([{...run,cfg:{id:'BAD!'}}])).cfg,'none');
  assert.equal(parse(doc([{...run,cfg:{id:'0c7d6e76'}}])).cfg,'0c7d6e76');
  assert.equal(parse(doc()).cfg,undefined);
  const e=parse(doc([{...run,cfg:{id:'0c7d6e76',name:'\u{1F600}'.repeat(45)}}])).cfgn;
  assert.equal([...e].length,40);
  assert.ok(!/[\uD800-\uDBFF]$/.test(e));
});
const cfgLine=(id,text,n=9)=>'[CarnivalPilot] config '+id+' My (x) ('+n+' settings): '+text+'\n';
test('settings are read from old and new config lines without private or broken values',()=>{
  const [a,b]=configs('noise\n'+
    cfgLine('0c7d6e76','What It Does/Combat Style=2; Combo/Combo Items=+["item_a","item_b"]; Hero Select/Heroes=-["axe"]')+
    cfgLine('0c7d6e76','What It Does/Zeta=true; Party/Friend=true; X/TG Key=1; A/Text="free"; A/<b>=true; A/List=["q"]; A/Bad=+["<i>"]')+
    cfgLine('aaaaaaaa','M/One={"x":true,"y":false,"z":false}; M/Dup=true; M/Dup=false; M/Cut={"x":tr'+'e'.repeat(6000))+
    cfgLine('XYZ','M/One=true'));
  assert.deepEqual(a,{id:'0c7d6e76',cut:false,v:[['What It Does/Combat Style',2],['Combo/Combo Items',{on:['item_a','item_b']}],['Hero Select/Heroes',{off:['axe']}],['What It Does/Zeta',true],['A/Bad',{on:[]}]]});
  assert.deepEqual(b,{id:'aaaaaaaa',cut:true,v:[['M/One',{on:['x']}]]});
});
test('a long log keeps the configs of its latest runs',()=>{
  const ids=Array.from({length:7},(_,i)=>'0000000'+i);
  assert.deepEqual(configs(ids.map(id=>cfgLine(id,'A=true')).join('')).map(x=>x.id),ids.slice(2));
  assert.deepEqual(configs([...ids,ids[0]].map(id=>cfgLine(id,'A=true')).join('')).map(x=>x.id).sort(),[ids[0],...ids.slice(3)]);
});
test('configs are stored once, a complete one replaces a cut one, new reports are picked up',t=>{
  const d=fs.mkdtempSync(path.join(os.tmpdir(),'cp-stats-'));
  t.after(()=>fs.rmSync(d,{recursive:true,force:true}));
  const put=(n,log)=>fs.writeFileSync(path.join(d,'20261212T1911'+n+'.json'),JSON.stringify({log}));
  const got=()=>JSON.parse(fs.readFileSync(path.join(d,'.stats','configs','0c7d6e76.json'),'utf8'));
  put('20-bbbbbb',cfgLine('0c7d6e76','A/One=true; A/Two=2; A/Cut="'+'x'.repeat(6000)));
  indexConfigs(d);
  assert.equal(got().cut,true);
  put('20-aaaaaa',cfgLine('0c7d6e76','A/One=true'));
  indexConfigs(d);
  assert.deepEqual(got(),{cut:false,v:[['A/One',true]]});
  put('21-aaaaaa',cfgLine('0c7d6e76','A/One=true; A/Two=2; A/Cut="'+'x'.repeat(6000)));
  fs.writeFileSync(path.join(d,'20261212T191122-aaaaaa.json'),'{');
  indexConfigs(d);
  assert.deepEqual(got(),{cut:false,v:[['A/One',true]]});
  put('22-aaaaaa',cfgLine('0c7d6e76','A/One=true; A/Two=2'));
  indexConfigs(d);
  assert.equal(got().v.length,2);
  const read=fs.readFileSync;let reads=0;
  fs.readFileSync=(f,...x)=>{if(/-aaaaaa/.test(f))reads++;return read(f,...x)};
  try{indexConfigs(d)}finally{fs.readFileSync=read}
  assert.equal(reads,0);
});
test('a big backlog of configs goes on where the time ran out',t=>{
  const d=fs.mkdtempSync(path.join(os.tmpdir(),'cp-stats-'));
  t.after(()=>fs.rmSync(d,{recursive:true,force:true}));
  for(let n=0;n<4;n++)fs.writeFileSync(path.join(d,'2026121'+n+'T100000-aaaaaa.json'),JSON.stringify({log:cfgLine('0000000'+n,'A/One=true')}));
  const count=()=>fs.readdirSync(path.join(d,'.stats','configs')).filter(n=>n.endsWith('.json')).length;
  for(let n=0;n<6&&(n<1||count()<4);n++)indexConfigs(d,0);
  indexConfigs(d);
  assert.equal(count(),4);
});
test('runs started in the same second are split by match id, re-sends and old reports merge',t=>{
  const {createHash}=require('node:crypto');
  const axe='npc_dota_hero_axe';
  const base={hero:axe,started:10,first:5,difficulty:5,result:'loss',round:14,deaths:[{}],last_alive:{room:'combat_15_cogliacci',round:14}};
  const mk=(r,at)=>({hero:axe,at,comment:'[auto] loss, round 14, deaths 1, '+axe,log:'===== RUNS dc_pilot_runs.jsonl =====\n'+JSON.stringify(r)+'\n\n'});
  const a=parse(mk({...base,match_id:'51'},'2026-12-12T19:40:00Z')), b=parse(mk({...base,match_id:'52'},'2026-12-12T19:41:00Z'));
  assert.notEqual(a.id,b.id);
  assert.equal(parse(mk({...base,match_id:'51'},'2026-12-12T19:50:00Z')).id,a.id);
  assert.equal(parse(mk(base,'2026-12-12T19:40:00Z')).id,createHash('sha256').update(JSON.stringify(['axe',10])).digest('hex'));
  assert.equal(parse(mk({...base,match_id:'5 1'},'2026-12-12T19:40:00Z')).id,parse(mk(base,'2026-12-12T19:40:00Z')).id);
  const d=fs.mkdtempSync(path.join(os.tmpdir(),'cp-stats-'));
  t.after(()=>fs.rmSync(d,{recursive:true,force:true}));
  const put=(k,x)=>fs.writeFileSync(path.join(d,'20261212T1911'+k+'-aaaaaa.json'),JSON.stringify(x));
  put(20,mk({...base,match_id:'51'},'2026-12-12T19:40:00Z'));
  put(21,mk({...base,match_id:'52'},'2026-12-12T19:41:00Z'));
  put(22,mk({...base,match_id:'51'},'2026-12-12T19:50:00Z'));
  put(23,mk(base,'2026-12-12T18:00:00Z'));
  put(24,mk(base,'2026-12-12T18:05:00Z'));
  assert.deepEqual(index(d).map(x=>x.at),['2026-12-12T19:50Z','2026-12-12T19:41Z','2026-12-12T18:05Z']);
});
test('an index from before match ids is rebuilt from the kept reports and keeps expired rows',t=>{
  const {createHash}=require('node:crypto');
  const axe='npc_dota_hero_axe';
  const base={hero:axe,started:10,first:5,difficulty:5,result:'loss',round:14,deaths:[{}],last_alive:{room:'combat_15_cogliacci',round:14}};
  const mk=(r,at)=>({hero:axe,at,comment:'[auto] loss, round 14, deaths 1, '+axe,log:'===== RUNS dc_pilot_runs.jsonl =====\n'+JSON.stringify(r)+'\n\n'});
  const d=fs.mkdtempSync(path.join(os.tmpdir(),'cp-stats-'));
  t.after(()=>fs.rmSync(d,{recursive:true,force:true}));
  const names=['20261212T191120-aaaaaa.json','20261212T191121-aaaaaa.json','20261212T191122-aaaaaa.json'];
  fs.writeFileSync(path.join(d,names[0]),JSON.stringify(mk({...base,match_id:'51'},'2026-12-12T19:40:00Z')));
  fs.writeFileSync(path.join(d,names[1]),JSON.stringify(mk({...base,match_id:'52'},'2026-12-12T19:41:00Z')));
  fs.writeFileSync(path.join(d,names[2]),JSON.stringify(mk({...base,match_id:'51'},'2026-12-12T19:50:00Z')));
  const legacy=createHash('sha256').update(JSON.stringify(['axe',10])).digest('hex');
  const merged={...parse(mk(base,'2026-12-12T19:50:00Z')),id:legacy};
  delete merged.legacy;
  const expired={...merged,id:'f'.repeat(64),hero:'lina',at:'2026-12-01T10:00Z',day:'2026-12-01'};
  fs.mkdirSync(path.join(d,'.stats'));
  fs.writeFileSync(path.join(d,'.stats','runs-v5.json'),JSON.stringify({seen:names,entries:[merged,expired]}));
  const rows=index(d);
  assert.deepEqual(rows.map(x=>[x.hero,x.at]),[['axe','2026-12-12T19:50Z'],['axe','2026-12-12T19:41Z'],['lina','2026-12-01T10:00Z']]);
  assert.ok(rows.every(x=>!('legacy' in x)));
  assert.deepEqual(index(d),rows);
  fs.writeFileSync(path.join(d,'20261212T191123-aaaaaa.json'),JSON.stringify(mk({...base,match_id:'51'},'2026-12-12T19:55:00Z')));
  assert.deepEqual(index(d).map(x=>x.at),['2026-12-12T19:55Z','2026-12-12T19:41Z','2026-12-01T10:00Z']);
});
test('blank lines in the runs block keep the reported run, also behind a 1 MB history',()=>{
  const line=JSON.stringify(run);
  for (const runs of ['\n'+line,'\n\n'+line,line+'\n\n'+line])
    assert.equal(parse({...doc(),log:'===== RUNS dc_pilot_runs.jsonl =====\n'+runs+'\n\nPRIVATE\n'})?.level,5,JSON.stringify(runs.slice(0,3)));
  const old=[];
  for (let n=0,size=0;size<1048000;n++) { const l=JSON.stringify({...run,started:run.started-1-n,difficulty:3}); old.push(l); size+=l.length+1; }
  const late=JSON.stringify({...run,started:run.started+7,pad:'x'.repeat(8000)});
  const x=parse({...doc(),log:'===== RUNS dc_pilot_runs.jsonl =====\n'+old.join('\n')+'\n\n'+late+'\n\n[CarnivalPilot] tail\n'});
  assert.equal(x?.level,5);
  assert.equal(parse({...doc(),log:'===== RUNS dc_pilot_runs.jsonl =====\n'+old.join('\n')+'\n'+late+'\n\n'})?.level,5);
  assert.equal(parse({...doc(),log:'===== RUNS dc_pilot_runs.jsonl =====\n\n[CarnivalPilot] x\n'+line+'\n'}),undefined);
});
const {spawnSync}=require('node:child_process');
const journaled=(n,pad)=>{
  const r={...run,started:run.started+n,key:'run-'+n,match_id:String(1000+n)};
  const z=doc([r]);
  z.log+='x'.repeat(pad)+'\n[SelfPlay] 1 j_room combat_15_cogliacci round 14 dur 60s idle 5s dmg 8000 deaths 1 gold 1 -> 2 | tasks: fight 5s | idle_by:  | hurt: cogliacci_box_clown_'+'abcdefghij'[n%10]+' 6000 \n[SelfPlay] 3 trace flush: game end\n';
  return JSON.stringify(z);
};
const nameOf=n=>'20261212T'+String(100000+n)+'-aaaaaa.json';
const inChild=(d,flags,body)=>spawnSync(process.execPath,[...flags,'-e',body,path.join(__dirname,'stats.js'),d],{encoding:'utf8'});
test('indexing a big backlog does not keep the report logs in memory',t=>{
  const d=fs.mkdtempSync(path.join(os.tmpdir(),'cp-stats-'));
  t.after(()=>fs.rmSync(d,{recursive:true,force:true}));
  for(let n=0;n<60;n++) fs.writeFileSync(path.join(d,nameOf(n)),journaled(n,3000000));
  const p=inChild(d,['--expose-gc'],'const {index}=require(process.argv[1]);const rows=index(process.argv[2]);gc();console.log(rows.length,rows[0].hurt.length)');
  assert.equal(p.stdout.trim(),'60 1',p.stderr.slice(0,300));
  const q=inChild(d,['--expose-gc'],"const fs=require('fs'),path=require('path'),{index}=require(process.argv[1]);fs.rmSync(path.join(process.argv[2],'.stats'),{recursive:true});const read=fs.readFileSync;let n=0,peak=0;fs.readFileSync=(...a)=>{if(++n%10===0){gc();peak=Math.max(peak,process.memoryUsage().heapUsed+process.memoryUsage().external);}return read(...a)};index(process.argv[2]);console.log(Math.round(peak/1e6))");
  assert.ok(Number(q.stdout)>0&&Number(q.stdout)<60,'peak MB '+q.stdout+q.stderr.slice(0,300));
});
test('an interrupted rebuild goes on from the saved progress',t=>{
  const d=fs.mkdtempSync(path.join(os.tmpdir(),'cp-stats-'));
  t.after(()=>fs.rmSync(d,{recursive:true,force:true}));
  for(let n=0;n<450;n++) fs.writeFileSync(path.join(d,nameOf(n)),journaled(n,0));
  const count="const fs=require('fs'),{index}=require(process.argv[1]);const read=fs.readFileSync;let n=0;fs.readFileSync=(f,...a)=>{if(/aaaaaa.json$/.test(f)&&++n===LIMIT)process.exit(7);return read(f,...a)};const rows=index(process.argv[2]);console.log(rows.length,n)";
  assert.equal(inChild(d,[],count.replace('LIMIT','420')).status,7);
  const p=inChild(d,[],count.replace('LIMIT','0'));
  const [rows,reads]=p.stdout.trim().split(' ').map(Number);
  assert.equal(rows,450,p.stderr.slice(0,300));
  assert.ok(reads<100,'read again: '+reads);
});

test('a win that ended before the final round is not counted as a win',()=>{
  const d=fs.mkdtempSync(path.join(os.tmpdir(),'stats-'));
  const put=(n,round,started)=>fs.writeFileSync(path.join(d,'20261212T10000'+n+'-aaaaa'+n+'.json'),JSON.stringify({hero,at:'2026-12-12T10:00:00Z',comment:'[auto] win, round '+round+', deaths 1, '+hero,
    log:'===== RUNS dc_pilot_runs.jsonl =====\n'+JSON.stringify({...run,result:'win',round,started,last_alive:{room:'',round}})+'\n\n'}));
  put(1,7,1797100001);put(2,14,1797100002);put(3,0,1797100003);
  assert.deepEqual(index(d).map(x=>[x.round,x.result]).sort((a,b)=>a[0]-b[0]),[[0,'unknown'],[7,'loss'],[14,'win']]);
  fs.rmSync(d,{recursive:true});
});
