from pathlib import Path
import struct,json,tempfile,subprocess
from PIL import Image
root=Path(__file__).resolve().parent
def inspect(key):
    raw=(root/(key+'.glb')).read_bytes()
    magic,ver,size,n,kind=struct.unpack_from('<4sIII4s',raw)
    assert (magic,ver,size,kind)==(b'glTF',2,len(raw),b'JSON')
    doc=json.loads(raw[20:20+n])
    assert all('bufferView' in i for i in doc['images'])
    def data(idx):
        a=doc['accessors'][idx]
        v=doc['bufferViews'][a['bufferView']]
        start=28+n+v.get('byteOffset',0)
        return raw[start:start+v['byteLength']]
    shapes={}
    points=[]
    for node in doc['nodes']:
        tri=[]
        for p in doc['meshes'][node['mesh']]['primitives']:
            attr=p['attributes']
            assert {'NORMAL','TEXCOORD_0','POSITION'}<=attr.keys()
            xyz=data(attr['POSITION'])
            tri.append((xyz,data(p['indices']),data(attr['TEXCOORD_0'])))
            points.extend(tuple(a+b for a,b in zip(v,node.get('translation',(0,0,0)))) for v in struct.iter_unpack('<fff',xyz))
        shapes[node['name']]=tri
    dims=[round((max(a)-min(a))*100,2) for a in zip(*points)]
    print(key,dims,'outward',round(max(p[1] for p in points)*100,2))
    if key.endswith('Loose'):assert 14<=max(dims)<=18
    else:assert max(p[1] for p in points)<.16
    img=Image.open(root/(key+'.png'))
    assert img.size==(840,700) and min(img.getbbox()[:2])>0 and img.getbbox()[2]<840 and img.getbbox()[3]<700
    return shapes
for family in ('Copper','Iron','Carbon'):
    assert inspect(family+'Source')==inspect(family+'Loose')|inspect(family+'Depleted')
    icon=Image.open(root/'Icons'/(family.lower()+'.png'))
    assert icon.mode=='RGBA' and icon.size==(128,128) and icon.getchannel('A').getextrema()==(0,255)
with tempfile.TemporaryDirectory(dir=root) as tmp:
    page=Path(tmp)/'gallery.html'
    page.write_text((root/'gallery.html').read_text(encoding='utf8').replace('<title>',f'<base href="{root.as_uri()}/"><title>')+"""
<script>onload=()=>{
let ok=document.images.length===12&&document.documentElement.scrollWidth<=innerWidth
for(const a of document.links){
 a.click()
 ok=ok&&a.firstChild.naturalWidth>0&&box.open&&box.querySelector('img').src===a.href
 box.click()
 ok=ok&&!box.open
}
document.body.dataset.result=ok?'pass':'fail'
}</script>""",encoding='utf8')
    for w in [390,1200]:
        p=subprocess.run([r'C:\Program Files\Google\Chrome\Application\chrome.exe','--headless','--disable-gpu','--no-first-run','--disable-background-networking','--user-data-dir='+str(Path(tmp)/'profile'),f'--window-size={w},900','--dump-dom','--virtual-time-budget=1000',page.as_uri()],capture_output=True,timeout=35,check=True)
        assert b'data-result="pass"' in p.stdout,p.stderr[-500:]
        print('Chrome',w,'passed')
