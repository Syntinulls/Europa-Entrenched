"""Render review-only 08. Python standard library, 48 kHz."""
from math import exp, sin, tau, tanh, log10
from pathlib import Path
import array, random, wave, csv

root=Path(__file__).resolve().parent
art=root.parents[1]/'Art'
R=48000
def read(path):
    with wave.open(str(path)) as w:
        assert w.getframerate()==R
        b=w.getsampwidth()
        raw=w.readframes(6*R)
        return [int.from_bytes(raw[i:i+b],'little',signed=True)/2**(8*b-1) for i in range(0,len(raw),b*w.getnchannels())]

def rms(x):
    return (sum(a*a for a in x)/len(x))**.5
def db(a):
    return round(20*log10(a),2)

# Analytic damped modes for casing, hardened teeth, resilient stops.
case=[(174,.52),(357,.83),(545,1),(892,.68),(1350,.35),(1980,.24)]
steel=[(630,.46),(1082,.7),(1640,1),(2300,.57),(3110,.4),(4120,.18)]
pad=[(128,.75),(262,1),(483,.71),(738,.33)]
def render(name,n,k):
    x=[0.]*n
    rng=random.Random(name+str(k))
    pitch=[1.14,.84,1.01][k]
    speed=[.76,1.17,.95][k]
    def hit(at,modes,g,d,p=1):
        g*=([.78,1.38,1] if modes is pad else [1.14,.66,.9] if modes is steel else [1,1,1.18])[k]
        for f,w in modes:
            for _ in range(4):
                a=round((at+rng.uniform(0,.001))*R)
                h=f*p*pitch*rng.uniform(.953,1.047)
                decay=d*speed*rng.uniform(.69,1.28)/(1+h/5200)
                phase=rng.uniform(-2,2)
                for i in range(min(n-a,int(R*decay*6))):
                    t=i/R
                    x[a+i]+=g*w*.5*exp(-t/decay)*(1-exp(-t/.00065))*sin(phase+tau*h*(t+.00012*(1-exp(-t/.002))))
    def seat(t,g=1):
        hit(t,pad,g,.021)
        hit(t+.002,case,g*.67,.016)
        hit(t+.006,steel,g*.38,.008)
        hit(t+.024*speed,case,g*.27,.009,1.24)
    def motor(at,d,f,g,buzz=False):
        if not buzz:
            g*=[1.15,.62,.89][k]
        ph=0
        for i in range(min(int(R*d),n-round(at*R))):
            t=i/R
            u=t/d
            rpm=f*pitch*(1+.012*sin(39*t)+.003*sin(144*t))
            ph+=tau/R*rpm*(1+.06*exp(-u*14) if buzz else .71+.48*sin(3.14*u)+.026*sin(9*u))
            env=min(1,u*13,(1-u)*8)**2
            x[round(at*R)+i]+=g*env*(.84+.16*sin(ph/8))*(sin(ph)+.57*sin(2*ph+.3)+.34*sin(3*ph)+.21*sin(5*ph)+.12*sin(7*ph+.23*sin(ph/5)))
    def pull(t,d,count,g):
        hit(t,case,.62*g,.022)
        for i in range(count):
            u=i/count
            at=t+d*(u*.46+.54*u**2.6)+rng.uniform(0,.002)
            hit(at,steel,g*(.7+.28*sin(3*u)),.005,.93+.08*u)
            hit(at+.002,case,g*.64,.009)
        seat(t+d,g*1.22)
    if name=='Select':
        hit(0,case,.75,.008,1.49)
        hit(.003,steel,.45,.004)
        hit([.011,.024,.017][k],pad,.53,.007,1.6)
    elif name=='Press':
        seat(0)
        hit([.033,.069,.047][k],steel,.41,.009,.84)
        hit(.059,case,.24,.011)
    elif name=='Engage':
        seat(0,.72)
        motor(.03,.26*speed,285,.37)
        pull(.072,.16*speed,4+k,.27)
        seat(.292*speed,1)
    elif name=='Lock':
        for t,d,m in [(.013,.27*speed,8+k),(.54,.206*speed,7-k)]:
            motor(t,d,225,.32)
            pull(t,d,m,.86)
        seat(.94,1.43)
        hit(.948,steel,.71,.044)
        hit(1.037,case,.33,.029)
    elif name=='Cycle':
        # Stagger clamp, indexed feed, forming and ejection.
        motor(.027,5.74,142,.23)
        for j,(a,d) in enumerate([(.08,1.16),(1.32,1.73),(3.19,1.34),(4.61,.97)]):
            motor(a,d,[324,218,268,188][j],.29)
            seat(a,.39)
            if k==1:
                pull(a+.17,.31,7,.23)
            if k==2:
                motor(a+.23,d*.47,401,.19)
                seat(a+.29,.22)
            for i in range(5+k+j):
                u=i/(5+k+j)
                t=a+.09+d*.79*(u+.018*sin(tau*u))
                hit(t,steel,.108,.007)
                hit(t+.004,case,.146,.014)
            pull(a+d-.235,.175,4+k,.21)
        seat(5.69,.56)
    elif name=='Ready':
        seat(.002,.63)
        hit(.067,steel,.24,.025)
        for j,f in enumerate([(740,1110),(587,880),(659,988)][k]):
            for i in range(round(.57*R)):
                t=i/R
                x[i+round((.086+j*.153)*R)]+=.48*(1-exp(-t/.008))*exp(-t/.124)*(sin(tau*f*t)+.18*sin(tau*f*2.006*t)+.105*sin(tau*f*3.08*t)*exp(-28*t))
    elif name=='Denied':
        for t in (0,[.235,.284,.255][k]):
            seat(t,.48)
            motor(t+.004,.186,[181,166,153][k],1,True)
    else:
        seat(0)
        motor(.012,.11,123,.58,True)
        hit(.074,pad,.7,.017)
    return x

def master(x,level):
    # Damp very fast edges, taper both ends and match mean power after soft limiting.
    z=0
    for i,v in enumerate(x):
        z+=.45*(v-z)
        x[i]=z*min(1,i/60,(len(x)-1-i)/450)
    gain=level/rms(x)
    for _ in range(4):
        y=[.65*tanh(v*gain/.65) for v in x]
        gain*=level/rms(y)
    return y

def ambient(s):
    a=read(art/'Carryover/Audio/P01'/f'{s}.wav')
    return [v/r for r in [rms(a)] for v in a]
bed=master([a+b for a,b in zip(ambient('Cabin-Air-v01'),ambient('Current'))],.04)
with wave.open(str(root/'PodOcean.wav'),'wb') as w:
    w.setparams((1,2,R,0,'NONE','NONE'))
    w.writeframes(array.array('h',(round(v*32767) for v in bed)).tobytes())
rows=[]
for name in 'Select Press Engage Lock Cycle Ready Denied Blocked'.split():
    ref=read(art/('Interaction' if name in ['Denied','Blocked'] else 'Fabrication')/(name+'.wav'))
    for k,key in enumerate('ABC'):
        lift=dict(Select=1.8,Press=1.42,Blocked=2,Engage=1.42,Cycle=1.58)
        y=master(render(name,len(ref),k),rms(ref)*lift.get(name,1))
        p=root/f'{key}-{name}.wav'
        with wave.open(str(p),'wb') as w:
            w.setparams((1,2,R,0,'NONE','NONE'))
            w.writeframes(array.array('h',(round(v*32767) for v in y)).tobytes())
        z=read(p)
        assert len(z)==len(ref) and z[0]==z[-1]==0 and max(map(abs,z))<.66
        # Strongest 50 ms against loudest 50 ms bed window with 25 ms hops.
        def loud(a):
            return max(rms(a[i:i+2400]) for i in range(0,len(a)-2399,1200))
        rows.append([p.name,len(z)/R,db(rms(ref)),db(rms(z)),db(max(map(abs,z))),db(loud(z)/loud(bed))])
        print(*rows[-1])
with (root/'Levels.csv').open('w',newline='') as f:
    csv.writer(f).writerows([['File','Seconds','Reference RMS','Draft RMS','Peak dBFS','50 ms margin dB'],*rows])
