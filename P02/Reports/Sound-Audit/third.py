"""Apply the director's second-round notes without touching previous WAVs."""
from master import base,digest,run,json,sf,measure
import re

def load(path):
    return json.loads((base/path).read_text(encoding='utf-8-sig'))

assert digest(base/'second.json')=='6f563f7f812b80cd7f6a0a37f0581e398669ad1b9465164df9bfe3a987488832'
rows=load('second.json')
picks=load('second-review.json')['picks']
briefs={
    'Item_Pickup':('Crack',0,'Short rock fracture and crumble'),
    'Tool_Draw':('Shift',-3,'Slow, soft textured draw'),
    'Tool_Stow':('Shift',-3,'Gentle downward slide'),
    'Wrist_Raise_v01':('Rustle',-6,'Low, quiet shifting rustle')
}
assert {k for k,v in picks.items() if v=='redo'}==briefs.keys()
hashes={digest(p) for p in (base/'Clips').rglob('*.mp3')}
fresh=[]
for r in rows:
    cue=r['cue']
    if cue not in briefs:
        assert picks[cue] in [o['id'] for o in r['options']]
        continue
    folder,trim,intent=briefs[cue]
    opts=next(t['options'] for t in load(f'Clips/{folder}/rows.json') if t['cue']==cue)
    assert len(opts)==3
    for o in opts:
        assert o['audio'].startswith('/Clips/'+folder+'/') and o['sources']
        for s in o['sources']:
            assert re.fullmatch('https?://creativecommons.org/(publicdomain/zero/1.0|licenses/by/[34].0)/?',s['license'])
            assert s['sha256'] in hashes and s['url'].startswith('https://freesound.org/')
    r.update(options=opts,intent=intent,round=3,trim_db=trim)
    fresh.append(r)
assert len(fresh)==4
run(fresh,None)
for r in rows:
    for o in r['options']:
        path=base/o['audio'][1:]
        assert digest(path)==o['sha256']
        if r in fresh:
            x,sr=sf.read(path)
            assert sr==48000 and abs(measure(x)+25-r['trim_db'])<1 and abs(x).max()<=.794329
            print(r['cue'],o['id'],round(len(x)/sr,3),o['level'],o['flags'])
target=base/'third.json'
data=json.dumps(rows,indent=2)
assert not target.exists() or target.read_text()==data
target.write_text(data)
print(digest(target))
