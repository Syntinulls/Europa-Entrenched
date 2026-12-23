import json, sys, hashlib, re
from pathlib import Path
base = Path(__file__).resolve().parent
sys.path.insert(0,str(base/'.audio'))
import numpy as np
import soundfile as sf

def read(name):
    return json.loads((base/name).read_text())

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

root = base.parents[1]
selection = read('selection.json')
short = read('shortlist.json')
catalog = read('catalog.json')
assert set(selection['ids']) == {r[0] for r in short['rows']}
assets = list((root/'Unreal/Content/P02/Sound').glob('*.uasset'))
assert {p.stem for p in assets} == set(catalog)
for asset in assets:
    row = catalog[asset.stem]
    src = root/row['source']
    md5 = re.search(rb'FileMD5" : "(\w+)"',asset.read_bytes())[1].decode().lower()
    assert digest(src)==row['sha256'] and hashlib.md5(src.read_bytes()).hexdigest()==md5
print(len(assets),'verified')
(base/'Clips').mkdir(exist_ok=True)
rate = 48000
# Approximate event boundaries in seconds, from preview amplitude envelopes.
starts = {317334:(.14,3.82),508383:(.57,6.94),522043:(1.86,19.84),
          236321:3.02,165861:.02,418013:0,239959:.89,412264:.37,
          412263:.68,425247:1.49,416080:0,25709:.62,457294:0,
          467882:0,520514:0,383103:.02,399588:2.45}
def excerpt(n,t,cue):
    x,r = sf.read(base/'Library'/f'{n}.mp3',always_2d=True)
    x = x.mean(axis=1)
    start = starts.get(n)
    size = min(round(t*r),len(x))
    if isinstance(start,tuple):
        start = start[cue=='Locker_Close']
    if n==25709 and cue=='Refill_End':
        start = len(x)/r-t
    if start is None:
        step = r//100
        energy = np.cumsum(np.r_[0.,x[:len(x)//step*step].reshape(-1,step).var(axis=1)])
        width = max(1,int(size*.84/step))
        start = max(0,np.argmax(energy[width:]-energy[:-width])*.01-.035)
    i = max(0,min(round(start*r),len(x)-size))
    x = x[i:i+size]
    y = np.interp(np.arange(round(len(x)*rate/r))*r/rate,np.arange(len(x)),x)
    y -= y.mean()
    attack = min(len(y)//5,144)
    tail = min(len(y)//4,round(rate*(.14 if t>1 else .035)))
    y[:attack] *= np.linspace(0,1,attack)
    y[-tail:] *= np.linspace(1,0,tail)**2
    assert abs(y).max()>.0001,n
    return y/abs(y).max(),i/r

choices = []
for cue,intent,*items in short['rows']:
    row = selection['cues'][cue]
    assert row == catalog[cue]
    current,r = sf.read(root/row['source'])
    t = len(current)/r
    opts = []
    choices.append(dict(cue=cue,intent=intent,current='/current/'+cue,options=opts,**row))
    for item in items:
        ids = str(item).split('+')
        data = []
        y = np.zeros(round(t*rate))
        for j,key in enumerate(ids):
            meta = read('Library/'+key+'.json')
            assert meta['sha256']==digest(base/'Library'/(key+'.mp3'))
            assert meta['id']==int(key) and meta['username']==short['sources'][key]['user']
            lic = meta['license'].rstrip('/').split('/')
            label = ('CC0 ' if lic[-2]=='zero' else 'CC BY ')+lic[-1]
            offset = {'Tool_Swap':.24,'Filter_Seat':.16,'Wrist_Raise_v01':.18}.get(cue,0)
            duration = t-offset if j else {'Tool_Swap':.28,'Filter_Seat':.33}.get(cue,t)
            x,start = excerpt(int(key),duration,cue)
            at = round(j*offset*rate)
            y[at:at+len(x)] += x*(.65 if j and cue!='Tool_Swap' else 1)
            data.append(dict(label=label,start=start,**{k:meta[k] for k in ('id','name','username','url','license','sha256')}))
        y *= min(.84/abs(y).max(),np.sqrt(np.mean(current**2)/np.mean(y**2)))
        path = base/'Clips'/f'{cue}-{item}.wav'
        sf.write(path,y,rate,subtype='PCM_24')
        assert sf.info(path).frames==len(y) and np.std(y)>.0005
        opts.append(dict(id=int(ids[0]),name=' + '.join(d['name'] for d in data),
                         username=' + '.join(d['username'] for d in data),
                         license=' + '.join(d['label'] for d in data),url=data[0]['url'],
                         sources=data,audio='/Clips/'+path.name,sha256=digest(path)))
    print(cue,len(opts))
(base/'choices.json').write_text(json.dumps(choices,indent=2))
print(digest(base/'choices.json'))
