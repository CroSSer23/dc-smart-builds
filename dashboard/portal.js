(()=>{
'use strict';
const $=id=>document.getElementById(id);
const paths={
 user:'M16 8a4 4 0 1 1-8 0 4 4 0 1 1 8 0M4 21c0-8 16-8 16 0',
 board:'M8 18H5a3 3 0 0 1-3-3V6a3 3 0 0 1 3-3h14a3 3 0 0 1 3 3v9a3 3 0 0 1-3 3h-6l-5 4zM7 10h.5m4 0h.5m4 0h.5',
 chart:'M3 3v18h18M8 16v-5m5 5V5m5 11V8',
 book:'M12 6Q7 2 2 4v15q5-2 10 2 5-4 10-2V4q-5-2-10 2v15',
 info:'M22 12A10 10 0 1 1 2 12a10 10 0 0 1 20 0M12 11v6m0-10v.4',
 download:'M12 3v12m-5-5 5 5 5-5M4 16v4h16v-4',
 search:'M17 10a7 7 0 1 1-14 0 7 7 0 1 1 14 0m-2 5 6 6',
 sliders:'M3 7h4m4 0h10M3 17h10m4 0h4M11 7a2 2 0 1 1-4 0 2 2 0 1 1 4 0m6 10a2 2 0 1 1-4 0 2 2 0 1 1 4 0',
 plus:'M12 3v18M3 12h18',
 new:'M9 18q0-2-2-4a7 7 0 1 1 10 0q-2 2-2 4zM10 21h4',
 accepted:'M3 11l6 6L21 5',
 doing:'M10 2h4l.6 3L17 6l2.6-1.3 2 3.4L19.3 10v4l2.3 1.9-2 3.4L17 18l-2.4 1-.6 3h-4l-.6-3L7 18l-2.6 1.3-2-3.4L4.7 14v-4L2.4 8.1l2-3.4L7 6l2.4-1zM15.5 12a3.5 3.5 0 1 1-7 0 3.5 3.5 0 1 1 7 0',
 done:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M7 12l3.5 3.5L17 9',
 vote:'M3 10h3v11H3zM9 10l4-8q4 0 2 7h5q2 0 1 4l-2 8H9z'
};
const icon=k=>'<svg aria-hidden="true" viewBox="0 0 24 24" class="ico"><path d="'+paths[k]+'"/></svg>';
document.querySelectorAll('[data-icon]').forEach(e=>e.innerHTML=icon(e.dataset.icon));
const labels={new:'Предложения',accepted:'Взяли на реализацию',doing:'В разработке',done:'Готово',declined:'Отклонено'};
const badges={accepted:'Принято',doing:'В работе',done:'Решено',declined:'Отклонено'};
const types={idea:'Идея',improvement:'Улучшение',bug:'Ошибка'};
for(const [v,l] of Object.entries(labels))$('phase').add(new Option(l,v));
const examples=[
 ['new','idea','Выбор награды в конце этапа','Хочу заранее выбрать, что важнее для героя — золото или дополнительная жизнь.',24,''],
 ['new','improvement','Держаться ближе к команде','На пятой сложности герой иногда уходит за крипами в соседний зал и остаётся один.',18,''],
 ['new','bug','Зависание при выборе способности','После повышения уровня герой останавливается у входа в зал.',12,''],
 ['accepted','improvement','Приоритет целей для каждого героя','Дать возможность выбирать между боссом и ближайшим противником.',16,'Начнём с настройки приоритета для героев дальнего боя.'],
 ['accepted','idea','Показывать маршрут группы','Добавить отметку места сбора на мини-карте.',9,'Сначала проверим, насколько заметна метка в бою.'],
 ['doing','improvement','Сократить паузу после уклонения','Иногда герой медлит перед следующей атакой.',21,'Сравниваем задержки в бою и при движении между залами.'],
 ['doing','bug','Застревание у лавки','Герой возвращается к торговцу после покупки.',11,'Получилось повторить в двух комнатах. Проверяем маршрут.'],
 ['done','bug','Ошибка при получении награды','Награда не засчитывалась после перехода в новый зал.',13,'Исправили повторную обработку награды.'],
 ['done','improvement','Быстрее выбирать способности','Ускорить выбор навыка после повышения уровня.',8,'Убрали повторную проверку уже выбранного навыка.'],
 ['declined','idea','Всегда показывать все маршруты','Отображать все возможные пути поверх игрового поля.',3,'Линии закрывают подсказки об опасности. Оставим только активный путь.']
].map(([status,type,title,body,votes,reply],i)=>{
 const created=new Date(Date.UTC(2026,11,12-i)).toISOString(),author=['Lumi','Mori','Fox','Rey'][i%4];
 return {id:184-i,demo:true,status,type,title,body,votes,author,created,version:'',comments:i<3?[{author:'Niko',created,body:['Особенно полезно перед боссом.','Тоже заметил на выходе из лавки.','У меня повторилось на втором раунде.'][i]}]:[],
 history:[{created,status:'new',author,reply:''},...reply?[{status,created,author:'Разработчик',reply}]:[]]};
});
let state={user:null,posts:[]},demo=false,mine=false,loaded=false,seq=0;
const date=v=>new Date(v).toLocaleDateString('ru-RU',{day:'numeric',month:'short',timeZone:'UTC'});
function notice(t){$('notice').textContent=t}
async function send(action,payload){
 const n=++seq;
 const res=await fetch('/stats/api/'+action,payload?{method:'POST',headers:{'Content-Type':'application/json','X-Board':'1'},body:JSON.stringify(payload)}:{});
 const data=await res.json();
 if(!res.ok)throw Error(data.error||'Не удалось обновить доску');
 if(n<seq && !payload)return state;
 state=data;
 if(!loaded)demo=!data.posts.length&&!data.user;
 if(payload)demo=action==='logout'&&!data.posts.length;
 if(action==='post'||action==='logout')clear();
 loaded=true;
 $('username').textContent=state.user?.name||'Войти';
 $('profileName').textContent=state.user?.name||'';
 $('online').textContent='Доска онлайн';
 $('dot').className='up';
 notice('');render();return state;
}
window.boardUI={state:()=>state,send,openLogin:()=>boardDialog('auth')};
function el(tag,cls,txt){
 const e=document.createElement(tag);e.className=cls;if(txt!==undefined)e.textContent=txt;return e;
}
function card(p){
 const c=el('div','ticket '+p.type);
 const open=()=>boardDialog('view',p);
 const title=el('button','ticketTitle',p.title);title.onclick=open;
 const row=el('div','ticketHead');
 row.append(title);
 if(p.status!=='new')row.append(el('span','badge '+p.status,badges[p.status]));
 c.append(row,el('p','copy',p.body));
 const answer=p.history.filter(h=>h.reply).at(-1);
 if(answer){
  const a=el('div','answer',answer.reply);
  a.append(el('div','replyBy','Разработчик · '+date(answer.created)));c.append(a);
 }
 const meta=el('div','byline');
 meta.append(el('span','kind',(p.pinned?'◆ ':'')+types[p.type]),el('span','author',p.author),el('time','',date(p.created)));
 const bottom=el('div','ticketBottom');
 const v=el('button','voter');
 v.innerHTML=icon('vote');v.append(String(p.votes));v.setAttribute('aria-label','Голосов '+p.votes);
 v.setAttribute('aria-pressed',String(Boolean(p.voted)));v.disabled=!!p.demo;
 v.onclick=async()=>{
  if(!state.user)return boardDialog('auth');
  v.disabled=true;try{await send('vote',{id:p.id})}catch(e){notice(e.message);v.disabled=false}
 };
 const chat=el('button','chat');chat.innerHTML=icon('board');chat.append(String(p.comments.length));chat.setAttribute('aria-label','Комментарии '+p.comments.length);chat.onclick=open;
 bottom.append(v,chat,el('span','ticketId','#'+p.id));
 c.append(meta,bottom);
 c.onclick=e=>{if(!e.target.closest('button')&&!window.getSelection().toString())open()};
 return c;
}
function render(){
 const q=$('query').value.toLowerCase().trim(),phase=$('phase').value,kind=$('kind').value;
 const posts=demo?examples:state.posts;
 const filtered=posts.filter(p=>(!mine||p.author===state.user?.name)&&(!phase||p.status===phase)&&(!kind||kind===p.type)&&
 [p.title,p.body,p.author,'#'+p.id,...p.history.map(h=>h.reply)].join(' ').toLowerCase().includes(q))
 .sort((a,b)=>Number(!!b.pinned)-Number(!!a.pinned)||($('order').value==='pop'?b.votes-a.votes:0)||b.created.localeCompare(a.created));
 $('board').classList.toggle('examples',demo);
 $('mine').setAttribute('aria-pressed',String(mine));
 $('filtersBtn').classList.toggle('active',!!(kind||phase||mine||$('order').value==='date'));
 $('demoToggle').textContent=demo?'Открыть доску':'Примеры';
 $('note').textContent=demo?'Демонстрационные карточки. Создайте публикацию, чтобы начать обсуждение на настоящей доске.':
 'Открыто '+posts.filter(p=>!['done','declined'].includes(p.status)).length+' · Готово '+posts.filter(p=>p.status==='done').length+' · '+(posts.length?'Последнее изменение '+date(posts.flatMap(p=>[p.created,...p.history.map(x=>x.created),...p.comments.map(x=>x.created)]).sort().at(-1)):'Пока нет публикаций');
 $('lanes').replaceChildren();
 for(const k of ['new','accepted','doing','done']){
  const group=filtered.filter(p=>p.status===k);
  const lane=el('div','lane '+k);
  const head=el('div','laneHead');head.innerHTML=icon(k);
  head.append(el('h2','',labels[k]),el('span','count',String(group.filter(p=>p.status!=='declined').length)));

  const list=el('div','tickets');
  list.append(...group.map(card));
  if(!group.length)list.append(el('div','none',q||kind||phase||mine?'Нет совпадений':['Здесь появятся новые идеи','Пока нет принятых идей','Нет активных задач','Здесь появятся решения'][['new','accepted','doing','done'].indexOf(k)]));
  if(k==='done'){
   const rejected=filtered.filter(p=>p.status==='declined');
   if(rejected.length){
    if(!group.length)list.replaceChildren();
    const archive=el('details','archive');archive.open=!!q||phase==='declined';
    archive.append(el('summary','','Отклонено · '+rejected.length),...rejected.map(card));
    list.append(archive);
   }
  }
  lane.append(head,list);$('lanes').append(lane);
 }
}
function clear(){
 for(const id of ['phase','query','kind'])$(id).value='';
 $('order').value='pop';mine=false;
}
function filters(on){$('filterBar').hidden=!on;$('filtersBtn').setAttribute('aria-expanded',String(on))}
$('filtersBtn').onclick=()=>filters($('filterBar').hidden);
$('clearFilter').onclick=()=>{clear();render()};
$('demoToggle').onclick=()=>{demo=!demo;clear();render()};
$('mine').onclick=()=>{if(!state.user)return boardDialog('auth');mine=!mine;demo=false;render()};
$('myPosts').onclick=()=>{clear();mine=true;demo=false;filters(true);render();location.hash='board'};
$('create').onclick=()=>boardDialog('create');
$('account').onclick=()=>state.user?location.hash='profile':boardDialog('auth');
$('signout').onclick=async()=>{try{await send('logout',{});location.hash='board'}catch(e){alert(e.message)}};
for(const id of ['kind','phase','order','query'])$(id).oninput=render;
function route(){
 let id=location.hash.slice(1);
 if(!['board','runs','faq','about','profile'].includes(id)||id==='profile'&&!state.user)id='board';
 for(const p of document.querySelectorAll('.page'))p.hidden=p.id!==id;
 for(const a of document.querySelectorAll('.rail a'))a.classList.toggle('current',a.hash==='#'+id);
 document.title=($(id).querySelector('h1').textContent)+' · Carnival Pilot';
 window.scrollTo(0,0);
}
window.addEventListener('hashchange',route);
route();
send('board').catch(()=>{$('online').textContent='Нет связи';notice('Доска временно недоступна. Обновите страницу.');render()});
})();
