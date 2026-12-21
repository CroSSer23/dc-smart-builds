'use strict';
const test=require('node:test');
const assert=require('node:assert/strict');
const fs=require('node:fs'), path=require('node:path');
const src=fs.readFileSync(path.join(__dirname,'app.js'),'utf8');
const part=re=>{const m=src.match(re);assert.ok(m,String(re));return m[0]};
const cfgRows=new Function(part(/^const esc=.*$/m)+'\n'+part(/^function totals\(rows\)\{[\s\S]*?\n\}$/m)+'\n'+part(/^function groups\(rows,key\)\{[\s\S]*?\n\}$/m)+'\n'+part(/^function cfgRows\(data\)\{[\s\S]*?\n\}$/m)+'\nreturn cfgRows;')();
test('config rows: unknown config last, labels merged and escaped',()=>{
  const r=(cfg,w,cfgn)=>({cfg,w:w?1:0,l:w?0:1,cfgn});
  const rows=cfgRows([r('none',1),r('none',0),r('none',1),r('aa11',1,'Main <b>'),r('aa11',0,'alt'),r('aa11',1,'Main <b>'),r('bb22',0),{cfg:''}]);
  assert.deepEqual(rows.map(x=>x.id),['aa11','bb22','none']);
  assert.equal(rows[0].n,3);
  assert.equal(rows[0].cell,'Main &#60;b&#62;, alt<small>aa11</small>');
  assert.equal(rows[1].cell,'bb22');
  assert.equal(rows[2].cell,'Конфиг не определён');
});
