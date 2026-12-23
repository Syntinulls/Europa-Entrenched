"""Rebuild separate station layers and their timed comparison edits."""
from station import folder, base, read, digest, sf, np, json
rate=48000
def times(seconds):
    return np.arange(round(seconds*rate))/rate

def tone(phase):
    return np.sin(2*np.pi*phase)

def take(n,air=False):
    x,r,h=read(n)
    peak=np.max(abs(x))
    start=max(0,np.argmax(abs(x)>peak*.12)-480) if air else max(0,np.argmax(abs(x))-1800)
    x=x[start:start+(31200 if air else 10560)]
    x=x-x.mean()
    t=np.arange(len(x))/rate
    x*=np.minimum(1,t/.002)*np.minimum(1,(t[-1]-t)/.035)
    if air:x*=np.exp(-3*t)
    label='CC0 1.0' if '/zero/' in r['license'] else 'CC BY '+r['license'].strip('/').split('/')[-1]
    sources.append(dict(id=n,label=label,sha256=h,start=round(start/rate,5),**{k:r[k] for k in ['name','url','license','username']}))
    return x

def layer(name,x,at,level):
    # Match active 40 ms energy while keeping sharp transients under control.
    blocks=np.pad(x,(0,-len(x)%1920)).reshape(-1,1920)
    x=x*level/max(np.sqrt((blocks**2).mean(1)).max(),abs(x).max()/9)
    parts.append((name,x,round(at*rate)))

def scan(i):
    length=[.52,.69,.43][i]
    t=times(length)
    f=[420,305,545][i]
    phase=f*t+(140+60*i)*t*t+.11*tone(9*t)
    wave=tone(phase)+.38*tone(phase*2.01)+.14*tone(phase*3)
    wave*=.7+.3*tone((19+3*i)*t+11*t*t)
    layer('scan',wave*np.minimum(1,t/.04)*np.minimum(1,(length-t)/.055),0,.54)
    layer('seat',take([151778,686167,211175][i]),length-.025,1)
    t=times(.108)
    rng=np.random.default_rng(95+i)
    zap=.35*rng.normal(size=len(t))+tone((2850-400*i)*t-10300*t*t)
    zap*=np.minimum(1,t/.001)*np.exp(-36*t)*(.7+.3*tone(76*t))
    layer('spark',zap,length+.024,.5)

def release(i):
    air=take([803062,511853,237245][i],True)
    end=len(air)/rate
    layer('vent',air,0,.83)
    layer('catch',take([789922,698129,457454][i]),end+.008,1)
    t=times(.55)
    chime=np.zeros_like(t)
    for j,f in enumerate([(523,784),(392,494,587),(659,880)][i]):
        u=np.maximum(0,t-.093*j)
        chime+=(tone(f*u)+.18*tone(2*f*u))*np.exp(-11*u)*np.minimum(1,u/.009)
    layer('ready',chime*np.minimum(1,(.55-t)/.04),end+.16,.55)

rows=[]
for cue,make,titles in [
    ('Filter_Seat',scan,['Pulse scan','Low sweep','Quick chirp']),
    ('Refill_End',release,['Clear fifth','Three-note rise','Short confirmation'])]:
    row=next(r for r in json.loads((base/'choices.json').read_text()) if r['cue']==cue)
    row['options']=[]
    for i,title in enumerate(titles):
        parts,sources=[],[]
        make(i)
        mix=np.zeros(max(k+len(x) for _,x,k in parts))
        for name,x,k in parts:mix[k:k+len(x)]+=x
        gain=.85/abs(mix).max()
        p=folder/f'{cue}-{i}.wav'
        sf.write(p,mix*gain,rate,subtype='PCM_24')
        for name,x,k in parts:sf.write(folder/f'{p.stem}-{name}.wav',x*gain,rate,subtype='PCM_24')
        row['options'].append(dict(id='+'.join(str(s['id']) for s in sources),name=title,
            username=' + '.join(s['username'] for s in sources),license=' / '.join(dict.fromkeys(s['label'] for s in sources)),
            sources=sources,url=sources[0]['url'],audio='/Clips/Station/'+p.name,sha256=digest(p),
            layers={name:k/rate for name,x,k in parts}))
        print(title,row['options'][-1]['layers'])
    rows.append(row)
(folder/'rows.json').write_text(json.dumps(rows,indent=2))
