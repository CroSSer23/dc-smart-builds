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
let all=[],days=0,loaded=false;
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
  const data=context.filter(r=>!round||String(r.round)===round);
  const {w,l,n}=totals(data);
  $('reset').disabled=!days&&!round&&!$('level').value&&!$('hero').value;
  for(const b of $('period').children)b.setAttribute('aria-pressed',+b.dataset.days===days);
  $('totals').innerHTML=[['Забеги',n],['Победы',w,'win'],['Поражения',l,'lose'],['Винрейт',pct(w,n)]].map(([name,v,c],i)=>'<div class="metric"><span>'+name+'</span><div class="ratio"><b class="'+(v&&c||'')+'">'+v+'</b>'+(i===3?track(w,l):'')+'</div></div>').join('');
  $('empty').hidden=n>0;
  $('empty').textContent=all.length?'Нет завершённых забегов с такими фильтрами. Измените выбор или сбросьте фильтры.':'Ожидаем первый автоотчёт с победой или поражением.';
  const rounds=groups(context,'round');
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
  $('heroes').innerHTML=n?table(['Герой','Игр','Поб.','Пор.','Винрейт',''],sorted.map((x,i)=>{
    const name=heroName(x.id);
    const icon='<span class="face">'+name.slice(0,2)+'<img alt="" loading="lazy" src="https://cdn.cloudflare.steamstatic.com/apps/dota2/images/dota_react/heroes/'+x.id+'.png"></span>';
    const rank=order==='rank'&&x.n<3?'–':i+1;
    return '<tr><td>'+pick('hero',x.id,'<span class="pos '+(rank<=3&&x.n>=3?'lead':'')+'">'+rank+'</span>'+icon+name)+'</td>'+numeric(x)+'<td class="heroBar">'+track(x.w,x.l)+'</td></tr>';
  }).join('')):blank('Нет игр по героям');
  $('losses').textContent='Всего '+l;
  $('rooms').innerHTML=l?table(['Комната','','Пор.','Доля'],groups(data.filter(r=>r.l),'room').sort((a,b)=>b.l-a.l).map(x=>{
    const rr=[...new Set(data.filter(r=>r.room===x.id&&r.l).map(r=>r.round))].sort((a,b)=>a-b).map(n=>n||'?');
    return '<tr><td>'+(roomNames[x.id]||'Комната не определена')+'<small>Раунд '+rr.join(', ')+'</small></td><td><div class="track fail"><i style="width:'+100*x.l/l+'%"></i></div></td><td class="lose">'+x.l+'</td><td>'+pct(x.l,l)+'</td></tr>';
  }).join('')):blank(n?'В этой выборке нет поражений':'Нет данных о поражениях');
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
  else return;
  render();
});
document.addEventListener('change',render);
async function refresh(){
  if($('refresh').disabled)return;
  $('refresh').disabled=true;
  try{
    const res=await fetch('/stats/data.json',{cache:'no-store',signal:AbortSignal.timeout(15000)});
    if(!res.ok)throw Error();
    const d=await res.json();
    all=d.rows;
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
