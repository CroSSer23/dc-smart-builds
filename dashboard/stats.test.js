'use strict';
const test=require('node:test');
const assert=require('node:assert/strict');
const fs=require('node:fs'), path=require('node:path'), os=require('node:os');
const {parse,index}=require('./stats');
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
  for(const result of ['crash','active','unknown','reload','safe_leave']){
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
test('ingestion, repeat, restart, pruning, public allowlist',t=>{
  const d=fs.mkdtempSync(path.join(os.tmpdir(),'cp-stats-'));
  t.after(()=>fs.rmSync(d,{recursive:true,force:true}));
  const put=(k,x)=>fs.writeFileSync(path.join(d,'20261212T191155-aaaaa'+k+'.json'),JSON.stringify(x));
  put(1,{...doc(),comment:'manual'});
  assert.deepEqual(index(d),[]);
  put(2,doc());put(3,{...doc(),done:true});
  const rows=index(d);
  assert.deepEqual(rows,[{day:'2026-12-12',hero:'shredder',level:5,round:14,room:'cogliacci',w:0,l:1}]);
  assert.deepEqual(index(d),rows);
  for (const name of fs.readdirSync(d)) if(name.endsWith('.json')) fs.unlinkSync(path.join(d,name));
  assert.deepEqual(index(d),rows);
  const w=doc([{...run,started:run.started+1,result:'win'}]);
  w.comment=w.comment.replace('loss','win');
  put(4,w);
  assert.deepEqual(index(d),[{...rows[0],w:1}]);
});
