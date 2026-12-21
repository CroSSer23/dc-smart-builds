'use strict';
const test=require('node:test');
const assert=require('node:assert/strict');
const fs=require('node:fs'), path=require('node:path'), os=require('node:os');
const {mount,fnv32}=require('./pilot');
function call(serve,url){
  const out={head:null,body:null,on(){}};
  out.writeHead=(code,h)=>{out.code=code;out.head=h};
  out.end=b=>{out.body=b?Buffer.from(b):Buffer.alloc(0)};
  serve({url,headers:{}},out,url.split('?')[0]);
  return out;
}
test('fnv32 matches the client hash vector',()=>{
  assert.equal(fnv32(Buffer.from('hello')),'4f9f2cab');
  assert.equal(fnv32(Buffer.alloc(0)),'811c9dc5');
});
test('manifest carries size and content hash, parts rebuild the same file',t=>{
  const d=fs.mkdtempSync(path.join(os.tmpdir(),'cp-pilot-'));
  t.after(()=>fs.rmSync(d,{recursive:true,force:true}));
  const lua=Buffer.from('\r\nlocal DC_VERSION = "1.5.3"\r\n'+'x = 1\r\n'.repeat(20000)+'return suite');
  fs.writeFileSync(path.join(d,'carnival_pilot.lua'),lua);
  fs.writeFileSync(path.join(d,'latest.txt'),'1.5.3\n');
  const serve=mount(d);
  const m=call(serve,'/pilot/manifest.txt').body.toString();
  assert.equal(m,'1.5.3 '+lua.length+' '+fnv32(lua)+'\n');
  const old=/^\s*(\d+\.\d+\.\d+)\s+(\d+)/.exec(m);
  assert.deepEqual([old[1],Number(old[2])],['1.5.3',lua.length]);
  const full=call(serve,'/pilot/carnival_pilot.lua');
  assert.equal(full.head['Content-Length'],lua.length);
  assert.ok(full.body.equals(lua));
  const parts=[];
  for(let from=0;from<lua.length;){
    const p=call(serve,'/pilot/carnival_pilot.lua?from='+from+'&len=4096').body;
    assert.ok(p.length>0&&p.length<=4096);
    parts.push(p);from+=p.length;
  }
  assert.equal(fnv32(Buffer.concat(parts)),m.trim().split(' ')[2]);
  const bad=Buffer.concat(parts);bad[bad.length>>1]^=1;
  assert.notEqual(fnv32(bad),m.trim().split(' ')[2]);
  assert.equal(call(serve,'/pilot/missing.txt').code,404);
});
