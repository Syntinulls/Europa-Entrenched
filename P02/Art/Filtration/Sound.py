"""Filtration 01. Mono PCM, deterministic cyclic textures and matched listening tests."""
import array, math, random, wave
from pathlib import Path
from math import sin,exp,tau
here=Path(__file__).resolve().parent
report=here.parents[1]/'Reports/Step-06'
rate=48000
def write(folder,name,x):
    assert max(map(abs,x))<1
    with wave.open(str(folder/(name+'.wav')),'wb') as w:
        w.setparams((1,2,rate,0,'NONE','NONE'))
        w.writeframes(array.array('h',(round(v*32767) for v in x)).tobytes())
def read(path):
    with wave.open(str(path)) as w:
        assert w.getnchannels()==1 and w.getframerate()==rate
        a=w.getsampwidth()
        raw=w.readframes(w.getnframes())
        return [int.from_bytes(raw[i:i+a],'little',signed=True)/2**(8*a-1) for i in range(0,len(raw),a)]
rng=random.Random(620)
air=[]
fast=slow=0
for i in range(4*rate):
    t=i/rate
    fast+=.21*(rng.uniform(-1,1)-fast)
    slow+=.055*(fast-slow)
    air.append(.16*(fast-slow)*(1+.09*sin(tau*.75*t)))
# Wrap one second of overlap back over the head.
for i in range(rate):
    air[i]+=(air[3*rate+i]-air[i])*(1-i/rate)
flow=air[:3*rate]
deck=[]
for i in range(3*rate):
    t=i/rate
    p=tau*63*t+.11*sin(tau*t)
    deck.append(.045*(sin(p)+.45*sin(2*p)+.24*sin(3*p+.4))*(1+.07*sin(tau*t/3)))
def transient(start):
    out=[]
    for i in range(38400):
        t=i/rate
        p=tau*((36*t+19*t*t) if start else (65*t-25*t*t))
        motor=.08*(sin(p)+.48*sin(2*p)+.17*sin(5*p))*sin(math.pi*t/.8)
        x=t-(.026 if start else .29)
        latch=0 if x<0 else exp(-37*x)*(.19*sin(tau*292*x)+.12*sin(tau*731*x)+air[i]*4)
        out.append(motor+latch+air[i]*sin(math.pi*t/.8)*(1 if start else 2))
    return out
start,stop=transient(True),transient(False)
for key,data in zip(['Start','Deck','Flow','Stop'],[start,deck,flow,stop]):
    write(here,key,data)
bed=read(report.parent/'Step-05/PodOcean.wav')
before=[bed[i%len(bed)]*.52 for i in range(8*rate)]
def layer(dst,clip,at,peak):
    gain=peak/max(map(abs,clip))
    for i,v in enumerate(clip,round(at*rate)):
        if i<len(dst):dst[i]+=gain*v
for name,t,peak in [('Wrist-Raise-v01',.12,.14),('Pod-Beacon-v01',1.45,.21),('Helmet-Critical',3.45,.39)]:
    layer(before,read(next((here.parent/'Carryover').rglob(name+'.wav'))),t,peak)
extra=[0.]*len(before)
layer(extra,start,.6,.105)
layer(extra,stop,6.6,.09)
for i in range(6*rate):
    t=i/rate
    extra[i+rate]+=min(1,t*4,(6-t)*3)*(.61*deck[i%len(deck)]+.44*flow[i%len(flow)])
for i in range(len(before)):
    t=i/rate
    before[i]*=min(1,t*25,(8-t)*25)
    extra[i]*=1-.8*max(0,min(1,(t-1.29)*10,(5.43-t)*5))
for a,b in [(1.45,3),(3.45,5.14)]:
    def power(x):return sum(v*v for v in x[int(a*rate):int(b*rate)])
    print('Bed plus cue over machinery dB',round(10*math.log10(power(before)/power(extra)),1))
write(report,'Before',before)
write(report,'After',[a+b for a,b in zip(before,extra)])
