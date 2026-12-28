'use strict';
const $=id=>document.getElementById(id);
const roomNames={
  giga_frog:'Гигантская лягушка',primal_beast:'Primal Beast',undying:'Undying',clown_confluence:'Сборище клоунов',gaolers:'Тюремщики',holdout_stadium:'Оборона стадиона',cogliacci:'Кольячи',cogliacci_transformed:'Кольячи · вторая форма',bubble_frogs:'Лягушки с пузырями',cosmic_horrors:'Космические ужасы',melee_clowns:'Клоуны ближнего боя',cosmic_siphon:'Космический сифон',ranged_clowns:'Клоуны дальнего боя',stun_frogs:'Оглушающие лягушки',cosmic_impale:'Космические шипы',cosmic_tentacle_valley:'Долина щупалец',frog_shaman:'Шаман лягушек',giant_clowns:'Гигантские клоуны',life_stealer_automaton:'Автоматон Lifestealer',pugna_automaton:'Автоматон Pugna',tidehunter_automaton:'Автоматон Tidehunter',acrobat:'Акробат',splitting_horrors:'Делящиеся ужасы',submerge:'Погружение',broodmother:'Broodmother',cosmic_ogre_seals:'Космические огры-тюлени',pie_catapults:'Катапульты с пирогами',cosmic_tusks:'Космические бивни',frog_mystics:'Лягушки-мистики',jester_archers:'Шуты-лучники',lich_automaton:'Автоматон Lich',morphling_automaton:'Автоматон Morphling',sven_automaton:'Автоматон Sven',rolling_globe:'Катание на мяче',player_battle:'Бой игроков'
};
const heroName=h=>({shredder:'Timbersaw',windrunner:'Windranger',keeper_of_the_light:'Keeper of the Light',bex:'Bex'})[h]||h.split('_').map(w=>w[0].toUpperCase()+w.slice(1)).join(' ');
const difficulty=n=> n ? n+' · '+(['','Клоун','Джокер','Шут','Арлекин','Король кукол','Безумие'][n]||'Безумие +'+(n-6)):'Неизвестно';
const pct=(v,total)=>total?(100*v/total).toLocaleString('ru-RU',{maximumFractionDigits:1})+'%':'—';
const track=(w,l,cls='')=>'<div class="track '+cls+'"><i style="flex:'+w+'"></i><i style="flex:'+l+'"></i></div>';
const table=(head,body)=>'<table><thead><tr>'+head.map(x=>'<th>'+x+'</th>').join('')+'</tr></thead><tbody>'+body+'</tbody></table>';
const blank=msg=>'<div class="blank">'+msg+'</div>';
const itemNames={ultimate_scepter:"Aghanim's Scepter",aghanims_shard:"Aghanim's Shard",lesser_crit:'Crystalys',greater_crit:'Daedalus',travel_boots:'Boots of Travel',basher:'Skull Basher',sphere:"Linken's Sphere",heart:'Heart of Tarrasque',cyclone:"Eul's Scepter",bfury:'Battle Fury',mjollnir:'Mjollnir',monkey_king_bar:'Monkey King Bar',black_king_bar:'Black King Bar'};
const words=s=>s.replace(/_/g,' ').replace(/^./,c=>c.toUpperCase());
const itemName=i=>{const k=i.replace(/^item_/,'');return itemNames[k]||words(k.replace(/^dc_/,''))};
const unitName=u=>u?u.split('/').map(x=>words(x.replace(/^npc_dota_(?:hero_|creature_)?/,'').replace(/^dark_carnival_/,''))).join(' · '):'Не определено';
const esc=s=>String(s).replace(/[&<>"]/g,c=>'&#'+c.charCodeAt(0)+';');
const results={win:['Победа','win'],loss:['Поражение','lose'],unknown:['Неизвестно','dim'],crash:['Вылет','crash']};
const avg=(a,f)=>a.length?(a.reduce((s,x)=>s+f(x),0)/a.length).toLocaleString('ru-RU',{maximumFractionDigits:1}):'—';
const tally=(list,f)=>{const m=new Map();for(const x of list)for(const [k,v=1] of f(x))m.set(k,(m.get(k)||0)+v);return [...m].sort((a,b)=>b[1]-a[1])};
let all=[],days=0,loaded=false,page=1;
const open=new Set();
const cap=(id,list)=>open.has(id)?list:list.slice(0,10);
const toggle=(id,list)=>list.length>10?'<button class="all" data-all="'+id+'">'+(open.has(id)?'Свернуть':'Показать все ('+list.length+')')+'</button>':'';
function totals(rows){
  let w=0,l=0;
  for (const r of rows){w+=r.w;l+=r.l}
  const n=w+l,wr=n?w/n:0,z=1.96;
  const rank=n<3?-1:(wr+z*z/(2*n)-z*Math.sqrt((wr*(1-wr)+z*z/(4*n))/n))/(1+z*z/n);
  return {w,l,n,wr,rank};
}
function groups(rows,key){
  const m=new Map();
  for(const r of rows){
    if(!m.has(r[key]))m.set(r[key],[]);
    m.get(r[key]).push(r);
  }
  return [...m].map(([id,items])=>({id,...totals(items)}));
}
function cfgRows(data){
  const name=id=>[...new Set(data.filter(x=>x.cfg===id&&x.cfgn).map(x=>x.cfgn))].join(', ');
  return groups(data.filter(r=>r.cfg),'cfg').sort((a,b)=>(a.id==='none')-(b.id==='none')||b.n-a.n).map(x=>{
    const nm=name(x.id);
    return {...x,cell:x.id==='none'?'Конфиг не определён'+(nm?'<small>'+esc(nm)+'</small>':''):nm?esc(nm)+'<small>'+esc(x.id)+'</small>':esc(x.id)};
  });
}
function options(key,label){
  const s=$(key),v=s.value;
  const vals=[...new Set(all.map(r=>r[key]))].sort((a,b)=>key==='hero'?heroName(a).localeCompare(heroName(b)):key==='ver'?b.localeCompare(a,'en',{numeric:true}):a-b);
  s.length=1;
  for(const x of vals)s.add(new Option(label(x),x));
  if(vals.some(x=>String(x)===v))s.value=v;
}
function render(){
  const cutoff=new Date(Date.now()-86400000*(days-1)).toISOString().slice(0,10);
  const selected=r=>['hero','level','ver'].every(k=>!$(k).value||String(r[k])===$(k).value);
  const context=all.filter(r=>(!days||r.day>=cutoff)&&selected(r));
  const round=$('round').value;
  const runs=context.filter(r=>!round||String(r.round)===round);
  const data=runs.filter(r=>r.w||r.l);
  const {w,l,n}=totals(data);
  $('reset').disabled=!days&&!round&&!$('level').value&&!$('hero').value&&!$('ver').value;
  for(const b of $('period').children)b.setAttribute('aria-pressed',+b.dataset.days===days);
  $('totals').innerHTML=[['Забеги',n],['Победы',w,'win'],['Поражения',l,'lose'],['Винрейт',pct(w,n)]].map(([name,v,c],i)=>'<div class="metric"><span>'+name+'</span><div class="ratio"><b class="'+(v&&c||'')+'">'+v+'</b>'+(i===3?track(w,l):'')+'</div></div>').join('');
  $('empty').hidden=n>0;
  $('empty').textContent=all.length?'Нет завершённых забегов с такими фильтрами. Измените выбор или сбросьте фильтры.':'Ожидаем первый автоотчёт с победой или поражением.';
  const rounds=groups(context.filter(r=>r.w||r.l),'round');
  const axis=Array.from({length:Math.max(16,...rounds.map(r=>r.id))},(_,i)=>i+1);
  if(rounds.some(r=>!r.id))axis.push(0);
  const max=Math.max(4,Math.ceil(Math.max(0,...rounds.map(r=>r.n))/4)*4);
  $('bars').innerHTML=Array.from({length:5},(_,j)=>'<div class="tick" style="bottom:'+25*j+'%"><span>'+j*max/4+'</span></div>').join('')+axis.map(id=>{
    const r=rounds.find(x=>x.id===id)||{w:0,l:0,n:0};
    const desc='Раунд '+(id||'?')+' · Побед '+r.w+' · Поражений '+r.l;
    return '<button class="col" data-pick="round" data-key="'+id+'" aria-pressed="'+(round===String(id))+'" aria-label="'+desc+'" '+(r.n?'':'disabled')+'><b style="bottom:calc('+100*r.n/max+'% + 2px)">'+(r.n||'')+'</b><i style="height:'+100*r.w/max+'%"></i><i style="height:'+100*r.l/max+'%"></i><span>'+(id||'?')+'</span></button>';
  }).join('');
  const caption=round?'Все раунды на графике · выбран '+(round==='0'?'неизвестный':round):'Выберите раунд на графике для фильтрации';
  $('caption').textContent=caption;
  for(const b of document.querySelectorAll('.col:not(:disabled)')){
    b.onmouseenter=b.onfocus=()=>$('caption').textContent=b.getAttribute('aria-label');
    b.onmouseleave=b.onblur=()=>$('caption').textContent=caption;
  }
  const numeric=x=>'<td>'+x.n+'</td><td class="'+(x.w?'win':'')+'">'+x.w+'</td><td class="'+(x.l?'lose':'')+'">'+x.l+'</td><td>'+pct(x.w,x.n)+'</td>';
  const pick=(k,x,text)=>'<button data-pick="'+k+'" data-key="'+x+'" aria-pressed="'+($(k).value===String(x))+'">'+text+'</button>';
  $('levels').innerHTML=n?table(['Уровень','Игр','Поб.','Пор.','Винрейт'],groups(data,'level').sort((a,b)=>a.id-b.id).map(x=>'<tr><td>'+pick('level',x.id,difficulty(x.id))+'</td>'+numeric(x)+'</tr>').join('')):blank('Нет данных по сложности');
  const cfgs=cfgRows(data);
  $('configs').innerHTML=cfgs.length?table(['Конфиг','Игр','Поб.','Пор.','Винрейт'],cap('configs',cfgs).map(x=>'<tr><td>'+x.cell+'</td>'+numeric(x)+'</tr>').join(''))+toggle('configs',cfgs):blank('Отчёты с конфигом появятся с версии 1.5.3');
  const order=$('sort').value;
  const sorted=groups(data,'hero').sort((a,b)=>b[order]-a[order]||b.n-a.n||b.w-a.w||a.id.localeCompare(b.id));
  $('heroes').innerHTML=n?table(['Герой','Игр','Поб.','Пор.','Винрейт',''],cap('heroes',sorted).map((x,i)=>{
    const name=heroName(x.id);
    const icon='<span class="face">'+name.slice(0,2)+'<img alt="" loading="lazy" src="https://cdn.cloudflare.steamstatic.com/apps/dota2/images/dota_react/heroes/'+x.id+'.png"></span>';
    const rank=order==='rank'&&x.n<3?'–':i+1;
    return '<tr><td>'+pick('hero',x.id,'<span class="pos '+(rank<=3&&x.n>=3?'lead':'')+'">'+rank+'</span>'+icon+name)+'</td>'+numeric(x)+'<td class="heroBar">'+track(x.w,x.l)+'</td></tr>';
  }).join(''))+toggle('heroes',sorted):blank('Нет игр по героям');
  $('losses').textContent='Всего '+l;
  const lossRooms=groups(data.filter(r=>r.l),'room').sort((a,b)=>b.l-a.l);
  $('rooms').innerHTML=l?table(['Комната','','Пор.','Доля'],cap('rooms',lossRooms).map(x=>{
    const rr=[...new Set(data.filter(r=>r.room===x.id&&r.l).map(r=>r.round))].sort((a,b)=>a-b).map(n=>n||'?');
    return '<tr><td>'+(roomNames[x.id]||'Комната не определена')+'<small>Раунд '+rr.join(', ')+'</small></td><td><div class="track fail"><i style="width:'+100*x.l/l+'%"></i></div></td><td class="lose">'+x.l+'</td><td>'+pct(x.l,l)+'</td></tr>';
  }).join(''))+toggle('rooms',lossRooms):blank(n?'В этой выборке нет поражений':'Нет данных о поражениях');
  profile(data);
  feed(runs);
  deaths(runs);
}
const share=(rows,total,name)=>table(['','','Кол.','Доля'],rows.map(([k,v])=>'<tr><td>'+name(k)+'</td><td><div class="track fail"><i style="width:'+100*v/rows[0][1]+'%"></i></div></td><td>'+v.toLocaleString('ru-RU')+'</td><td>'+pct(v,total)+'</td></tr>').join(''));
function profile(data){
  $('profileTitle').textContent=$('hero').value?heroName($('hero').value):'Все герои';
  const wins=data.filter(r=>r.w),losses=data.filter(r=>r.l);
  $('profileStats').innerHTML=[['Игр',data.length],['Смертей за победу',avg(wins,r=>r.deaths)],['Смертей за поражение',avg(losses,r=>r.deaths)],['Раунд поражения',avg(losses.filter(r=>r.round),r=>r.round)]].map(([k,v])=>'<div><span>'+k+'</span><b>'+v+'</b></div>').join('');
  const withItems=data.filter(r=>r.items.length);
  const items=tally(withItems,r=>[...new Set(r.items)].map(i=>[i])).slice(0,10);
  $('items').innerHTML=items.length?table(['Предмет','В играх','Винрейт'],items.map(([i,c])=>{const g=withItems.filter(r=>r.items.includes(i));return '<tr><td>'+esc(itemName(i))+'</td><td>'+pct(c,withItems.length)+'</td><td>'+pct(g.filter(r=>r.w).length,c)+'</td></tr>'}).join('')):blank('Нет данных о предметах');
  const by=$('buildSort').value,full=withItems.filter(r=>new Set(r.items).size>=4),pool=by==='w'?full.filter(r=>r.w):full;
  const builds=new Map();
  for(const r of pool){const k=[...new Set(r.items)].sort().join(' ');const b=builds.get(k)||{items:[...new Set(r.items)],n:0,w:0};b.n++;b.w+=r.w;builds.set(k,b)}
  const top=[...builds.values()].sort((a,b)=>b.n-a.n||b.w-a.w).slice(0,6);
  $('builds').innerHTML=top.length?table(['Финальные предметы','Игр','Поб.'],top.map(b=>'<tr><td class="build">'+b.items.map(i=>'<span>'+esc(itemName(i))+'</span>').join('')+'</td><td>'+b.n+'</td><td class="'+(b.w?'win':'')+'">'+b.w+'</td></tr>').join('')):blank(by==='w'?'В выборке нет побед':'Нет данных о сборках');
}
const settingValue=(v,o)=>{
  if(typeof v==='boolean')return v?'Вкл':'Выкл';
  if(typeof v==='number')return esc(o&&o[v]!==undefined?o[v]:v.toLocaleString('ru-RU'));
  const list=(v.on||v.off).map(x=>esc(x.startsWith('item_')?itemName(x):/^[a-z0-9_]+$/.test(x)?heroName(x):x)).join(', ');
  return v.on?list||'Ничего':list?'Все, кроме: '+list:'Все';
};
function configView(c,labels,hero){
  const byEnd=new Map();
  for(const k in labels){const e=k.split('/').pop();byEnd.set(e,byEnd.has(e)?null:labels[k])}
  const pages=new Map(['Главная','Бой','Лавка','Лобби','Выход и сервис','Доджер Umbrella','Прочее'].map(p=>[p,new Map()]));
  for(const [k,v] of c.v){
    const own=/\/Build (exclusions|targets) (\w+)$/.exec(k);
    if(own&&(own[2]!==hero||v.on&&!v.on.length))continue;
    const def=own?{p:'Лавка',l:own[1]==='targets'?'Обязательные предметы':'Не покупать'}:labels[k]||byEnd.get(k.split('/').pop())||{p:'Прочее',l:k};
    if(!pages.has(def.p))pages.set(def.p,new Map());
    const rows=pages.get(def.p),old=rows.get(def.l),rank=labels[k]?1000:k.length;
    if(!old||rank>old.rank)rows.set(def.l,{rank,html:'<dt>'+esc(def.l)+'</dt><dd>'+settingValue(v,def.o)+'</dd>'});
  }
  const html=[...pages].filter(x=>x[1].size).map(([p,rows])=>'<div><h4>'+esc(p)+'</h4><dl>'+[...rows.values()].map(x=>x.html).join('')+'</dl></div>').join('');
  return (html?'<div class="cfg">'+html+'</div>':blank('Нет сохранённых настроек'))+(c.cut?'<p>Скрипт прислал только часть настроек: длинный список был обрезан.</p>':'');
}
const configCache=new Map();
let settingLabels;
function configHtml(id,hero){
  if(!id)return blank('Отчёты с конфигом появились с версии 1.5.3');
  if(id==='none')return blank('Скрипт не смог прочитать настройки');
  const c=configCache.get(id);
  if(c===undefined){loadConfig(id);return blank('Загрузка…')}
  if(c==='wait')return blank('Загрузка…');
  if(c==='error')return blank('Не удалось загрузить настройки');
  return c?configView(c,settingLabels,hero):blank('Список настроек не попал в отчёт');
}
async function loadConfig(id){
  configCache.set(id,'wait');
  const get=url=>fetch(url,{signal:AbortSignal.timeout(15000)});
  try{
    if(!settingLabels){const l=await get('/stats/settings.json');if(!l.ok)throw Error();settingLabels=await l.json()}
    const r=await get('/stats/config/'+id+'.json');
    if(!r.ok&&r.status!==404)throw Error();
    configCache.set(id,r.ok?await r.json():null);
  }catch{configCache.set(id,'error')}
  const box=$('matchConfig');
  if(box?.dataset.cfg===id)box.innerHTML=configHtml(id,box.dataset.hero);
}
const clock=t=>Math.floor(t/60)+':'+String(t%60).padStart(2,'0');
const chips=(list,cls='')=>list.map(i=>'<span class="'+cls+'">'+esc(itemName(i))+'</span>').join('');
function detail(r){
  const byRound=new Map();
  const row=n=>{if(!byRound.has(n))byRound.set(n,{round:n,room:'',dmg:null,deaths:0,dur:null,spent:null,bought:null});return byRound.get(n)};
  if(r.rd)for(const [room,n,dmg,,dur] of r.rd)Object.assign(row(n),{room,dmg,dur});
  for(const d of r.dd){const x=row(d[4]);x.room=x.room||d[0];x.deaths++}
  for(const [n,spent,bought] of r.shop||[]){const x=row(n);x.spent=(x.spent||0)+spent;x.bought=(x.bought||0)+bought}
  const rounds=[...byRound.values()].filter(x=>x.round).sort((a,b)=>a.round-b.round);
  const num=v=>v==null?'—':v.toLocaleString('ru-RU');
  const roundsHtml=rounds.length?table(['Раунд','Комната','Время','Урон по герою','Смертей','Лавка'],rounds.map(x=>'<tr><td>'+x.round+'</td><td>'+(roomNames[x.room]||'—')+'</td><td>'+(x.dur==null?'—':clock(x.dur))+'</td><td>'+num(x.dmg)+'</td><td class="'+(x.deaths?'lose':'')+'">'+x.deaths+'</td><td>'+(x.bought==null?'—':x.bought+' шт. · '+num(x.spent))+'</td></tr>').join('')):blank('Нет данных по раундам');
  const itHtml=r.it&&r.it.length?'<ol class="steps">'+r.it.map(([n,t,add,rem])=>'<li><b>Раунд '+(n||'?')+' · '+clock(t)+'</b>'+chips(add,'add')+chips(rem,'rem')+'</li>').join('')+'</ol>':blank('Нет снимков инвентаря');
  const ddHtml=r.dd.length?table(['Время','Раунд','Комната','Кто убил','Задача'],r.dd.map(d=>'<tr><td>'+(d[5]?clock(d[5]):'—')+'</td><td>'+(d[4]||'?')+'</td><td>'+(roomNames[d[0]]||'—')+'</td><td>'+(d[1]?esc(unitName(d[1]))+(d[2]?'<small>'+esc(unitName(d[2]))+'</small>':''):'—')+'</td><td>'+esc(d[3]||'—')+'</td></tr>').join('')):blank('Без смертей');
  return '<div class="match"><div class="facts"><span>Длительность <b>'+(r.dur?clock(r.dur):'—')+'</b></span><span>Смертей <b>'+r.deaths+'</b></span><span class="build">'+chips(r.items)+'</span></div>'+
    '<div class="pair"><div><h3>По раундам</h3>'+roundsHtml+'</div><div><h3>Сборка по ходу игры</h3>'+itHtml+'<p>Инвентарь в момент каждой смерти и в конце забега: зелёным появилось, зачёркнуто ушло.</p></div></div>'+
    '<h3>Смерти</h3>'+ddHtml+
    '<h3>Настройки'+(r.cfgn?' · '+esc(r.cfgn):'')+(r.cfg&&r.cfg!=='none'?' <small>'+esc(r.cfg)+'</small>':'')+'</h3><div id="matchConfig" data-cfg="'+esc(r.cfg||'')+'" data-hero="'+esc(r.hero)+'">'+configHtml(r.cfg,r.hero)+'</div></div>';
}
let openMatch='';
function feed(runs){
  const shown=runs.slice(0,page*15);
  $('feedCount').textContent=runs.length?'Показано '+shown.length+' из '+runs.length:'';
  $('feed').innerHTML=shown.length?table(['Время','Герой','Сложность','Итог','Раунд','Смертей','Конфиг','Версия'],shown.map(r=>{
    const [t,c]=results[r.result]||['—',''],k=esc(r.k),on=r.k===openMatch;
    return '<tr class="run" data-match="'+k+'" tabindex="0" aria-expanded="'+on+'"><td>'+new Date(r.at).toLocaleString('ru-RU',{day:'2-digit',month:'2-digit',hour:'2-digit',minute:'2-digit'})+'</td><td>'+heroName(r.hero)+'</td><td>'+difficulty(r.level)+'</td><td class="'+c+'">'+t+'</td><td>'+(r.round||'?')+'</td><td>'+r.deaths+'</td><td class="cfgName">'+esc(r.cfgn||(r.cfg&&r.cfg!=='none'?r.cfg:'—'))+'</td><td>'+esc(r.ver==='?'?'—':r.ver)+'</td></tr>'+(on?'<tr class="open"><td colspan="8">'+detail(r)+'</td></tr>':'');
  }).join('')):blank('Нет матчей с такими фильтрами');
  $('more').hidden=shown.length>=runs.length;
}
function deaths(runs){
  const dim=$('deathBy').value,col={room:0,source:1,ability:2,task:3}[dim];
  const list=runs.flatMap(r=>r.dd);
  const known=list.filter(d=>d[col]),rows=tally(known,d=>[[d[col]]]).slice(0,15);
  const name=k=>dim==='room'?(roomNames[k]||'Комната не определена'):dim==='task'?esc(k):esc(unitName(k));
  $('deathTotal').textContent='Всего '+list.length+(known.length<list.length?' · определено '+known.length:'');
  $('deathTable').innerHTML=known.length?share(rows,known.length,name):blank(list.length?'Для этих смертей нет данных':'Нет смертей в выборке');
  const rd=runs.filter(r=>r.rd);
  $('damageNote').textContent=rd.length?'Журнал комнат есть в '+rd.length+' из '+runs.length+' забегов выборки.':'';
  if(!rd.length){$('dmgRooms').innerHTML=blank('В отчётах этой выборки нет журнала комнат');$('dmgSources').innerHTML='';return}
  const visits=new Map();
  for(const [room,,dmg,d] of rd.flatMap(r=>r.rd)){const v=visits.get(room)||{n:0,dmg:0,d:0};v.n++;v.dmg+=dmg;v.d+=d;visits.set(room,v)}
  const top=[...visits].sort((a,b)=>b[1].dmg/b[1].n-a[1].dmg/a[1].n).slice(0,8);
  $('dmgRooms').innerHTML=table(['Комната','Заходов','Урон в среднем','Смертей'],top.map(([k,v])=>'<tr><td>'+(roomNames[k]||'Комната не определена')+'</td><td>'+v.n+'</td><td>'+Math.round(v.dmg/v.n).toLocaleString('ru-RU')+'</td><td>'+v.d+'</td></tr>').join(''));
  const src=tally(rd,r=>r.hurt).slice(0,6),sum=tally(rd,r=>r.hurt).reduce((s,x)=>s+x[1],0);
  $('dmgSources').innerHTML=src.length?share(src,sum,k=>esc(unitName(k))):blank('Источники урона не записаны');
}
document.addEventListener('error',e=>{if(e.target.tagName==='IMG')e.target.remove()},true);
const toggleMatch=e=>{
  const tr=e.target.closest('tr.run');
  if(!tr||(e.type==='keydown'&&e.key!=='Enter'&&e.key!==' '))return false;
  e.preventDefault();
  openMatch=openMatch===tr.dataset.match?'':tr.dataset.match;
  render();
  document.querySelector('tr.run[data-match="'+openMatch+'"]')?.focus();
  return true;
};
document.addEventListener('keydown',toggleMatch);
document.addEventListener('click',e=>{
  if(toggleMatch(e))return;
  const b=e.target.closest('button');
  if(!b)return;
  if(b.dataset.pick){
    const s=$(b.dataset.pick);
    s.value=s.value===b.dataset.key?'':b.dataset.key;
  }else if(b.dataset.days!==undefined)days=+b.dataset.days;
  else if(b.id==='reset'){days=0;for(const k of ['level','hero','round','ver'])$(k).value=''}
  else if(b.id==='more'){page++;render();return}
  else if(b.dataset.all){open.has(b.dataset.all)?open.delete(b.dataset.all):open.add(b.dataset.all);render();return}
  else return;
  page=1;
  render();
});
document.addEventListener('change',e=>{if(!['buildSort','deathBy'].includes(e.target.id))page=1;render()});
async function refresh(){
  if($('refresh').disabled)return;
  $('refresh').disabled=true;
  try{
    const res=await fetch('/stats/data.json',{cache:'no-store',signal:AbortSignal.timeout(15000)});
    if(!res.ok)throw Error();
    const d=await res.json();
    for(const [id,c] of configCache)if(!c||c==='error')configCache.delete(id);
    all=d.runs.map(r=>({...r,ver:r.ver||'?',k:r.at+r.hero+r.level+r.round+r.deaths+r.dur,w:+(r.result==='win'),l:+(r.result==='loss')}));
    options('hero',heroName);
    options('level',difficulty);
    options('ver',v=>v==='?'?'Версия неизвестна':v);
    options('round',n=>n?'Раунд '+n:'Раунд неизвестен');
    render();
    loaded=true;
    $('status').textContent='Обновлено '+new Date(d.asOf).toLocaleTimeString('ru-RU',{hour:'2-digit',minute:'2-digit'});
    $('status').className='live';
  }catch{
    $('status').textContent=loaded?'Показаны последние данные':'Нет связи с сервером';
    $('status').className='';
    if(!loaded){$('empty').hidden=false;$('empty').textContent='Не удалось загрузить статистику. Повторите попытку кнопкой обновления.'}
  }finally{$('refresh').disabled=false}
}
$('refresh').onclick=refresh;
refresh();
setInterval(refresh,60000);
