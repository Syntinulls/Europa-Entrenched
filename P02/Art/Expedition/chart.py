"""Illustrative route and GLB clearance checks in local metres."""
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
import json,struct,math
root=Path(__file__).parent
out=root/'Route'
im=Image.new('RGB',(1680,720),'#08171e')
d=ImageDraw.Draw(im)
def label(x,y,t,c='#def2ef',size=24):
    font=ImageFont.truetype(str(root.parent/'Carryover/Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf'),size)
    d.text((x,y),t,c,font)
def point(x,y):return (105+18*x,315+13*y)
for i in range(9):
    x,y=point(i*10,0)
    d.line((x,84,x,640),'#153341')
    label(x-9,644,str(i*10)+' m','#75929e',20)
label(40,20,'04   /   CEILING TRAVERSE     +     ROUTE STUDY',size=28)
label(1240,24,'HATCH-RELATIVE   /   m','#71dfd7',22)
nodes=[(0,0),(10,0),(28,0),(68,-9),(74,18)]
for i,j in [(0,1),(1,2),(2,3),(2,4)]:
    d.line([point(*nodes[i]),point(*nodes[j])],'#6ee3db',4)
for idx,(name,haul,offset) in enumerate([('Hatch','POD',-112),('Practice','Cu 1   Fe 1   Ice 4',98),('Ridge','Cu 2   Fe 2',-158),('Band','C 3   Fe 1',-105),('Spur','Cu 1   Fe 1   C 2',-158)]):
    a,b=nodes[idx]
    x,y=point(a,b)
    if idx:
        with open(out/(name+'.glb'),'rb') as f:
            f.seek(12)
            n,tag=struct.unpack('<I4s',f.read(8))
            doc=json.loads(f.read(n))
            f.read(8)
            buf=f.read()
        verts=[]
        node,=doc['nodes']
        assert not set(node).intersection({'rotation','translation','scale','matrix'})
        ice=next(m for m in doc['materials'] if m['name']=='Drift_PressureIce')
        maps=ice['pbrMetallicRoughness']
        for tex in [ice['normalTexture'],maps['baseColorTexture'],maps['metallicRoughnessTexture']]:
            embedded=doc['images'][doc['textures'][tex['index']]['source']]
            view=doc['bufferViews'][embedded['bufferView']]
            offset=view.get('byteOffset',0)
            assert struct.unpack_from('>II',buf,offset+16)==(2048,2048)
        triangles=0
        for piece in doc['meshes'][0]['primitives']:
            assert 'TEXCOORD_0' in piece['attributes']
            triangles+=doc['accessors'][piece['indices']]['count']//3
            acc=doc['accessors'][piece['attributes']['POSITION']]
            view=doc['bufferViews'][acc['bufferView']]
            off=view.get('byteOffset',0)+acc.get('byteOffset',0)
            for k in range(acc['count']):
                right,z,back=struct.unpack_from('<fff',buf,off+k*view.get('byteStride',12))
                verts.append((right,z,back))
                px,py=point(a-back,b+right)
                d.point((px,py),'#83b1c2' if name!='Band' else '#887b66')
        clear=min(abs(v[0]) for v in verts)
        print(name,triangles,round(clear,3),round(min(v[1] for v in verts),2))
        assert clear>=[0,.48,1.51,1.06,.74][idx]-.001
    d.ellipse((x-9,y-9,x+9,y+9),'#f9c584')
    xx=x-(122 if idx>=3 else 38)
    label(xx,y+offset,name.upper(),'#ffc483')
    label(xx,y+offset+32,haul)
label(660,520,'RETURN VIA THE CLEFT','#69dfd3',21)
label(660,562,'Trace first. Lamps on approach.','#9abdc6',19)
im.save(out/'Chart.png')
