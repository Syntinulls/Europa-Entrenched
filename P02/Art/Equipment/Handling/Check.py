from pathlib import Path
import struct,json,hashlib
d=Path(__file__).resolve().parent
asset=d/'Handling.glb'
def glb(path):
    raw=path.read_bytes()
    n=struct.unpack_from('<I',raw,12)[0]
    return json.loads(raw[20:20+n]),raw[20+n:]
j,payload=glb(asset)
old,_=glb(d.parents[1]/'Carryover/P01-Step3/Wrist/Diver.glb')
def joints(g):return [g['nodes'][i]['name'] for i in g['skins'][0]['joints']]
assert joints(old)==joints(j)
assert 'meshes' not in j
clips={'Tool_Take':22,'Tool_Stow':18,'Tool_Swap':36}
assert {a['name'] for a in j['animations']}==set(clips)
for a in j['animations']:
    a['channels']=[c for c in a['channels'] if j['nodes'][c['target']['node']]['name'] in ['Bicep_R','Forearm_R','Hand_R']]
    assert len(a['channels'])==9
    a['samplers']=[a['samplers'][c['sampler']] for c in a['channels']]
    for i,c in enumerate(a['channels']):
        c['sampler']=i
    secs=max(j['accessors'][s['input']]['max'][0] for s in a['samplers'])
    assert abs(secs-clips[a['name']]/60)<1e-6
    print(a['name'],round(secs,4))
data=json.dumps(j,separators=(',',':')).encode()
data+=b' '*(-len(data)%4)
asset.write_bytes(struct.pack('<4sIII4s',b'glTF',2,len(data)+20+len(payload),len(data),b'JSON')+data+payload)
(d/'Import.csv').write_text('Asset,Bytes,SHA256\nHandling.glb,%d,%s\n'%(asset.stat().st_size,hashlib.sha256(asset.read_bytes()).hexdigest().upper()),encoding='ascii')
