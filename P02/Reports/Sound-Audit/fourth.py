"""Render review-only repair loops and filter inserts from verified local previews."""
from master import base, digest, master, measure, screen, sf, np, json

rate = 48000
rows = json.loads((base/'third.json').read_text())
library = {s['id']: s for r in rows for o in r['options'] for s in o['sources']}
paths = {p.stem:p for folder in ('Library','Clips') for p in (base/folder).rglob('*.mp3')}
folder = base/'Clips'/'Fourth'
folder.mkdir(exist_ok=True)

def cut(key, start, length, speed=1):
    path = paths[str(key)]
    assert digest(path)==library[key]['sha256']
    data, sr = sf.read(path, always_2d=True)
    pos = sr*(start+np.arange(round(length*rate))*speed/rate)
    assert pos[-1]<len(data)
    x = np.interp(pos, np.arange(len(data)), data.mean(axis=1))
    x -= x.mean()
    sources.append(dict(library[key], start=start, speed=speed, seconds=length))
    return x/np.max(abs(x))

def loop(key, start, duration, speed):
    n = round(duration*rate)
    x = cut(key,start,duration+.16,speed)
    a = np.linspace(0,np.pi/2,len(x)-n)
    x[:len(a)] = x[:len(a)]*np.sin(a)+x[n:]*np.cos(a)
    return x[:n]

def render(row, name, x, click=None, trim=0):
    repeat = click is None
    y = master(np.tile(x,3))[len(x):2*len(x)] if repeat else master(x)
    y *= 10**(trim/20)
    label = row['cue']+('-' if row['round']==4 else '-R5-')+'ABC'[len(row['options'])]
    path = folder/(label+'.wav')
    if path.exists():
        old,sr = sf.read(path)
        assert sr==rate and np.max(abs(old-y))<2**-22
    else:
        sf.write(path,y,rate,subtype='PCM_24')
    out,sr = sf.read(path)
    level = round(float(measure(out)),2)
    assert sr==rate and out.ndim==1 and abs(level+25-trim)<1 and abs(out).max()<.795
    if repeat:
        assert abs(out[-1]-out[0])<np.percentile(abs(np.diff(out)),99)
        assert min(np.mean(out.reshape(-1,2400)**2,axis=1))>1e-7
    else:
        assert len(out)<2*rate and max(abs(out[[0,-1]]))<1e-6
        assert abs(np.argmax(abs(out))/rate-click)<.03
    row['options'].append(dict(id=label,name=name,loop=repeat,click=click,
        username=' + '.join(s['username'] for s in sources),license='Freesound',
        sources=sources,audio='/'+path.relative_to(base).as_posix(),sha256=digest(path),
        seconds=len(out)/rate,level=level,peak=round(float(20*np.log10(abs(out).max())),2),
        flags=screen(out)))
    print(label,len(out)/rate,level,click,screen(out))

def current(cue, intent):
    row = next(r for r in rows if r['cue']==cue)
    old = next(o for o in row['options'] if o['sha256']==digest(base.parents[1]/'Art/Audit'/(cue+'.wav')))
    return dict(cue=cue,round=4,current=row['current'],intent=intent,options=[],
                source='Reports/Sound-Audit'+old['audio'],sha256=old['sha256'])

if __name__=='__main__':
    repair = current('Fab_Engage','Continuous servo movement during the three-second repair')
    seat = current('Filter_Seat','Metal rails slide home, then an electrical contact closes')
    for title,key,start,duration,speed,bed in [
        ('Close servo',165861,.08,1.5,.91,.14),
        ('Lower geared drive',520514,18.1,2,.82,.32),
        ('Fast dual servo',520514,43.87,1.8,1.06,.23)]:
        sources = []
        x = loop(key,start,duration,speed)
        x += bed*loop(418013,2.1,duration,.8*speed)
        render(repair,title,x)

    for title,start,at,key,hit,hz,metal in [
        ('Steel guide',3.59,1.18,789922,.194,2300,.35),
        ('Heavy carriage',6.66,1.51,698129,.101,1480,.13),
        ('Brushed rail',.48,1.33,457454,.202,2850,.65)]:
        sources = []
        n = round(rate*at)
        x = np.zeros(n+12000)
        rail = cut(94174,start,at,.99/at)
        scrape = cut(585240,.088,at,.45/at)
        t = np.arange(n)/rate
        x[:n] = (.47*rail+metal*scrape)*np.minimum(1,t/.09)*np.minimum(1,(at-t)/.044)
        snap = cut(key,hit-.009,.10)
        snap[:96] *= np.linspace(0,1,96)
        snap[-960:] *= np.linspace(1,0,960)
        x[n-432:n-432+len(snap)] += snap
        t = np.arange(12000)/rate
        x[n:] += .23*np.sin(2*np.pi*hz*t)*np.exp(-105*t)+.31*np.sin(2*np.pi*186*t)*np.exp(-32*t)
        x[-960:] *= np.linspace(1,0,960)
        render(seat,title,x,at)

    target = base/'fourth.json'
    data = json.dumps([repair,seat],indent=2)
    assert not target.exists() or target.read_text()==data
    target.write_text(data)
    print(digest(target))
