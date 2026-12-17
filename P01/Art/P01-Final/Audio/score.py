"""P01-E sound sources and audition. Offline synthesis with Blender's NumPy."""
from pathlib import Path
import wave
import numpy as np

folder = Path(__file__).resolve().parent
baseline = folder.parents[1] / 'Audio' / 'P01'
rate = 48000
rng = np.random.default_rng(5142)
tau = 2 * np.pi
stems = {}
stats = []

def timeline(length):
    return np.arange(round(rate*length))/rate

def env(t, *values):
    return np.interp(t, np.linspace(0,len(t)/rate,len(values)),values)

def rms(y):
    return np.sqrt(np.mean(y*y))

def band(t, center, width, floor=20):
    hz=np.fft.rfftfreq(len(t),1/rate)
    response=np.exp(-.5*((hz-center)/width)**2)*(1-np.exp(-(hz/floor)**4))
    y=np.fft.irfft(np.fft.rfft(rng.normal(size=len(t)))*response,n=len(t))
    return y/rms(y)

def read(path):
    with wave.open(str(path)) as f:
        assert f.getsampwidth()==3 and f.getframerate()==rate
        raw=np.frombuffer(f.readframes(f.getnframes()),np.uint8).reshape(-1,3)
        z=raw.astype(np.int32) @ np.array([1,256,65536],np.int32)
        return (((z+8388608)%16777216-8388608)/8388608).reshape(-1,f.getnchannels())

def deliver(name, y, level=None):
    if level is not None:
        if name!='Hull':
            n=round(.012*rate)
            for a in [y,y[::-1]]:
                a[:n]*=np.sin(np.linspace(0,np.pi/2,n))**2
        y=y*(10**(level/20)/rms(y))
        stems[name]=y
    assert np.max(abs(y))<.975
    path=folder/(name+'.wav')
    with wave.open(str(path),'wb') as f:
        f.setparams((1 if y.ndim==1 else 2,3,rate,0,'NONE',''))
        raw=np.rint(y*8388607).astype('<i4').view('u1').reshape(-1,4)
        f.writeframes(raw[:,:3].copy().tobytes())
    verify=read(path)
    assert verify.shape==(len(y),1 if y.ndim==1 else 2)
    assert np.max(abs(verify.ravel()-y.ravel()))<2e-7
    peak=np.max(abs(verify))
    stats.append(f'| {name} | {len(y)/rate:.2f} | {20*np.log10(rms(verify)):.1f} | {20*np.log10(peak):.1f} |')

# Subtle structural resonance. Integer cycles and circular noise keep phase at the wrap.
t=timeline(24)
p=t*tau/24
hull=.71*band(t,48,6)+.28*band(t,114,8)+.12*band(t,210,19)
hull+=np.sin(1037*p+.78*np.sin(3*p))*(.57+.27*np.cos(5*p))
hull+=.45*np.sin(2071*p+.84*np.cos(4*p))*(.65+.3*np.sin(7*p))
hull*=.81+.22*np.sin(2*p)+.15*np.sin(5*p-1)
deliver('Hull',hull,-34)
assert abs(hull[0]-hull[-1])<4*rms(np.diff(hull))

# Small resonators in two pieces of equipment. The second tank note falls in pitch.
def chime(t,start,hz,decay):
    d=np.maximum(t-start,0)
    phase=tau*hz*(d+.00038*(1-np.exp(-37*d)))
    body=np.sin(phase)+.12*np.sin(1.991*phase)+.08*np.sin(2.79*phase)
    return (body+.03*band(t,2170,800)*np.exp(-53*d))*(1-np.exp(-220*d))**2*np.exp(-d/decay)

t=timeline(.94)
deliver('Low-Air',chime(t,.016,1164,.093)+.91*chime(t,.24,886,.13),-32)
t=timeline(.53)
deliver('Wrist-Alert',chime(t,.013,1495,.076)+.17*chime(t,.016,1511,.069),-36)

# Human airflow. Shift resonant emphasis as the mouth opens. Leave the beacon clear.
for letter,inh,exh in [('A',.93,1.19),('B',1.04,1.12)]:
    for inward,length in [(True,inh),(False,exh)]:
        t=timeline(length)
        bands=[(1190,260,.49),(1920,410,1),(3330,890,.54),(5400,1050,.16)] if inward else [
            (820,210,.64),(1330,315,.92),(2220,590,.54),(3720,910,.26)]
        y=np.zeros_like(t)
        for hz,w,gain in bands:
            hz*=rng.uniform(.936,1.076)
            y+=gain*(band(t,hz-w*.28,w,570)*np.cos(t/length*1.57)+
                     band(t,hz+w*.35,w,570)*np.sin(t/length*1.57))
        y*=env(t,0,.24,.77,.9,1,.9,.74,.63,.42,.15,0) if inward else env(t,0,.57,1,.87,.75,.56,.52,.4,.24,.08,0)
        y*=env(t,*rng.uniform(.86,1.12,19))
        y+=.08*band(t,299,77,160)*env(t,0,.7,1,.38,.18,.06,0)
        deliver(('Effort-In-' if inward else 'Effort-Out-')+letter,y,-37.6 if inward else -39.2)

# Fin pressure, cloth flex and a short trailing wake. No splashes or bubbles.
for letter,length in zip('ABC',[1.17,1.36,1.09]):
    t=timeline(length)
    y=band(t,rng.uniform(79,112),29)*env(t,0,.16,.74,1,.42,.16,.12,.08,0)
    y+=.68*band(t,245,71,115)*env(t,0,.04,.25,.92,1,.49,.18,.13,.07,0)
    y+=.23*band(t,425,114,240)*env(t,0,.28,.7,.3,.5,.9,.39,.1,0)
    y+=.085*band(t,1120,365,890)*env(t,0,.6,1,.29,.1,.05,.22,.15,0)
    deliver('Stroke-'+letter,y,rng.uniform(-35,-33))

# A single long, distant vocalization with a second uneven overtone.
t=timeline(12)
hz=env(t,50,55,72,84,86,80,74,71,60,57,55,53,50)+1.3*np.sin(t*4.1)+.39*np.sin(t*18)
phase=tau*np.cumsum(hz)/rate
amp=env(t,0,.04,.27,.83,1,.76,.43,.36,.26,.15,.04,.025,0)
y=(np.sin(phase)*.56+np.sin(phase*2+.41*np.sin(t*6.7))*.84)*amp
y+=np.sin(phase*3.017+.53*np.cos(t*3.2))*env(t,0,0,.09,.48,.33,.17,.04,.12,.09,.04,0,0,0)
y+=.22*band(t,136,32)*amp+.07*band(t,306,54)*env(t,0,.12,.83,.74,.18,.05,0)
tail=np.zeros_like(t)
for lag in rng.uniform(.18,2.6,76):
    n=round(lag*rate)
    tail[n:]+=y[:-n]*rng.choice([-1,1])*np.exp(-lag*1.15)*.17
deliver('Distant-Call',(y+tail)*env(t,1,1,1,1,1,1,.91,0),-30)

# Stereo editorial reference. Reuse approved beds in phase. Leave all originals untouched.
out=np.zeros((44*rate,2))
def place(name,at,gain=1,span=None,fade=.0,offset=0):
    x=stems[name][:,None] if name in stems else read(baseline/(name+'.wav'))
    i=round(at*rate)
    x=x[round(offset*rate):][:round(span*rate) if span else None]*np.asarray(gain)
    if fade:
        n=round(rate*fade)
        for a in (x,x[::-1]):
            a[:n]*=np.sin(np.linspace(0,np.pi/2,n))[:,None]**2
    out[i:i+len(x)]+=x

for start in [0,37]:
    place('Cabin-Air-v01',start,1.6,7,.8)
    place('Hull',start,1,7,.8,start/3)
place('Wrist-Alert',3.1,.78)
place('Helmet-Seal-v01',5.4,.7)
place('Hatch-Waterline-v01',6,.83)
for name in ['Current','Depth','Drift']:
    place(name,5.7,1,32.6,1,10)
for i,at in enumerate([7.5,9.1,10.8,12.2,13.58,15,16.46,18.1,31,32.62,34.1,35.7]):
    place('Stroke-'+'ABCBAC'[i%6],at,(.9,.67) if i%2 else (.67,.9))
for i,at in enumerate([8.2,11.18,14.11,17.04,31.35,34.24]):
    letter='AB'[i%2]
    place('Effort-In-'+letter,at,.59)
    place('Effort-Out-'+letter,at+1.18,.59)
place('Distant-Call',18.2,(.59,.9))
place('Inhale-v02',21,.59)
place('Exhale-v02',22.9,.59)
place('Inhale-B-v02',26,.59)
place('Exhale-B-v02',28,.59)
place('Low-Air',30.27,.82)
for i in range(7):
    place('Pod-Beacon-v01',9.4+i*4.4,.28+.039*i)
place('Hatch-Waterline-v01',37,.67)
place('Helmet-Release-v01',37.5,.85)
place('Inhale-v02',38.8,.59)
deliver('Return-Study',out)
(folder/'Levels.md').write_text('# Source measurements\n\n48 kHz, 24-bit PCM. The study is stereo. All other WAV files are mono.\n\n| File | Seconds | RMS dBFS | Peak dBFS |\n| --- | ---: | ---: | ---: |\n'+'\n'.join(stats)+'\n',encoding='utf-8')
print('\n'.join(stats))
