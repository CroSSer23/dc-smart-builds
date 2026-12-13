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
const unitName=u=>u?u.split('/').map(x=>words(x.replace(/^npc_dota_(?:hero_|creature_)?/,''))).join(' · '):'Не определено';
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
function options(key,label){
  const s=$(key),v=s.value;
  const vals=[...new Set(all.map(r=>r[key]))].sort((a,b)=>key==='hero'?heroName(a).localeCompare(heroName(b)):a-b);
  s.length=1;
  for(const x of vals)s.add(new Option(label(x),x));
  if(vals.some(x=>String(x)===v))s.value=v;
}
function render(){
  const cutoff=new Date(Date.now()-86400000*(days-1)).toISOString().slice(0,10);
  const selected=r=>['hero','level'].every(k=>!$(k).value||String(r[k])===$(k).value);
  const context=all.filter(r=>(!days||r.day>=cutoff)&&selected(r));
  const round=$('round').value;
  const runs=context.filter(r=>!round||String(r.round)===round);
  const data=runs.filter(r=>r.w||r.l);
  const {w,l,n}=totals(data);
  $('reset').disabled=!days&&!round&&!$('level').value&&!$('hero').value;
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
function feed(runs){
  const shown=runs.slice(0,page*15);
  $('feedCount').textContent=runs.length?'Показано '+shown.length+' из '+runs.length:'';
  $('feed').innerHTML=shown.length?table(['Время','Герой','Сложность','Итог','Раунд','Смертей','Версия'],shown.map(r=>{const [t,c]=results[r.result]||['—',''];return '<tr><td>'+new Date(r.at).toLocaleString('ru-RU',{day:'2-digit',month:'2-digit',hour:'2-digit',minute:'2-digit'})+'</td><td>'+heroName(r.hero)+'</td><td>'+difficulty(r.level)+'</td><td class="'+c+'">'+t+'</td><td>'+(r.round||'?')+'</td><td>'+r.deaths+'</td><td>'+esc(r.ver||'—')+'</td></tr>'}).join('')):blank('Нет матчей с такими фильтрами');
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
document.addEventListener('click',e=>{
  const b=e.target.closest('button');
  if(!b)return;
  if(b.dataset.pick){
    const s=$(b.dataset.pick);
    s.value=s.value===b.dataset.key?'':b.dataset.key;
  }else if(b.dataset.days!==undefined)days=+b.dataset.days;
  else if(b.id==='reset'){days=0;for(const k of ['level','hero','round'])$(k).value=''}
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
    all=d.runs.map(r=>({...r,w:+(r.result==='win'),l:+(r.result==='loss')}));
    options('hero',heroName);
    options('level',difficulty);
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
