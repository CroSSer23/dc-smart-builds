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
const view=new Function(['heroName','itemNames','words','itemName','esc','blank'].map(n=>part(new RegExp('^const '+n+'=.*$','m'))).join('\n')+'\n'+part(/^const settingValue=[\s\S]*?\n\};$/m)+'\n'+part(/^function configView\(c,labels,hero\)\{[\s\S]*?\n\}$/m)+'\nreturn configView;')();
test('match settings: names, options, own hero lists, stale copies and escaping',()=>{
  const labels=JSON.parse(fs.readFileSync(path.join(__dirname,'settings.json'),'utf8'));
  const html=view({cut:true,v:[['What It Does/Combat Style',2],['Auto-Buy/Build targets axe',{on:['Eul']}],['Auto-Buy/Build targets lina',{on:['Dagon']}],
    ['Auto-Leave/Auto Leave/Leaver Settings/Disconnect Wait',777],['Auto-Leave/Disconnect Wait',240],['Combo/Combo Items',{off:['item_cyclone']}],['Old <b>',true]]},labels,'axe');
  assert.ok(html.includes('<dt>Стиль боя</dt><dd>Жадина (Greedy)</dd>'));
  assert.ok(html.includes('<dt>Обязательные предметы</dt><dd>Eul</dd>')&&!html.includes('Dagon'));
  assert.ok(html.includes('240')&&!html.includes('777'));
  assert.ok(html.includes("Все, кроме: Eul's Scepter"));
  assert.ok(html.includes('Old &#60;b&#62;')&&!html.includes('<b>'));
  assert.ok(html.includes('только часть настроек'));
});
