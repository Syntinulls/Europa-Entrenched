from pathlib import Path
from PIL import Image
root=Path(__file__).resolve().parent
(root/'Icons').mkdir(exist_ok=True)
html="""<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Under the ice · First haul</title>
<style>
*{box-sizing:border-box}body{margin:auto;padding:3%;max-width:1500px;background:#09151c;color:#eaf3f5;font:16px/1.45 system-ui}
h1,h2,p,figure{margin:0}h1{font-size:clamp(24px,4vw,44px);font-weight:550;letter-spacing:-.03em}
h2{font-size:22px}p{color:#adbec5}small,figcaption{font:13px monospace;color:#8dd7ce;letter-spacing:.09em;text-transform:uppercase}
section{border-top:1px solid #32505b;margin-top:26px;padding-top:14px}
header,article{display:flex;align-items:center;gap:2%;justify-content:space-between}
figure{width:32%;background:radial-gradient(ellipse,#304653,#11242f)}
figcaption{padding:12px}img{display:block;width:100%}header img{width:128px}a{display:block;cursor:zoom-in}
a:hover,a:focus-visible{background:#aaccee12;outline:1px solid #81cdc3}
dialog{background:#192d37;padding:0;border:1px solid #648e95;max-width:96vw;color:white}
dialog::backdrop{background:#01090ddd}dialog img{max-height:88vh;object-fit:contain;cursor:zoom-out}
button{position:absolute;right:5px;top:5px;background:#09151c;color:white;padding:10px;border:none;cursor:pointer}
@media(max-width:650px){article{display:block}figure{width:100%;margin-top:10px}header img{width:96px}}
</style><main><small>04 / Mineral samples</small><h1>Under the ice</h1>
<p>Compare each fragment with the pocket it leaves behind. Select a render to enlarge it.</p>"""
for name,title,mass,desc in [
    ('Copper','Copper ore','1','A fan of copper blades with green deposits at the root.'),
    ('Iron','Iron ore','1.5','A compact cluster of steel-grey facets with rust along the breaks.'),
    ('Carbon','Carbon-rich rock','0.5','Thin black plates split along parallel seams.')]:
    src=Image.open(root/(name+'Loose.png')).convert('RGBA')
    src=src.crop(src.getbbox())
    src.thumbnail((116,116),Image.Resampling.LANCZOS)
    out=Image.new('RGBA',(128,128))
    out.paste(src,((128-src.width)//2,(128-src.height)//2))
    icon='Icons/'+name.lower()+'.png'
    out.save(root/icon)
    html+=f'<section><header><div><small>1 × 1 · {mass} kg</small><h2>{title}</h2><p>{desc}</p></div><a href="{icon}"><img src="{icon}" alt="{title} inventory icon"></a></header><article>'
    for state,label in [('Source','In the ice'),('Loose','Loose fragment'),('Depleted','After pickup')]:
        path=name+state+'.png'
        html+=f'<figure><a href="{path}"><img src="{path}" alt="{title} · {label}"></a><figcaption>{label}</figcaption></figure>'
    html+='</article></section>'
html+="""</main><dialog><button>Close ×</button></dialog><script>
const box=document.querySelector('dialog')
document.querySelectorAll('a').forEach(a=>a.onclick=e=>{
 e.preventDefault()
 box.querySelector('img')?.remove()
 box.append(a.firstChild.cloneNode())
 box.showModal()
})
box.onclick=()=>box.close()
</script></html>"""
(root/'gallery.html').write_text(html,encoding='utf8')
