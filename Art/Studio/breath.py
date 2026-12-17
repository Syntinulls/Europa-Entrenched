"""P01 sound design. Run with Blender's bundled Python and NumPy."""
from pathlib import Path
import numpy as np, wave
root=Path(__file__).resolve().parents[1]/'Audio/P01'
sr=48000
def load(name):
    with wave.open(str(root/(name+'.wav'))) as f:
        assert f.getsampwidth()==3 and f.getframerate()==sr
        a=np.frombuffer(f.readframes(f.getnframes()),np.uint8).reshape(-1,3)
        y=a.astype(float)@[1,256,65536]
        return ((y+8388608)%16777216-8388608).reshape(-1,f.getnchannels())/8388608
def save(name,y):
    assert np.max(abs(y))<1
    print(name, len(y)/sr, 'RMS, peak dB',np.round(20*np.log10([np.mean(y*y)**.5,np.max(abs(y))]),2))
    with wave.open(str(root/(name+'-v02.wav')),'wb') as f:
        f.setparams((1 if y.ndim==1 else y.shape[1],3,sr,0,'NONE',''))
        f.writeframes(np.rint(y*8388607).astype('<i4').view('u1').reshape(-1,4)[:,:3].copy().tobytes())
def air(duration,inhale,seed,level):
    rng=np.random.default_rng(seed)
    n=int(sr*duration)
    u=np.arange(n)/n
    hz=np.fft.rfftfreq(n,1/sr)
    # Broad, changing vocal tract resonances. No bubbling, valve transients or reverb.
    x=np.zeros(n)
    bands=([(1050,390,0.62),(1840,540,1),(3650,1130,0.53),(5800,1450,0.16)] if inhale else
           [(655,210,1),(1310,460,0.74),(2490,770,0.4),(4170,1190,0.23)])
    for i,(f,w,g) in enumerate(bands):
        spec=np.fft.rfft(rng.normal(size=n))
        f*=rng.uniform(.94,1.06)
        for k in [-1,1]:
            h=np.exp(-.5*((hz-f-k*w*.31)/w)**2)*(1-np.exp(-(hz/390)**4))
            x+=g*np.fft.irfft(spec*h,n=n)*(.5+k*(u-.5))
    env=([0,.05,.4,.8,.91,1,.93,.71,.48,.25,.08,0] if inhale else
         [0,.19,.61,.98,1,.83,.7,.49,.32,.17,.04,0])
    x*=np.interp(u,np.linspace(0,1,len(env)),env)*np.interp(u,np.linspace(0,1,21),rng.uniform(.91,1.09,21))
    return x*10**(level/20)/np.mean(x*x)**.5
samples={}
for j in range(2):
    for i,name in enumerate(['Inhale','Exhale']):
        x=air([[1.64,2.12],[1.79,2.01]][j][i],i==0,346+j*51+i,-39-1.5*i-j*.6)
        samples[j,i]=x
        save(name+('-B' if j else ''),x)
mix=load('Beacon-Return-Preview-v01')
dry=np.zeros_like(mix)
for j,(start,rate) in enumerate([(0.56,1),(5.54,1.08),(10.1,1.19),(14.05,1.14),(18.44,1.01)]):
    for i in range(2):
        x=samples[j%2,i]
        y=np.interp(np.arange(0,len(x),rate),np.arange(len(x)),x)
        a=round(start*sr)
        dry[a:a+len(y)]+=y[:,None]*(.59+(rate-1)*.46)
        start+=len(y)/sr+.24
mix+=dry
save('Suit-Return-Preview',mix)
cabin=load('Cabin-Air-v01')
out=np.zeros((int(34.5*sr),2))
def place(x,t,gain=1,fadein=0,fadeout=0):
    y=x.copy()*gain
    for z,d in [(y,fadein),(y[::-1],fadeout)]:
        n=round(sr*d)
        z[:n]*=np.linspace(0,1,n)[:,None]
    a=round(sr*t)
    out[a:a+len(y)]+=y
place(cabin[:round(sr*5.7)],0,1.6,1,1.15)
place(cabin[sr*11:sr*18],27.5,1.6,1.2,2)
place(mix,4.5,fadeout=2)
for name,t,g in [('Helmet-Seal',4.2,.8),('Hatch-Waterline',4.9,.8),('Hatch-Waterline',27.4,.68),('Helmet-Release',27.9,.8)]:
    place(load(name+'-v01'),t,g)
save('Hatch-Roundtrip-Preview',out)
