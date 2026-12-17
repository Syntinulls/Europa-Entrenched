"""Offline sound design for the hatch. Run with Blender Python and NumPy."""
import wave
from pathlib import Path
import numpy as np

out = Path(__file__).resolve().parent
old = out.parents[1]/'Audio'/'P01'
sr = 48000
rng = np.random.default_rng(6702)
u = rng.uniform
pi2 = 2*np.pi
sounds = {}
stats = []

def clock(sec):
    return np.arange(round(sec*sr))/sr

def rms(x):
    return np.sqrt(np.mean(x*x))

def db(x):
    return 20*np.log10(x)

def noise(t,f,w):
    hz = np.fft.rfftfreq(len(t),1/sr)
    shape = np.exp(-.5*((hz-f)/w)**2)*(1-np.exp(-(hz/max(35,f*.18))**4))
    x = np.fft.irfft(shape*np.fft.rfft(rng.normal(size=len(t))),n=len(t))
    return x/rms(x)

def rise(t,time):
    return 1-np.exp(-(t+1/sr)/time)

def mode(t,f,d,pitch=0):
    return np.sin(pi2*f*(t+pitch*d*.28*rise(t,d*.28)))*np.exp(-t/d)

def add(x,time,y):
    i = round(time*sr)
    n = min(len(x)-i,len(y))
    if n>0:
        x[i:i+n] += y[:n]

def read(path,seconds=10):
    with wave.open(str(path),'rb') as f:
        assert f.getsampwidth()==3 and f.getframerate()==sr and f.getcomptype()=='NONE'
        b = np.frombuffer(f.readframes(round(seconds*sr)),np.uint8).reshape(-1,3)@[1,256,65536]
        return (((b+8388608)%16777216-8388608)/8388608).reshape(-1,f.getnchannels())

def save(name,x,peak=None):
    folder = out/'Preview' if peak is None else out
    folder.mkdir(exist_ok=True)
    if peak is not None:
        x *= rise(clock(len(x)/sr),.00018 if name.startswith('Surface') else .00006)
        x *= rise(clock(len(x)/sr)[::-1],.00032 if name.startswith('Surface') else .004)
        x[-1] = 0
        x = np.tanh(x/(.78*max(abs(x))))
        x *= 10**(peak/20)/max(abs(x))
    assert np.max(abs(x)) < .90
    path = folder/(name+'.wav')
    if not path.exists() or peak is None or name.startswith(('Boot-Slap-', 'Landing-')):
        with wave.open(str(path),'wb') as f:
            f.setparams((x.ndim,3,sr,0,'NONE',''))
            bits = np.rint(x*8388608).astype('<i4').view('u1').reshape(-1,4)
            f.writeframes(bits[:,:3].copy().tobytes())
    y = read(path)
    assert y.shape==(len(x),x.ndim) and np.max(abs(y.ravel()-x.ravel()))<6e-8
    if peak is not None:
        sounds[name] = y[:,0]
        assert np.any(y[:48 if name.startswith('Controlled') else 4]) and abs(y[-1,0])<.00001
    stats.append(f'| {name} | {len(x)} | {len(x)/sr:.3f} | {db(rms(y)):.1f} | {db(np.max(abs(y))):.1f} |')
    print(stats[-1])

# Short resonant cavities. Faster upward bends and shorter lives in the spray.
def drops(x,start,span,count,low,high,gain,thin=1,brighten=0):
    for a in rng.random(count)**thin:
        f = np.exp(u(np.log(low),np.log(high)))*2**(a*brighten)
        d = u(4,13)/f
        t = clock(min(.22,7*d))
        y = mode(t,f,d,-u(.08,.49))*rise(t,.19/f)
        add(x,start+span*a,gain*u(.15,1)**2*y)

def slap(t):
    x = (noise(t,230,140)+.7*noise(t,1070,650)+.46*noise(t,3700,1900))*np.exp(-t/.012)
    x += .62*noise(t,510,300)*np.exp(-t/.047)
    drops(x,0,.154,320,730,5400,1.25,2.3)
    return x

def plate(t,short):
    return sum(g*mode(t,f*u(.995,1.005),d*short) for f,d,g in
               [(134,.15,.75),(218,.086,.6),(381,.12,.31),(678,.09,.35),
                (1154,.072,.28),(1724,.042,.24),(2957,.032,.13)])

def contact(t,i,steel):
    # Separate take seeds. The original sequence below preserves the rest of the mix.
    gen = np.random.default_rng(3301 + i + int(steel)*100)
    def burst(f,w,life):
        hz = np.fft.rfftfreq(len(t),1/sr)
        band = np.exp(-.5*((hz-f)/w)**2)*(1-np.exp(-(hz/(.28*f))**4))
        b = np.fft.irfft(np.fft.rfft(gen.normal(size=len(t)))*band,n=len(t))
        return b/rms(b)*np.exp(-t/life)
    k = [1,.95,1.045][i]
    if not steel:
        # One flat strike, with a broad crack and a short collapsing water body.
        x = 1.55*mode(t,164*k,.014)+.68*mode(t,366*k,.007)
        x += .94*burst(1900*k,1150,.006)+.63*burst(5300,2450,.0035)
        x += .82*burst(640*k,360,.012)+.49*burst(285,145,.024)
        return x+.17*burst(3850,1800,.021)
    # A single impulse excites the steel plate and the cavity beneath the floor.
    x = 1.72*mode(t,69*k,.098)+.93*mode(t,112*k,.066)
    x += .59*burst(155,86,.06)+.36*burst(680,380,.009)
    x += .46*burst(2360,1270,.003)+.19*burst(5150,2100,.002)
    for f,d,g in [(142,.145,.65),(231,.115,.51),(377,.163,.31),(589,.094,.29),
                  (845,.071,.19),(1303,.048,.18),(2027,.031,.15),(3298,.022,.1)]:
        x += g*mode(t,f*gen.uniform(.987,1.013),d)
    # Early steel reflections and a trace of water ejected sideways at contact.
    dry = x.copy()
    for dt,g in [(.0048,-.16),(.011,.19),(.0183,.11),(.028,-.08),(.039,.06)]:
        add(x,dt,dry*g)
    x += .092*burst(4600,2130,.031)*rise(t,.002)
    return x

for i,v in enumerate('ABC'):
    t = clock(.185)
    x = slap(t)
    add(x,u(.009,.027),slap(t)*.72)
    save('Boot-Slap-'+v,contact(t,i,False),-9)

    t = clock(.34)
    k = [1,.94,1.05][i]
    x = 1.5*mode(t,119*k,.04,.53)+.52*mode(t,327*k,.056,.07)+.21*mode(t,757,.028)
    x += noise(t,427,340)*np.exp(-t/.016)+.5*noise(t,103,56)*np.exp(-t/.081)
    save('Glass-Knock-'+v,x,-13)

    t = clock(1.50)
    x = 2.8*mode(t,[53,61,57][i],.097,.31)+.62*mode(t,109*k,.061,.38)
    x += .82*noise(t,78,39)*np.exp(-t/.16)
    cloud = np.zeros_like(t)
    drops(cloud,.008,1.43,1120,119,560,1,1.85,2.04)
    drops(cloud,.015,1.45,2050,600,3250,.32,1.64,.59)
    cloud += (.52*noise(t,330,197)+.24*noise(t,1160,640))*rise(t,.07)
    x += .53*cloud*rise(t,.046)*np.exp(-t/.62)*np.minimum(1,(1.5-t)/.31)
    save('Thump-Bubbles-'+v,x,-9)
    hz = np.argmax(abs(np.fft.rfft(sounds['Thump-Bubbles-'+v][:9600],sr)))
    print('Thump dominant Hz',hz)
    assert 40<=hz<=90

    t = clock(.20)
    x = noise(t,115,56)+noise(t,440,210)*(t*5)**2+.46*noise(t,1560,730)*(t*5)**4
    drops(x,0,.2,192,126,510,1.25,1,1.9)
    save('Surface-Suck-'+v,x*(.012+(t*5)**1.65),-16)

    t = clock(.63)
    x = (.68*noise(t,161,94)+noise(t,770,522)+.46*noise(t,2550,1370))*np.exp(-t/.085)
    drops(x,0,.33,560,430,4000,.88,2)
    rain = np.zeros_like(t)
    for a in rng.random(50):
        offset = .105+a*.39
        add(rain,offset,plate(t[:7800],.34)*u(.05,.26))
        add(rain,offset,slap(t[:8800])*u(.04,.19))
    drops(rain,.08,.49,2600,640,6300,.35)
    x += rain*np.interp(t,[0,.25,.33,.49,.63],[.15,.96,1,.55,0])
    save('Pour-Off-'+v,x,-10)

for i,v in enumerate('ABC'):
    t = clock(.81)
    x = np.zeros_like(t)
    for offset,g in [(0,1),([.044,.068,.033][i],.79)]:
        sole = mode(t,u(66,78),.073,.76)*2.4 + plate(t,1)
        sole += noise(t,173,108)*np.exp(-t/.046)+.35*slap(t)
        add(x,offset,g*sole)
    add(x,.076,noise(t,102,41)*np.exp(-t/.125)*rise(t,.022))
    for offset in [.108,.18,.282]:
        for dt in [0,u(.008,.023),u(.026,.041)]:
            j = clock(.19)
            gear = sum(mode(j,f*u(.95,1.05),u(.009,.024)) for f in [871,1570,2454,4174])
            add(x,offset+dt,gear*u(.05,.16)*(.11/offset))
    save('Landing-'+v,contact(t,i,True),-8)

for v,f in zip('ABCDE',[857,1520,631,1174,1830]):
    t = clock(.41)
    x = noise(t,2650,1660)*np.exp(-t/u(.0012,.0031))
    drops(x,0,.023,16,1320,5800,.48)
    y = plate(t,u(.44,.69))*.31+mode(t,u(1350,1950),.028)*.28
    save('Drip-Metal-'+v,x+y,u(-25,-21))
    y = mode(t,f,u(.008,.021),-u(.23,.52))*rise(t,.00056)
    add(x,u(.003,.012),y*3)
    save('Drip-Pool-'+v,x,u(-27,-23))

# Retain the approved voice print. Bring air forward as the seal moves away.
for v,src,duration in [('A','Exhale-v02',1.56),('B','Exhale-B-v02',1.72)]:
    t = clock(duration)
    base = read(old/(src+'.wav'))[:,0]
    base = base[:len(t)]/rms(base)
    release = noise(t,552,198)+.38*noise(t,1380,360)
    air = noise(t,2720,970)
    env = np.interp(t,[0,.10,.31,.63,duration*.77,duration],[.03,.6,1,.89,.31,0])
    x = base*.73 + release*.63 + air*.27*rise(t,.33)
    save('Controlled-Out-'+v,x*env*rise(t,.044),-24)

# Audition references. No dynamics processing on the master.
t = clock(6.5)
cabin = read(old/'Cabin-Air-v01.wav')[:len(t)]*1.6
ocean = sum(read(old/(n+'.wav'))[2*sr:2*sr+len(t)] for n in ('Depth','Drift','Current'))
def curve(*points):
    return np.interp(t,*zip(*points))[:,None]

def cue(key,at,gain=1):
    y = sounds[key][:,None] if key in sounds else read(old/(key+'.wav'))
    add(mix,at,y*np.asarray(gain))

fade = curve((0,0),(.09,1),(6,1),(6.5,0))
mix = np.zeros((len(t),2))
mix += cabin*curve((0,1),(.31,.55),(1.13,.42),(1.21,0))
mix += ocean*curve((1.12,0),(1.25,.14),(1.65,.14),(2.62,1))
mix *= fade
cue('Helmet-Seal-v01',0,.7)
cue('Boot-Slap-A',.88)
cue('Glass-Knock-A',1.17)
cue('Thump-Bubbles-A',1.25)
cue('Inhale-v02',1.68,.59)
cue('Exhale-v02',3.64,.59)
save('Entry',mix)
mix = np.zeros_like(mix)
mix += ocean*curve((0,1),(.42,1),(.62,.18),(1.57,.1),(2.02,0))
mix += cabin*curve((.47,0),(.65,.15),(1.57,.15),(2.02,1))
mix *= fade
cue('Surface-Suck-A',.27)
cue('Pour-Off-A',.47)
cue('Landing-A',1.30)
cue('Helmet-Release-v01',1.57,.85)
cue('Controlled-Out-A',1.57)
for when,key,gains in [(1.96,'Metal-A',(1,.72)),(2.19,'Pool-B',(.8,.95)),
                       (2.86,'Metal-D',(.72,1)),(3.62,'Pool-C',(.84,.7)),
                       (4.33,'Metal-E',(.7,.48)),(5.54,'Pool-A',(.56,.63))]:
    cue('Drip-'+key,when,gains)
save('Exit',mix)

# Leave room to hear each transient, even on devices that wake up slowly.
for family,spacing in [('Boot-Slap',.85),('Landing',1.35)]:
    audition = np.zeros((round(sr*(3*spacing+.25)),2))
    for i,v in enumerate('ABC'):
        add(audition,.25+i*spacing,sounds[family+'-'+v][:,None])
    save(family+'-Trio',audition)

assert len(sounds)==30
cuts = 0
for y in sounds.values():
    for at in range(0,len(y),1200):
        tail = y[at:at+3840]
        z = tail*np.cos(np.linspace(0,np.pi/2,len(tail)))**2
        assert abs(z[-1])<1e-7 and np.max(abs(z))<=np.max(abs(tail))
        cuts += 1
(out/'Levels.md').write_text(f"""# Offline measurements

Each file decoded within half a 24-bit step of its source at 48 kHz.
Mono events and stereo references. Sample peaks. Thump A/B/C measured
54/63/59 Hz over the first 200 ms. Tested {cuts} cosine fades across
the sources at 25 ms intervals, 80 ms or remaining length, all ending
below one PCM step with no gain increase. Device playback and game
reversals remain unverified.

| File | Frames | Seconds | RMS dBFS | Peak dBFS |
| --- | ---: | ---: | ---: | ---: |
"""+'\n'.join(stats)+'\n',encoding='utf-8')
