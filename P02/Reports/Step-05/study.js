const el=id=>document.getElementById(id)
const meter=document.querySelector('progress')
let selected, stock, repaired, job, output, interval, away
function play(id){
  const audio=el(id)
  audio.currentTime=0
  audio.play().catch(()=>{})
}
function reset(copper=2,ready=false){
  clearInterval(interval)
  document.querySelectorAll('audio').forEach(a=>a.pause())
  stock={copper:ready?0:copper,iron:ready?1:2,carbon:2,Medium:0,Cassette:0}
  selected='refine'
  repaired=ready
  job=output=''
  away=el('full').checked=false
  advance(0)
  draw()
}
function row(key,n){
  const committed=job==='ASSEMBLING' || output
  return '<div class="row"><img alt="" src="'+el(key).src+'"><span>'+key.toUpperCase()+'</span><b class="'+(!committed && stock[key]<n?'low':'')+'">'+(committed?'× '+n:stock[key]+' / '+n)+'</b></div>'
}
function draw(){
  el('cargo').innerHTML='Suit cargo '+Object.entries(stock).map(([key,count])=>
    '<span title="'+key+'"><img alt="'+key+'" src="'+el(key).src+'"> × '+count+'</span>').join('')
  const ready=stock.copper>=2 && stock.iron>=1
  el('status').textContent=away?'AWAY':job || (output?'OUTPUT READY':repaired?'ONLINE':'SERVICE')
  el('service').hidden=repaired
  el('recipes').hidden=!repaired || away
  el('add').disabled=repaired || ready
  el('handle').setAttribute('aria-disabled',!ready)
  const instant=selected==='refine'
  const possible=instant?stock.carbon>=2:stock.Medium && stock.iron
  const item=instant?'Medium':'Cassette'
  el('cost').previousElementSibling.hidden=!!output || job==='ASSEMBLING'
  el('cost').innerHTML=!repaired?row('copper',2)+row('iron',1):instant?row('carbon',2):row('Medium',1)+row('iron',1)
  for(const [id,key,label,time] of [['refine','Medium','Filter medium','Instant'],['assemble','Cassette','Filter cassette','6 seconds']]){
    const card=el(id)
    card.innerHTML='<img alt="" src="'+el(key).src+'"><span>'+label+'<small>'+time+'</small></span>'
    card.setAttribute('aria-pressed',id===selected)
    card.disabled=!!(job || output)
  }
  el('title').textContent=repaired?'Output':'Service'
  el('tray').hidden=!repaired
  el('tray').innerHTML='<img alt="Filter '+item.toLowerCase()+'" src="'+el(item).src+'">'
  el('collect').hidden=!output
  el('collect').disabled=!output || el('full').checked
  el('away').disabled=!repaired
  el('away').textContent=away?'Return':'Look away'
  document.querySelector('.panels').hidden=away
  el('handle').hidden=repaired
  el('craft').hidden=!repaired || !!output
  el('craft').disabled=!!job
  el('craft').setAttribute('aria-disabled',!!job || !possible)
  el('craft').setAttribute('aria-busy',job==='ASSEMBLING')
  meter.hidden=away || !job
  el('hint').textContent=output && el('full').checked?'Pack full':!repaired && !ready?'Missing copper':''
}
function advance(f){
  meter.value=f
}
function timed(name,ms,finish){
  job=name
  const start=performance.now()
  draw()
  interval=setInterval(()=>{
    const f=Math.min(1,(performance.now()-start)/ms)
    advance(f)
    if(f===1){
      clearInterval(interval)
      job=''
      finish()
      advance(0)
      draw()
    }
  },25)
}
function hold(){
  if(job || repaired)return
  if(el('handle').ariaDisabled==='true')return play('Denied')
  play('Engage')
  timed('REPAIRING',3000,()=>{
    stock.copper-=2
    stock.iron--
    repaired=true
    play('Lock')
  })
}
function release(){
  if(job!=='REPAIRING')return
  clearInterval(interval)
  job=''
  advance(0)
  draw()
}
el('handle').onpointerdown=e=>{
  if(e.button!==0)return
  el('handle').setPointerCapture(e.pointerId)
  hold()
}
el('handle').onlostpointercapture=release
window.addEventListener('blur',release)
window.addEventListener('keydown',e=>{
  if(e.target.closest('details,input,textarea') || e.repeat)return
  if(e.code==='KeyE' || (e.target===el('handle') && e.code==='Space')){e.preventDefault();hold()}
})
window.addEventListener('keyup',e=>{if(['Space','KeyE'].includes(e.code))release()})
const preview=el('preview')
el('expand').hidden=!document.fullscreenEnabled
el('expand').onclick=()=>document.fullscreenElement?document.exitFullscreen():preview.requestFullscreen()
document.addEventListener('fullscreenchange',()=>{
  el('expand').textContent=document.fullscreenElement?'Exit fullscreen':'Fullscreen'
})
el('cassetteStart').onclick=()=>{
  reset(2,true)
  stock.carbon=0
  stock.Medium=1
  selected='assemble'
  draw()
}
el('reset').onclick=()=>reset()
el('short').onclick=()=>reset(1)
el('online').onclick=()=>reset(2,true)
el('add').onclick=()=>{stock.copper++;draw()}
el('away').onclick=()=>{away=!away;draw()}
el('full').onchange=draw
for(const id of ['refine','assemble']){
  el(id).onclick=()=>{if(selected!==id)play('Select');selected=id;draw()}
}
el('craft').onclick=()=>{
  if(!repaired || job || output || away)return
  if(el('craft').ariaDisabled==='true')return play('Denied')
  play('Press')
  if(selected==='refine'){
    stock.carbon-=2
    output='Medium'
    play('Ready')
    draw()
  }else{
    stock.iron--
    stock.Medium--
    play('Cycle')
    timed('ASSEMBLING',6000,()=>{output='Cassette';play('Ready')})
  }
}
el('collect').onclick=()=>{play('Press');stock[output]++;if(output==='Medium')selected='assemble';output='';draw()}
reset(2,true)

{
  const player=el('listen')
  function stopBank(){
    player.pause()
    player.currentTime=0
    el('playing').value='Idle'
    el('bank').querySelector('.active')?.classList.remove('active')
  }
  el('silence').onclick=stopBank
  player.onended=stopBank
  el('bank').onclick=event=>{
    const link=event.target.closest('a')
    if(!link)return
    event.preventDefault()
    stopBank()
    document.querySelectorAll('audio').forEach(a=>a.pause())
    const mixed=el('bed').checked
    // Resolve through the report's actual links, including the desk mount.
    player.src=mixed?el('voices').querySelector('a[href$="'+link.dataset.mix+'"]').href:link.href
    player.volume=mixed?1:.81
    el('direct').href=player.src
    el('direct').hidden=false
    link.classList.add('active')
    el('playing').value=link.getAttribute('aria-label')
    player.play().catch(e=>{
      if(e.name!=='AbortError')el('playing').value='Try the direct WAV link · '+e.name
    })
  }
}
