
const el=id=>document.getElementById(id), png=s=>'Preview/'+s+'.png'
function tabs(id,names,action){
 const buttons=names.map((s,i)=>{
   const b=document.createElement('button')
   b.textContent=s
   b.onclick=()=>{buttons.forEach(v=>v.setAttribute('aria-pressed',v===b));action(i)}
   el(id).append(b)
   return b
 })
 buttons[0].click()
 return i=>buttons[i].click()
}
let stage=0,timeout
function resetPrompt(){clearTimeout(timeout); for(const id of ['service','cell','aim'])el(id).src=png('Cell-Craft')}
function attempt(service=false){
 resetPrompt();
 if(service){el('service').src=png(stage===1?'Service-Ready':'Service-Short')}
 else if(stage!==4){el('aim').src=el('cell').src=png(stage===6?'Cell-Ready':stage===2||stage===3?'Cell-B':'Cell-Short')}
 timeout=setTimeout(resetPrompt,2500)
}
const state=tabs('states',['Short','Fabricator ready','A fitted','B fitted','Power stable','Machine online','Both cells made'],i=>{
 const repaired=i>=2
 el('fab').src=png(repaired?'Fabricator-Online':i?'Fabricator-Ready':'Fabricator')
 el('svcTitle').hidden=el('damage').hidden=el('service').hidden=repaired
 stage=i;resetPrompt();el('attempt').disabled=i===4;el('aim').hidden=i===4||el('bg').alt!=='Cell reticle'
 el('clock').src=png(i===4?'Stable':'Clock')
 el('cells').src=png(['Cells','Cells','Cells-A','Cells-B','Cells-Stable','Cells','Cells'][i])

 el('cellTitle').hidden=el('cell').hidden=i===4
})
tabs('filters',['Failed','Inspect','Repaired'],i=>el('filterFace').src=png(['Filter','Filter-Inspect','Filter-Online'][i]))
let current=0,previous=0
const view=tabs('views',['Cabin','Water','Inventory','Vitals','Log','Scanner','Flashlight','Cell reticle'],i=>{
 current=i
 const raised=i===3||i===4
 if(!raised)previous=i
 el('scene').className=i===2?'inventory':''
 resetPrompt();el('aim').hidden=i!==7||stage===4
 el('bg').hidden=i===1||i===5||i===6
 if(!el('bg').hidden)el('bg').src=i===7?'Cabin.webp':['Cabin.webp','','Inventory.webp',png(previous===1?'Vitals-Low':'Vitals'),png('Log')][i]
 el('bg').alt=['Cabin','Water','Inventory','Vitals','Log','Scanner','Flashlight','Cell reticle'][i]
 el('warning').hidden=previous!==1
 el('strip').src=png('Controls'+['','','-Inventory','-Wrist','-Wrist','-Scanner','-Lamp',''][i])
 el('wristTarget').hidden=!raised
})
el('cellTitle').onclick=()=>attempt()
el('svcTitle').onclick=()=>attempt(true)
el('attempt').onclick=()=>{view(7);attempt()}
el('beltError').onclick=()=>{
 view(0);el('aim').hidden=false;el('aim').src=png('Belt-Empty')
 timeout=setTimeout(()=>view(0),2500)
}
document.addEventListener('keydown',e=>{if(e.code==='KeyE'&&current===7&&!e.repeat)attempt()})
el('wristTarget').onclick=()=>view(current===3?4:3)
el('wristTarget').oncontextmenu=e=>{e.preventDefault();el('wristTarget').click()}
document.addEventListener('keydown',e=>{if(e.code==='KeyQ'&&!e.repeat)view(current===3||current===4?previous:3)})
const masks='Clock Reserve Trip Zero Stable Cells Cells-A Cells-B Cells-Stable Fabricator Fabricator-Ready Fabricator-Online Filter Filter-Inspect Filter-Online Vitals Log'.split(' ')
for(const key of masks.concat('Vitals-Low Cell-Short Cell-Ready Cell-B Service-Short Service-Ready Controls Controls-Wrist Controls-Scanner Controls-Lamp Controls-Inventory Cell-Craft Belt-Empty Damage'.split(' '))){
 const path=key==='Damage'?'Damage.png':png(key)
 const fig=document.createElement('figure')
 fig.innerHTML='<a target="_blank" href="'+path+'"><img alt="'+key+'" src="'+path+'"></a><figcaption>'+key+(masks.includes(key)?'<a target="_blank" href="Sharp/'+key+'.png">Mask ↗</a>':'')+'</figcaption>'
 el('catalog').append(fig)
}
