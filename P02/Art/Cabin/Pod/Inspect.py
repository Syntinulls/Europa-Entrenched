"""Verify art-only GLB revision continuity against the shipped cabin model."""
import json,struct
from pathlib import Path
def inspect(path):
    data=path.read_bytes()
    size=struct.unpack_from('<I',data,12)[0]
    doc=json.loads(data[20:20+size])
    def raw(i):
        a=doc['accessors'][i]
        v=doc['bufferViews'][a['bufferView']]
        assert not v.get('byteStride') and not a.get('sparse') and not a.get('byteOffset')
        start=28+size+v.get('byteOffset',0)
        return data[start:start+v['byteLength']]
    meshes={}
    for n in doc['nodes']:
        if 'mesh' not in n:continue
        if n['name'].split('.')[0] in ['Skirt','Trunk','Hatch_Port','Hatch_Starboard','Display_Filter','Display_Clock','Guide_Supplies']:
            meshes[n['name']]=([n.get(k) for k in ['translation','rotation','scale']],[(raw(m['indices']),[raw(v) for k,v in sorted(m['attributes'].items())]) for m in doc['meshes'][n['mesh']]['primitives']])
    tracks=[]
    for anim in doc['animations']:
        for ch in anim['channels']:
            t=ch['target']
            if doc['nodes'][t['node']]['name']=='Hatch_Port' and t['path']=='translation':
                sampler=anim['samplers'][ch['sampler']]
                tracks.append((raw(sampler['input']),raw(sampler['output'])))
    print(path.name,len(meshes),len(tracks),sum(doc['accessors'][p['indices']]['count']//3 for m in doc['meshes'] for p in m['primitives']))
    assert tracks and len(meshes)>=12
    return meshes,tracks
p=Path(__file__).resolve().parent
assert inspect(p/'Pod.glb')==inspect(p/'Pod-R2.glb')
