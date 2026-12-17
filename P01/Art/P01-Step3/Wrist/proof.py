"""Python 3 and Pillow. Compare sampled channels and assemble the repeatable preview."""
from pathlib import Path
import struct,json
from PIL import Image
d=Path(__file__).resolve().parent
def read(file):
    raw=file.read_bytes()
    size=struct.unpack_from('<I',raw,12)[0]
    j=json.loads(raw[20:20+size])
    def chunk(k):
        a=j['accessors'][k]
        v=j['bufferViews'][a['bufferView']]
        i=size+28+v.get('byteOffset',0)
        return raw[i:i+v['byteLength']]
    print(len(j['meshes']),len(j['skins'][0]['joints']),len(j['animations']))
    return {a['name']:{(j['nodes'][c['target']['node']]['name'],c['target']['path']):tuple(chunk(a['samplers'][c['sampler']][k]) for k in ('input','output')) for c in a['channels']} for a in j['animations']}
old=read(d.parents[1]/'P01-Final/Diver/Diver.glb')
new=read(d/'Diver.glb')
print([a for a in old if old[a]!=new[a]])
print(max(struct.unpack_from('<f',v[0],len(v[0])-4)[0] for v in new['Wrist_Check'].values()))
frames=[Image.open(d/f'frames/{i:02d}.png').convert('RGB') for i in range(27)]
loop=frames+frames[-2:0:-1]
loop[0].save(d/'Wrist.webp',save_all=True,append_images=loop[1:],loop=0,duration=[550]+[17,16,17]*8+[17]+[1450]+[13,13,12,13,13]*5,quality=90)
