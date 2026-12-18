"""Original offline sound studies for P02. Python 3 with NumPy. Paths relative to this file."""
from pathlib import Path
import csv, hashlib, wave
import numpy as np

root = Path(__file__).resolve().parent
carry = root.parents[1] / 'Carryover'
rate = 48000
rng = np.random.default_rng(19850614)
tau = np.pi*2

def frames(s):
    return int(round(s*rate))

def time(s):
    return np.arange(frames(s))/rate

def unit(x):
    return x / np.sqrt(np.mean(x*x))

def band(t, lo, hi):
    f = np.fft.rfftfreq(len(t),1/rate)
    z = np.fft.rfft(rng.normal(size=len(t)))
    return unit(np.fft.irfft(z*(1-np.exp(-(f/lo)**4))*np.exp(-(f/hi)**4),len(t)))

def add(track,when,x,gain=1):
    i = frames(when)
    n = min(len(track)-i,len(x))
    track[i:i+n] += gain*x[:n]

def hit(size=1, brightness=1):
    """Spring finger, laminated plate, rubber stop and loose enclosure."""
    t = time(.36)
    y = np.zeros_like(t)
    for freq,ms,g in [(91,34,1.2),(163,29,.7),(347,20,.42),(476,22,.23),(915,9,.16),(1663,6,.14),(2936,4,.08)]:
        f = freq*rng.uniform(.97,1.03)/size
        y += g*np.exp(-1000*t/(ms*size))*np.sin(tau*f*(t+.0013*(1-np.exp(-90*t))))
    y += .42*band(t,95,590)*np.exp(-t/.018)
    y += brightness*(.76*band(t,1410,5680)*np.exp(-t/.0035)+.28*band(t,1370,2930)*np.exp(-t/.013))
    return y*(1-np.exp(-t/.00025))

def shell(x):
    out=x.copy()
    for sec,level in [(.0041,.21),(.0078,-.12),(.0133,.105),(.019,.078),(.032,.065),(.048,-.05)]:
        add(out,sec,x,level)
    tail=time(.32)
    impulse=band(tail,85,3400)*np.exp(-tail/.045)*(1-np.exp(-tail/.013))
    impulse *= .21 / np.linalg.norm(impulse)
    n=len(tail)+len(x)
    return out+np.fft.irfft(np.fft.rfft(impulse,n)*np.fft.rfft(x,n),n)[:len(x)]

def relay(fast):
    # One loaded stroke at 15, a second striker joins at five.
    x=time(1.17 if fast else 1.05)*0
    for a in ([.009,.357] if fast else [.009]):
        gap = .095 if fast else .18
        t=time(gap+.083)
        load=(1-np.exp(-t/.018))*np.exp(-np.maximum(0,t-gap)/.009)
        pull=.14*band(t,155,825)+.31*np.sin(tau*115*t)**3+.09*np.sin(tau*352*t)
        add(x,a,load*pull)
        add(x,a,hit(.54,1.4),.49)
        add(x,a+gap,hit(.94,1.22),1)
        add(x,a+gap+.013,hit(.71,.86),.42)
        add(x,a+gap+.077,hit(.46,1),.18)
        add(x,a+gap+.105,hit(.4,.85),.10)
    return shell(x)

def filter_fault():
    # A recirculation valve tries to seat against a dry blocked filter.
    t=time(1.65)
    w=1-np.exp(-t/.073)
    e=w*np.exp(-np.maximum(t-.54,0)/.22)
    air=band(t,350,1440)*.112+band(t,1220,3700)*.046
    y=e*(air+.073*band(t,88,265))*(1+.18*np.sin(tau*(13*t-2*t*t)))
    add(y,.008,hit(1.25,.34),.52)
    add(y,.57,hit(1.1,.61),.83)
    add(y,.61,hit(.92,.48),.29)
    add(y,.8,hit(.7,.38),.08)
    return shell(y)

def fab_fault():
    # Rotor stalls, then disengages against the reduction gear.
    t=time(1.3)
    p=tau*(72*t+12/6*(1-np.exp(-6*t)))
    e=(1-np.exp(-t/.04))*np.exp(-np.maximum(t-.31,0)/.056)
    y=e*(.18*np.sin(p)+.14*np.sin(3*p)+.1*np.sin(7*p)+.105*band(t,145,1200)+.058*band(t,1460,2290))
    for dt,sz,level in [(.005,.8,.5),(.228,.5,.23),(.267,.49,.26),(.32,1.15,1),(.351,.79,.37),(.505,.64,.31),(.547,.62,.17)]:
        add(y,dt,hit(sz),level)
    return shell(y)

def key(down):
    t=time(.26)
    x=band(t,560,3050)*.16*np.sin(np.pi*t/.26)**2*np.exp(-t/.057)
    add(x,.004,hit(.48 if down else .36,1.4),.8)
    add(x,.037 if down else .021,hit(.31 if down else .59,.96),.49)
    return x

def write(name,x,peak=None):
    x=x.copy()
    if peak is not None:
        x-=x.mean()
        x *= np.clip(time(len(x)/rate)[::-1]/.027,0,1)
        x *= np.clip(time(len(x)/rate)/.002,0,1)
        x *= (10**(peak/20))/abs(x).max()
    assert abs(x).max()<.99
    n=np.rint(x*8388608).astype('<i4')
    with wave.open(str(name),'wb') as w:
        w.setparams((1,3,rate,0,'NONE','not compressed'))
        w.writeframes(n.view('u1').reshape(-1,4)[:,:3].tobytes())
    return x

def read(name):
    with wave.open(str(name),'rb') as w:
        assert w.getparams()[:3]==(1,3,rate)
        b=np.frombuffer(w.readframes(w.getnframes()),'u1').reshape(-1,3).astype(np.int32)
    return ((b[:,0]+b[:,1]*256+b[:,2]*65536+8388608)%16777216-8388608)/8388608

source=[
    ('Filter-Seat',filter_fault(),-18,.55),
    ('Fabricator-Stall',fab_fault(),-16,3.1),
    ('Log-Open',key(True),-19,5.3),
    ('Log-Close',key(False),-20,6.2),
    ('Relay-15',relay(False),-14,7.7),
    ('Relay-05',relay(True),-12,10.4),
]

if __name__=='__main__':
    dry=np.zeros(frames(13))
    path=root/'Cues'
    path.mkdir(exist_ok=True)
    with (root/'Cues.csv').open('w',newline='') as f:
        table=csv.writer(f)
        table.writerow(['Asset','Seconds','Peak_dBFS','RMS_dBFS','Audition_start_s','Bytes','SHA256'])
        for name,x,target,at in source:
            p=path/(name+'.wav')
            out=write(p,x,target)
            check=read(p)
            assert abs(check-out).max()<1/8388608
            add(dry,at,check)
            table.writerow(['Cues/'+p.name,len(x)/rate,round(20*np.log10(abs(check).max()),2),round(10*np.log10(np.mean(check**2)),2),at,p.stat().st_size,hashlib.sha256(p.read_bytes()).hexdigest()])
    cabin=read(carry/'Audio/P01/Cabin-Air-v01.wav')[:len(dry)]*1.6
    cabin+=read(carry/'P01-Final/Audio/Hull.wav')[:len(dry)]
    cabin*=np.clip(time(13)/.17,0,1)*np.clip(time(13)[::-1]/.6,0,1)
    write(root/'Cabin-preview.wav',cabin+dry)
    write(root/'Dry-preview.wav',dry)
