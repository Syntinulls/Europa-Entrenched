"""Combine the second review from local handoffs, leaving round one untouched."""
from master import base, digest, run, json, np, sf, measure
import re

def load(path):
    return json.loads((base/path).read_text(encoding='utf-8-sig'))

prior=load('mastered.json')
assert digest(base/'mastered.json')=='c11b03393ef3828dbfad5de7e85ce138a33010841e54bc67f50f3e1de556f8b1'
intents={
 'Fab_Cycle':'Looping assembly motor',
 'Fab_Lock':'Deep metal latch with a firm attack',
 'Item_Pickup':'One or two light mineral impacts',
 'Locker_Open':'Cabinet slides open',
 'Locker_Close':'Cabinet slides shut with a final thud',
 'Tool_Draw':'Soft swipe with a rigid texture',
 'Tool_Stow':'Descending textured swipe',
 'Tool_Swap':'Air and cloth rising then falling',
 'Filter_Seat':'Electronic scan, plastic catch and spark',
 'Refill_End':'Pressure release, metal snap and confirmation chime',
 'Wrist_Raise_v01':'Low plastic roll rising in pitch'
}
updated={}
hashes={digest(p) for p in (base/'Clips').rglob('*.mp3')}
for group in ['Motor','Stone','Cabinet','Swipe','Station']:
    for r in load('Clips/'+group+'/rows.json'):
        cue=r['cue']
        assert cue not in updated and len(r['options'])==3
        for o in r['options']:
            assert o['audio'].startswith('/Clips/'+group+'/') and o['sources']
            for s in o['sources']:
                assert re.fullmatch('https?://creativecommons.org/(publicdomain/zero/1.0|licenses/by/[34].0)/?',s['license'])
                assert s['sha256'] in hashes and s['url'].startswith('https://freesound.org/')
        updated[cue]=r['options']
assert updated.keys()==intents.keys()
fresh=[]
for r in prior:
    cue=r['cue']
    if cue in updated:
        old={s['id'] for o in r['options'] for s in o['sources']}
        assert not old.intersection(s['id'] for o in updated[cue] for s in o['sources'])
        r.update(options=updated[cue],intent=intents[cue],round=2)
        fresh.append(r)
run(fresh,None)
opts=[o for r in fresh for o in r['options']]
for r in prior:
    for o in r['options']:
        p=base/o['audio'][1:]
        assert digest(p)==o['sha256']
        x,sr=sf.read(p)
        assert sr==48000 and x.ndim==1 and abs(x).max()<=.794329 and abs(measure(x)+25)<1
        if r['cue']=='Fab_Cycle':
            print('Wrap delta',abs(x[-1]-x[0]),'99th percentile step',np.percentile(abs(np.diff(x)),99))
            assert abs(x[-1]-x[0])<np.percentile(abs(np.diff(x)),99)
target=base/'second.json'
data=json.dumps(prior,indent=2)
assert not target.exists() or target.read_text()==data
target.write_text(data)
print(len(opts),min(o['level'] for o in opts),max(o['level'] for o in opts),max(o['peak'] for o in opts),sum(bool(o['flags']) for o in opts),digest(target))
