'use strict';
// Standalone director interaction study. No game state or Unreal bindings.
const cv=document.getElementById('pack'),ctx=cv.getContext('2d'),by=id=>document.getElementById(id);
const ink='#f2f4f4',muted='#b1bfc6',accent='#edb25d',red='#ff987c',mint='#b4d5c1';
const spaces={suit:[412,194,5,4],locker:[847,194,10,6]},cell=66;
const fixed={mounted:[54,320,138,99],hand:[412,537,102,139],one:[536,537,98,139],two:[644,537,98,139]};
let assigning=null;
const occupant=a=>items.find(i=>i.a===a);
const types={lamp:['Torch',1,2,1],scanner:['Scan',1,2,1],tank:['O₂',2,3,5],food:['Meal',1,1,.5],water:['H₂O',1,1,.5],kit:['Medkit',2,1,1]};
let items,drag=null,focus=null,menu=null,note='',wet=false,pad=false,radial=false,choice='one',mode='normal',ready=false;
const tool=i=>i&&['scanner','lamp'].includes(i.k),belt=a=>a==='one'||a==='two';
function init(which){
 target=inspect=assigning=null;mode=which;drag=focus=menu=null;note='';wet=which==='wet';radial=false;
 items=[['tank',0,0],['scanner',3,0],['lamp',4,0],['kit',6,0],['food',6,2],['food',7,2],['food',8,2],['water',9,2],['tank',0,0,'mounted']].map(([k,x,y,a='locker'])=>({k,x,y,a,v:k==='tank'?(a==='mounted'?96:120):null}));
 if(which==='packed'||which==='belt'){
  items[1].a='one';items[2].a='hand';choice='one';
  Object.assign(items[0],{a:'suit',x:0,y:0});Object.assign(items[3],{a:'suit',x:2,y:0});
  for(let n=4;n<8;n++)Object.assign(items[n],{a:'suit',x:2+(n-4)%2,y:1+Math.floor((n-4)/2)});
  radial=which==='belt';focus=items[1];
 }
 if(which==='assign'){items[2].a='one';focus=assigning=items[1];choice='one';radial=true}
 if(which==='conflict'){items[0].a='suit';drag=items[1];focus=drag;target={a:'suit',x:1,y:1};pad=true}
 if(wet){items[0].a='suit';focus=items[0];note='DRY AIR REQUIRED  /  Tank remains connected.'}
 paint();
}
const label=(s,x,y,n=18,col=ink,bold=true,align='left')=>{ctx.fillStyle=col;ctx.font=(bold?'bold ':'')+n+'px Arial';ctx.textAlign=align;ctx.fillText(s,x,y)};
function box(x,y,w,h,color,line){ctx.fillStyle=color;ctx.fillRect(x,y,w,h);if(line){ctx.strokeStyle=line;ctx.strokeRect(x+.5,y+.5,w-1,h-1)}}
function icon(k,x,y,w,h){
 const im=crops[k],s=Math.min(w/im.width,h/im.height);
 ctx.save();ctx.shadowColor='#000c';ctx.shadowBlur=6;ctx.shadowOffsetY=5;
 ctx.drawImage(im,x+(w-im.width*s)/2,y+(h-im.height*s)/2,im.width*s,im.height*s);ctx.restore()
}
function rect(i){
 if(fixed[i.a])return fixed[i.a];
 const [x,y]=spaces[i.a],[,w,h]=types[i.k];
 return [x+cell*i.x,y+cell*i.y,w*cell,h*cell]
}
const contains=([a,b,w,h],x,y)=>x>=a&&x<a+w&&y>=b&&y<b+h;
function tile(i){
 const [x,y,w,h]=rect(i);
 ctx.save();if(drag===i)ctx.globalAlpha=.36;
 box(x+1,y+1,w-2,h-2,'#232c32',i===focus?accent:'#69767a');
 
 icon(i.k,x+4,y+18,w-8,h-(i.v?39:21));
 const name=i.v===96?'TANK A':i.v?'TANK B':types[i.k][0];
 label(name,x+5,y+15,14,muted);
 if(i.v)label(i.v+' L',x+w-6,y+h-7,15,ink,true,'right');
 if(i===focus){ctx.strokeStyle=accent;ctx.lineWidth=2;ctx.strokeRect(x+1,y+1,w-2,h-2)}
 ctx.restore()
}
const load=locker=>items.filter(i=>(i.a==='locker')===locker&&i.a!=='mounted').reduce((sum,i)=>sum+types[i.k][3],0);
const free=a=>spaces[a][2]*spaces[a][3]-items.filter(i=>i.a===a).reduce((n,i)=>n+types[i.k][1]*types[i.k][2],0);
let target=null,inspect=null;
function why(i,p){
 if(!p)return 'Choose a storage space';
 if(!fixed[p.a]&&!spaces[p.a])return 'Invalid position';
 if((i.a==='mounted'||p.a==='mounted')&&wet)return 'DRY AIR REQUIRED';
 if(i.a==='mounted')return 'Exchange using a spare tank';
 if(p.a==='mounted')return i.k==='tank'?'':'Tank only';
 if(!spaces[p.a]){
  if(!tool(i))return 'Tools only';
  // Both P02 tools have the same footprint and mass. A swap vacates the source.
  if(occupant(p.a))return '';
 }else{
  const [,w,h]=types[i.k],[,,W,H]=spaces[p.a];
  if(p.x<0||p.y<0||p.x+w>W||p.y+h>H)return 'Outside grid';
  if(items.some(j=>j!==i&&j.a===p.a&&j.x<p.x+w&&j.y<p.y+h&&j.x+types[j.k][1]>p.x&&j.y+types[j.k][2]>p.y))return 'Space occupied';
 }
 if((i.a==='locker')!==(p.a==='locker')&&load(p.a==='locker')+types[i.k][3]>(p.a==='locker'?60:14))return 'Mass limit';
 return ''
}
function move(i,p){
 const err=why(i,p);
 if(err){note=err+'  /  Item retained';return}
 if(p.a==='mounted'){
  const old=items.find(j=>j.a==='mounted');
  Object.assign(old,{a:i.a,x:i.x,y:i.y});
 }
 if(p.a==='hand'||belt(p.a)){
  const other=occupant(p.a);
  if(other&&other!==i)Object.assign(other,{a:i.a,x:i.x,y:i.y});
 }
 Object.assign(i,p);note='';focus=i
}
function transfer(i,a){
 if(!spaces[a])return move(i,{a,x:0,y:0});
 const [,,w,h]=spaces[a];
 for(let y=0;y<h;y++)for(let x=0;x<w;x++)if(!why(i,{a,x,y}))return move(i,{a,x,y});
 note=why(i,{a,x:0,y:0});
 if(!['DRY AIR REQUIRED','Exchange using a spare tank'].includes(note))note=load(a==='locker')+types[i.k][3]>(a==='locker'?60:14)?'Mass limit':'No free footprint'
}
function equip(i){
 if(i.k==='tank')return transfer(i,'mounted');
 if(!tool(i)){note='No equipment slot';return}
 transfer(i,i.a==='hand'?'suit':'hand')
}
function grid(a){
 const [x,y,w,h]=spaces[a];
 for(let v=0;v<h;v++)for(let u=0;u<w;u++)box(x+u*cell,y+v*cell,cell,cell,'#080b0da1','#475058');
}
function meter(a,x,y,w){
 const value=load(a==='locker'),limit=a==='locker'?60:14;
 label(value.toFixed(1)+' / '+limit+' kg',x,y,18,ink);
 label(free(a)+' FREE',x+w,y,16,muted,true,'right');
 box(x,y+11,w,5,'#101415');box(x,y+11,w*value/limit,5,accent)
}
function paint(){
 if(!ready)return;
 ctx.drawImage(by('deck'),0,0);
 for(const [x,w] of [[32,336],[382,390],[786,782]])box(x,105,w,694,'#141a20c4');
 for(const x of [375,779])box(x,105,1,694,'#828d9140');
 label('EQUIPMENT',36,69,31);box(36,82,178,4,accent);
 label('EVA   /   01',245,68,17,muted);
 label(wet?'SUBMERGED':'CABIN    /    DRY',1565,67,18,wet?accent:ink,true,'right');
 for(const [x,name] of [[55,'WORN'],[412,'SUIT CARGO'],[847,wet?'OUT OF REACH':'SUPPLY LOCKER']]){
  label(name,x,158,22);box(x,171,42,3,accent)
 }
 const slots=[['HELMET','helmet'],['PRESSURE SUIT','suit'],null,['BREATHING UNIT'],['THERMAL LINING'],['FINS'],['AUXILIARY'],['SUIT MODULE']];
 slots.forEach((s,n)=>{
  if(!s)return;
  const x=n%2?207:54,y=194+Math.floor(n/2)*126;
  box(x,y,138,99,'#111617aa','#505c61');
  if(s[1])icon(s[1],x+8,y+4,122,91);
  else{
   ctx.save();ctx.setLineDash([5,5]);ctx.strokeStyle='#475056';ctx.strokeRect(x+7,y+7,124,85);ctx.restore();
   label('—',x+69,y+55,18,'#879194',false,'center')
  }
  label(s[0],x,y+118,15,muted)
 });
 label('HANDS',412,509,18);label('TOOL BELT',536,509,18);
 for(const [a,[x,y,w,h]] of Object.entries(fixed)){
  box(x,y,w,h,'#111517aa','#505c61');
  if(belt(a)){
   label(a==='one'?'01':'02',x+5,y+h+25,17,accent);
  }else if(a==='mounted')label('OXYGEN TANK',x,y+h+19,15,muted)
 }
 box(55,708,286,1,'#475056');label('CONDITIONS',55,756,16,muted);label('None',343,756,19,ink,false,'right');
 grid('suit');meter('suit',412,756,330);
 if(!wet){grid('locker');meter('locker',847,756,660)}
 else label('No adjacent storage',847,235,23,muted);
 for(const i of items)if(!wet||i.a!=='locker')tile(i);
 if(focus){
 const [n,w,h,m]=types[focus.k];
 label(({lamp:'Flashlight',scanner:'Field scanner',tank:'Oxygen cylinder',kit:'Medical kit',food:'Food ration',water:'Water ration'})[focus.k],848,653,23);
 label(w+' × '+h+'     /     '+m.toFixed(1)+' kg'+(focus.v?'     /     '+focus.v+' L':''),1507,653,19,ink,true,'right');
 label(tool(focus)?'Hands   /   Tool belt':focus.v?'Exchange in breathable air':'Cargo',848,687,17,muted,false)
 }else if(!wet)label('EMERGENCY STORES',847,655,17,muted);
 if(pad&&!drag&&!menu&&!radial){
 const [x,y,w,h]=rect({...cursor,k:'food'});box(x,y,w,h,'#edb25d18',accent)
 }
 if(target&&drag){
  const [x,y,w,h]=rect({...drag,...target}),err=why(drag,target);
  box(x,y,w,h,err?'#cc513a51':'#accea942',err?red:mint);
  icon(drag.k,x,y,w,h);label(err?'×':'✓',x+4,y+26,30,err?red:mint);
 }
 const msg=drag&&target?why(drag,target):note;
 label(msg|| (pad?'[A] Pick / place       [X] Transfer       [Y] Actions       [B] Cancel       [LB / RB] Region':'[LMB] Drag       [Ctrl + LMB] Transfer       [Alt + LMB] Equip       [RMB] Actions       [Esc] Cancel'),38,856,20,msg?red:muted);
 label(pad?'CONTROLLER':'KEYBOARD    /    MOUSE',1560,856,16,accent,true,'right');
 if(inspect){
 const i=inspect,[n,w,h,m]=types[i.k];
 box(0,0,1600,900,'#070b0ebd');box(540,184,520,532,'#171d22','#667075');
 label(n.toUpperCase(),580,236,23);label('×',1010,236,26,muted);
 icon(i.k,616,268,368,307);
 label(w+' × '+h+'    /    '+m+' kg',580,623,20);
 label(i.v?i.v+' L    /    exchange in dry air':tool(i)?'Tool belt   /   Hands':'Suit cargo   /   Locker',580,670,18,muted);
 }
 if(menu){
  const {x,y,actions}=menu;
  box(x,y,216,actions.length*39+12,'#141819fa','#898576');
  actions.forEach(([s],j)=>label(s,x+13,y+31+39*j,17,j===menu.j?accent:ink))
 }
 if(radial){
  box(0,0,1600,900,'#050809ae');
  for(const a of ['one','two']){
   const right=a==='two',x=right?910:690;
   ctx.beginPath();ctx.arc(800,450,191,right?-1.54:1.60,right?1.54:4.68);ctx.arc(800,450,42,right?1.54:4.68,right?-1.54:1.60,true);
   ctx.closePath();ctx.fillStyle=a===choice?'#60513b':'#252a2b';ctx.fill();ctx.strokeStyle=a===choice?accent:muted;ctx.stroke();
   const i=occupant(a);
   if(i)icon(i.k,x-65,370,130,145);
   label(i?types[i.k][0]:'EMPTY',x,533,16,ink,true,'center');
   label(right?'02':'01',x,366,15,muted,true,'center')
  }
  label('BELT',800,456,17,ink,true,'center');
  if(assigning){
   const old=occupant(choice);
   label('PUT ON BELT    /    '+(assigning.k==='lamp'?'FLASHLIGHT':'SCANNER'),800,211,23,ink,true,'center');
   label(old&&old!==assigning?'Return '+types[old.k][0]+' to '+({hand:'hands',suit:'suit cargo',locker:'locker'})[assigning.a]:'Store in '+(choice==='one'?'01':'02'),800,702,21,accent,true,'center');
   label(pad?'D-pad selects    /    A confirms    /    B cancels':'Click a section    /    Esc cancels',800,748,17,muted,true,'center')
  }else{
   const held=occupant('hand'),slot=occupant(choice);
   const hint=!choice?'Select a side':slot?(held?'Release to swap':'Release to equip'):(held?'Release to holster':'No change');
   label(hint+'    /    Esc cancels',800,688,19,ink,true,'center')
  }
 }
}

const crops={};
function crop(im){
 const [x,y,w,h]=im.dataset.crop.split(' ').map(Number);
 const c=document.createElement('canvas');c.width=w;c.height=h;
 c.getContext('2d').drawImage(im,x,y,w,h,0,0,w,h);
 return c
}
function at(x,y){
 for(const [a,r] of Object.entries(fixed))if(contains(r,x,y))return {a,x:0,y:0};
 for(const [a,[u,v,w,h]] of Object.entries(spaces))if((a!=='locker'||!wet)&&contains([u,v,w*cell,h*cell],x,y))return {a,x:Math.floor((x-u)/cell),y:Math.floor((y-v)/cell)};
 return null
}
const pos=e=>{const b=cv.getBoundingClientRect(),s=Math.min(b.width/1600,b.height/900);return [(e.clientX-b.left-b.width/2)/s+800,(e.clientY-b.top-b.height/2)/s+450]};
const hit=(x,y)=>items.find(i=>(!wet||i.a!=='locker')&&contains(rect(i),x,y));
function actions(i,x,y){
 const a=[];
 if(tool(i)){
  if(i.a!=='hand')a.push(['Equip',()=>equip(i)]);
  if(!belt(i.a))a.push(['Put on belt',()=>{assigning=i;choice=occupant('one')&&!occupant('two')?'two':'one';radial=true}]);
  if(i.a==='hand'||belt(i.a))a.push(['Stow',()=>transfer(i,'suit')]);
 }
 if(!wet&&spaces[i.a])a.push([i.a==='locker'?'Take':'To locker',()=>transfer(i,i.a==='locker'?'suit':'locker')]);
 if(i.k==='tank'&&i.a!=='mounted')a.push(['Exchange tank',()=>equip(i)]);
 if(spaces[i.a]||i.a==='mounted')a.unshift(['Inspect',()=>{note='';focus=i;inspect=i}]);
 menu={x:Math.min(x,1350),y:Math.min(y,590),actions:a,j:0}
}
function cancel(){inspect=assigning=null;drag=menu=target=null;radial=false;note='';paint()}
let dx=0,dy=0;
function hover(x,y){
 if(inspect)return;
 if(menu)menu.j=contains([menu.x,menu.y+6,216,menu.actions.length*39],x,y)?Math.floor((y-menu.y-6)/39):-1;
 else if(radial)choice=Math.abs(x-800)<8||Math.hypot(x-800,y-450)<42?null:x<800?'one':'two';
 else if(drag){
  target=at(x,y);
  if(target&&spaces[target.a]){target.x-=dx;target.y-=dy}
 }else focus=hit(x,y);
 paint()
}
cv.oncontextmenu=e=>e.preventDefault();
cv.onpointerdown=e=>{
 e.preventDefault();cv.focus();pad=false;note='';
 const [x,y]=pos(e);if(inspect)return cancel();
 if(menu){hover(x,y);menu.actions[menu.j]?.[1]();menu=null;paint();return}
 if(radial){const radius=Math.hypot(x-800,y-450);if(e.button!==0||radius<42||radius>191||Math.abs(x-800)<4)return cancel();choice=x<800?'one':'two';drawBelt();return}
 if(drag)return cancel();
 const i=focus=hit(x,y);
 if(!i){paint();return}
 if(e.button===2)actions(i,x,y);
 else if(e.ctrlKey){if(!wet)transfer(i,i.a==='locker'?'suit':'locker');else note='No adjacent locker'}
 else if(e.altKey)equip(i);
 else if(e.button===0){
  cv.setPointerCapture(e.pointerId);
  drag=i;target=at(x,y);dx=spaces[i.a]?target.x-i.x:0;dy=spaces[i.a]?target.y-i.y:0
 }
 paint()
};
cv.onpointermove=e=>{pad=false;hover(...pos(e))};
cv.onpointerup=e=>{
 if(!drag||pad)return;
 hover(...pos(e));
 if(target&&(target.a!==drag.a||spaces[drag.a]&&(target.x!==drag.x||target.y!==drag.y)))move(drag,target);
 drag=target=null;paint()
};
cv.onpointercancel=cancel;
cv.onblur=()=>{if(drag||menu||radial)cancel()};
function drawBelt(){
 if(!choice)return cancel();
 const i=occupant(choice);
 if(assigning){transfer(assigning,choice);assigning=null}
 else if(!i){const held=occupant('hand');if(held)transfer(held,choice);else note=''}
 else equip(i);
 radial=false;paint()
}
let cursor={a:'locker',x:0,y:0};
function key(k){
 if(inspect||k==='Escape')return cancel();
 if(k==='x'){if(!drag&&!menu&&!radial){choice=null;radial=true};paint();return}
 if(radial){if(k==='ArrowLeft'||k==='ArrowRight')choice=k==='ArrowLeft'?'one':'two';if(k==='Enter')drawBelt();paint();return}
 pad=true;
 if(menu){
  if(k==='ArrowDown'||k==='ArrowUp')menu.j=(menu.actions.length+menu.j+(k==='ArrowDown'?1:-1))%menu.actions.length;
  if(k==='Enter'){menu.actions[menu.j]?.[1]();menu=null}
  paint();return
 }
 note='';
 const regions=['mounted','hand','one','two','suit',...(wet?[]:['locker'])];
 if(!regions.includes(cursor.a))cursor={a:'suit',x:0,y:0};
 if(k==='['||k===']')cursor={a:regions[(regions.indexOf(cursor.a)+(k===']'?1:-1)+regions.length)%regions.length],x:0,y:0};
 const [,,w,h]=spaces[cursor.a]||[0,0,1,1];
 cursor.x=Math.max(0,Math.min(w-1,cursor.x+Number(k==='ArrowRight')-Number(k==='ArrowLeft')));
 cursor.y=Math.max(0,Math.min(h-1,cursor.y+Number(k==='ArrowDown')-Number(k==='ArrowUp')));
 const [x,y]=rect({...cursor,k:'food'}),i=hit(x+4,y+4);
 if(drag){target={...cursor};if(k==='Enter'){move(drag,target);drag=target=null}}
 else{
 focus=i;
 if(i&&k==='Enter'){drag=i;target={...cursor};dx=dy=0}
 if(i&&k==='t'&&!wet)transfer(i,i.a==='locker'?'suit':'locker');
 if(i&&k==='y')actions(i,x+20,y+20)
 }
 paint()
}
cv.onkeydown=e=>{if(['ArrowLeft','ArrowRight','ArrowDown','ArrowUp','x','Enter','t','y','Escape','[',']'].includes(e.key)){e.preventDefault();if(!e.repeat||e.key.startsWith('Arrow'))key(e.key)}};
cv.onkeyup=e=>{if(e.key==='x'&&radial&&!assigning)drawBelt()};
let prev=[];
function gamepad(){
 if(document.activeElement===cv&&navigator.getGamepads){
 const g=Array.from(navigator.getGamepads()).find(Boolean);
 if(g&&g.buttons[11]){
 if(g.buttons[11].pressed&&!prev[11])key('x');
 if(radial&&!assigning&&Math.abs(g.axes[2])<=.45&&g.buttons[11].pressed&&choice){choice=null;paint()}
 if(radial&&Math.abs(g.axes[2])>.45){choice=g.axes[2]<0?'one':'two';paint()}
 if(prev[11]&&!g.buttons[11].pressed&&radial&&!assigning)drawBelt();
 prev[11]=g.buttons[11].pressed
 }
 if(g)for(const [n,k] of Object.entries({0:'Enter',1:'Escape',2:'t',3:'y',4:'[',5:']',12:'ArrowUp',13:'ArrowDown',14:'ArrowLeft',15:'ArrowRight'})){
 const down=g.buttons[n]?.pressed;if(down&&!prev[n])key(k);prev[n]=down
 }
 }
 requestAnimationFrame(gamepad)
}
window.addEventListener('load',()=>{
 by('large').onclick=()=>cv.requestFullscreen();
 for(const k of [...Object.keys(types),'suit','helmet'])crops[k]=crop(by('i-'+k));
 ready=true;
 for(const b of document.querySelectorAll('[data-scene]'))b.onclick=()=>{pad=false;cursor={a:'locker',x:0,y:0};init(b.dataset.scene);cv.focus({preventScroll:true})};
 init('normal');gamepad()
});

