
const box=document.querySelector('dialog')
document.querySelectorAll('a').forEach(a=>a.onclick=e=>{
 e.preventDefault()
 box.querySelector('img')?.remove()
 box.append(a.firstChild.cloneNode())
 box.showModal()
})
box.onclick=()=>box.close()
