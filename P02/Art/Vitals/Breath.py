"""Two filtered breaths and a priority check. Mono signed PCM."""
import random,wave,array
from math import sin,cos,pi,exp,log10
from pathlib import Path
d=Path(__file__).resolve().parent
rate=48000
rng=random.Random(741)
def breath(length,freq):
    # Moving resonances for the throat and helmet cavity
    a=b=c=e=h=0
    samples=[]
    for n in range(round(length*rate)):
        t=n/rate
        x=t/length
        f=freq*(1-.34*x+.026*sin(17*t))
        noise=rng.uniform(-1,1)
        a,b=1.956*cos(2*pi*f/rate)*a-.978**2*b+noise,a
        c,e=1.93*cos(2*pi*2.72*f/rate)*c-.965**2*e+noise,c
        h+=.023*(a-h)
        samples.append((a-h+1.36*c)*sin(pi*x)**1.3*exp(-1.6*x)*(1+.09*sin(24*t)))
    return [s/maxval for maxval in [max(map(abs,samples))] for s in samples]
def write(path,s):
    peak=max(map(abs,s))
    assert peak<.95
    print(path.name,len(s)/rate,round(20*log10(peak),2),'dBFS')
    with wave.open(str(path),'wb') as w:
        w.setparams((1,2,rate,0,'NONE','NONE'))
        w.writeframes(array.array('h',[round(v*32767) for v in s]).tobytes())
ex=[.098*v for v in breath(.38,980)]+[0]*3840+[.143*v for v in breath(.72,535)]
rec=[.102*v for v in breath(1.23,445)]
write(d/'Exert.wav',ex)
write(d/'Recover.wav',rec)
with wave.open(str(next((d.parent/'Carryover').rglob('Helmet-Critical.wav')))) as w:
    assert w.getframerate()==rate and w.getnchannels()==1
    k=w.getsampwidth()
    data=w.readframes(w.getnframes())
    voice=[int.from_bytes(data[i:i+k],'little',signed=True)/2**(8*k-1) for i in range(0,len(data),k)]
mix=ex+[0]*12000+[v*max(0,min(1,(.65-i/rate)*18)) for i,v in enumerate(ex)]+[0]*len(voice)
peak=max(map(abs,voice))
for i,v in enumerate(voice):mix[i+len(ex)+43200]+=.42*v/peak
write(d.parents[1]/'Reports/Step-07/Priority.wav',mix)
