"""Read the exported art back without loading the Unreal project."""
from pathlib import Path
from struct import unpack_from,iter_unpack
import json
data=Path(__file__).with_name('Bays-R2.glb').read_bytes()
size=unpack_from('<I',data,12)[0]
j=json.loads(data[20:20+size])
blob=data[28+size:]
def read(idx):
    a=j['accessors'][idx]
    v=j['bufferViews'][a['bufferView']]
    fmt={'SCALAR':'','VEC2':'2','VEC3':'3'}[a['type']]+{5126:'f',5123:'H',5125:'I'}[a['componentType']]
    assert not a.get('byteOffset') and not v.get('byteStride') and 'sparse' not in a
    off=v.get('byteOffset',0)
    return list(iter_unpack('<'+fmt,blob[off:off+v['byteLength']]))
def convert(v):
    return (v[0],-v[2],v[1])
def rounded(v):
    return tuple(round(x,5) for x in v)
tris=0
for n in j['nodes']:
    assert set(n)<=set(('mesh','name','translation'))
    pos=convert(n['translation'])
    pts=[]
    for p in j['meshes'][n['mesh']]['primitives']:
        a=p['attributes']
        assert set(a)=={'POSITION','NORMAL','TEXCOORD_0'}
        tris+=j['accessors'][p['indices']]['count']//3
        vv=[convert(v) for v in read(a['POSITION'])]
        pts.extend(tuple(x+y for x,y in zip(v,pos)) for v in vv)
        if n['name'].startswith('Display'):
            w,h,normal=(.576,.324,(-1,0,0)) if 'Fabricator' in n['name'] else (.64,.16,(0,1,0))
            assert {rounded(convert(v)) for v in read(a['NORMAL'])}=={normal}
            assert len(vv)==4 and len(read(p['indices']))==6
            assert j['materials'][p['material']]['name']==n['name'].replace('Display','Panel')
            for (x,y,z),(u,v) in zip(vv,read(a['TEXCOORD_0'])):
                assert rounded((x,y,z))==rounded((normal[1]*(.5-u)*w,normal[0]*(u-.5)*w,(.5-v)*h))
    lo=tuple(map(min,zip(*pts)))
    hi=tuple(map(max,zip(*pts)))
    print(n['name'],rounded(pos),rounded(lo),rounded(hi))
print(tris,'triangles')

