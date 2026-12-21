const el=id=>document.getElementById(id)
const plate=document.querySelector('#housing img')
const empty=el('socketArt').src, installed=document.querySelector('#housing .pair div:nth-child(2) img').src, movie=plate.src
el('still').onclick=()=>plate.src=installed
el('replay').onclick=()=>plate.src=movie+'?play='+Date.now()
let tanks, stock, yieldLeft, slot, running, fit, spareCart, last
const say=s=>el('hint').textContent=s
function reset(wake=false,low=false){
 tanks=wake?[200,200]:[low?24:40,80]
 stock=wake?100:120
 yieldLeft=wake?200:0
 spareCart=!wake
 slot=-1
 running=false
 fit=0
 last=performance.now()
 say(wake?'Starter cassette online. Watch storage rise.':'Select a tank or fit a fresh cassette.')
 render(last)
}
function transfer(id){
 if(id==='cart'){
  if(fit||!spareCart)return
  fit=performance.now()+2000
  say('Fitting cassette. Select socket to cancel.')
 }else{
  const next=id==='suit'?0:1
  running=false
  slot=next===slot?-1:next
  say(slot<0?'Tank returned to source.':'Tank seated. Press REFILL to draw from storage.')
 }
 render(performance.now())
}
for(const id of ['cart','spare','suit']){
 el(id).onclick=()=>transfer(id)
 el(id).ondragstart=e=>e.dataTransfer.setData('text/plain',id)
}
for(const id of ['socket','slot']){
 el(id).ondragover=e=>e.preventDefault()
 el(id).ondrop=e=>{
  e.preventDefault()
  const item=e.dataTransfer.getData('text/plain')
  if(id==='socket'?item==='cart':['suit','spare'].includes(item))transfer(item)
  else say('Item does not fit this slot.')
 }
}
el('socket').onclick=()=>{if(fit){fit=0;say('Fitting canceled. Cassette retained.')}else transfer('cart')}
el('slot').onclick=()=>{if(slot>=0)transfer(slot?'spare':'suit');else say('Choose the cargo tank or Use equipped tank.')}
el('run').onclick=()=>{running=!running;say(running?'Drawing from pod storage.':'Transfer stopped. Tank remains seated.')}
el('reset').onclick=()=>reset()
el('wake').onclick=()=>reset(true)
el('low').onclick=()=>reset(false,true)
el('expand').onclick=()=>el('stationUI').requestFullscreen()
function tick(now){
 const dt=Math.max(0,(now-last)/1000)
 last=now
 const rescue=Math.min(Math.max(0,30-tanks[0]),4*dt)
 tanks[0]+=rescue
 const sent=running?Math.min(200-tanks[slot],4*dt-(slot===0?rescue:0),stock):0
 stock-=sent
 if(running){
  tanks[slot]+=sent
  if(tanks[slot]>=200||stock<=0){
   running=false
   say(stock<=0?'Storage empty. Request again when available.':'Tank full. Select tank slot to return it.')
  }
 }
 const made=Math.min(yieldLeft,2*dt,1000-stock)
 stock+=made
 yieldLeft-=made
 if(fit && now>=fit){
  fit=0;spareCart=false;yieldLeft=1000
  say('Cassette seated. Stored oxygen retained.')
 }
 render(now)
 requestAnimationFrame(tick)
}
function render(now){
 const text=(id,t)=>{if(el(id).textContent!==t)el(id).textContent=t}
 const n=Math.floor
 text('amount','RESERVE   '+n(stock)+' / 1000 L')
 el('bank').value=stock
 text('rate','Generation   '+(yieldLeft>0&&stock<1000?2:0)+' L/s   ·   Cassette '+Math.ceil(yieldLeft/10)+'%')
 text('wristRead','WRIST   '+n(tanks[0])+' L'+(tanks[0]<30?'   EMERGENCY SUPPLY':''))
 text('cargoL',slot===1?'In slot':n(tanks[1])+' L')
 el('spare').disabled=slot===1
 el('spare').querySelector('img').hidden=slot===1
 el('cart').disabled=!spareCart||!!fit
 el('cart').style.visibility=spareCart?'visible':'hidden'
 el('suit').disabled=slot===0
 text('suit',slot===0?'Equipped in slot':'Use equipped tank')
 el('tankArt').style.opacity=slot<0?.16:1
 text('tankState',slot<0?'Insert tank':(slot?'Cargo ':'Suit ')+n(tanks[slot])+' L')
 const art=el('socketArt')
 const src=fit&&now<fit-1850?empty:installed
 if(art.src!==src)art.src=src
 const k=fit?Math.max(0,1-(fit-now)/2000):1
 const slide=Math.min(1,k*1.6)
 art.style.filter=yieldLeft<=0&&!fit?'grayscale(1) brightness(.6)':'none'
 art.style.transform='translateX('+(-25*(1-slide*slide*(3-2*slide)))+'%)'
 text('seatState',fit?'Fitting '+n(k*100)+'%':yieldLeft>0?'Online':'Replace')
 el('run').disabled=slot<0||tanks[slot]>=200||stock<=0
 text('run',running?'STOP':'REFILL')
}
reset()
requestAnimationFrame(tick)
