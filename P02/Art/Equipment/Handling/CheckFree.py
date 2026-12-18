"""Check free action coverage, timings and unchanged body channels. Build review loops."""
from pathlib import Path
import struct,json,hashlib
from PIL import Image
d=Path(__file__).resolve().parent
def read(path):
    p=path.read_bytes()
    n=struct.unpack_from('<I',p,12)[0]
    g=json.loads(p[20:20+n])
    def data(i):
        a=g['accessors'][i]
        v=g['bufferViews'][a['bufferView']]
        start=28+n+v.get('byteOffset',0)+a.get('byteOffset',0)
        return p[start:start+v['byteLength']]
    names=[g['nodes'][i]['name'] for i in g['skins'][0]['joints']]
    actions={}
    for a in g['animations']:
        tracks={}
        for c in a['channels']:
            t=c['target']
            s=a['samplers'][c['sampler']]
            tracks[g['nodes'][t['node']]['name'],t['path']]=(data(s['input']),data(s['output']))
        actions[a['name']]=tracks
    return names,actions
names,actions=read(d/'Free.glb')
old,source=read(d.parents[1]/'Carryover/P01-Step3/Wrist/Diver.glb')
assert names==old and len(names)==20 and len(actions)==4
for name,end in [('Fin_Cruise',72),('Fin_Sprint',40),('Hatch_Dive',107),('Hatch_Return',121)]:
    key='Free_'+name
    tracks=actions[key]
    assert len(tracks)==60 and tracks.keys()==source[name].keys()
    changed={k[0] for k,v in tracks.items() if source[name][k]!=v}
    print(key,changed)
    assert changed-{'Lamp'}=={'Bicep_R','Forearm_R','Hand_R'}
    for times,values in tracks.values():
        assert abs(struct.unpack_from('<f',times,len(times)-4)[0]-end/60)<1e-6
    frames=[Image.open(d/'Frames'/f'{key}{i:02}.png').convert('RGB') for i in range(13)]
    if name.startswith('Fin'):frames.pop()
    frames[0].save(d/(key+'.webp'),save_all=True,append_images=frames[1:],quality=91,loop=0,
                   duration=[round(end/60*1000/12)]*12+([500] if len(frames)==13 else []))
locker=(d.parent/'Stores/Locker.glb').read_bytes()
g=json.loads(locker[20:20+struct.unpack_from('<I',locker,12)[0]])
lamp=next(n for n in g['nodes'] if n['name']=='Lamp')
materials=[g['materials'][p['material']] for p in g['meshes'][lamp['mesh']]['primitives']]
assert not any(any(m.get('emissiveFactor',[])) for m in materials)
manifest=d.parent/'Import.csv'
rows=manifest.read_text().splitlines()
lines=[rows[0]]
for row in rows[1:]+['Handling/Free.glb']:
    path=row.split(',')[0]
    data=(d.parent/path).read_bytes()
    line=f'{path},{len(data)},{hashlib.sha256(data).hexdigest().upper()}'
    if path not in ('Handling/Free.glb','Stores/Locker.glb'):assert line==row
    if line not in lines:lines.append(line)
manifest.write_bytes(('\n'.join(lines)+'\n').encode())
print(len(lines)-1,'assets')
