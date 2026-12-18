"""Compare Blender exports at mesh, material, animation and transform level."""
from pathlib import Path
import json,struct,hashlib
root=Path(__file__).resolve().parent
def unpack(path):
    f=path.read_bytes()
    size=struct.unpack_from('<I',f,12)[0]
    g=json.loads(f[20:20+size])
    data=f[28+size:]
    def view(i):
        info=g['bufferViews'][i]
        a=info.get('byteOffset',0)
        return hashlib.sha256(data[a:a+info['byteLength']]).hexdigest()
    def value(i):
        a=g['accessors'][i]
        return dict(a,bufferView=view(a['bufferView']))
    def mesh(i):
        return [(value(p['indices']),{k:value(v) for k,v in p['attributes'].items()},g['materials'][p['material']]['name']) for p in g['meshes'][i]['primitives']]
    nodes=g['nodes']
    art={n['name']:dict(n,children=[nodes[j]['name'] for j in n.get('children',[])],mesh=mesh(n['mesh']) if 'mesh' in n else None) for n in nodes}
    tracks={}
    for anim in g['animations']:
        for ch in anim['channels']:
            t=ch['target']
            s=anim['samplers'][ch['sampler']]
            tracks[(nodes[t['node']]['name'],t['path'])]=value(s['input']),value(s['output'])
    imgs={im['name']:view(im['bufferView']) for im in g['images']}
    mat={m['name']:m for m in g['materials']}
    print(path.name,len(art),len(tracks),len(imgs),len(mat))
    return art,tracks,imgs,mat
a,b,c,d=unpack(root.parents[1]/'Pod/Pod-R2.glb')
u,v,w,x=unpack(root/'Pod-R3.glb')
assert a.keys()-u.keys()=={'Guide_Supplies','Guide mount','Guide mount.001','Kit bracket'}
for base,new in zip((a,b,c,d),(u,v,w,x)):
    diff=[k for k in new if new[k]!=base.get(k)]
    print('removed',base.keys()-new.keys(),'changed',len(diff),diff[:10])
    assert not diff
assert b==v
