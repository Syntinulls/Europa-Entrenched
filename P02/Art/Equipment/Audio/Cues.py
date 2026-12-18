"""Short mechanical handling foley. Python with NumPy."""
import numpy as np, wave
from pathlib import Path
d=Path(__file__).resolve().parent
sr=48000
r=np.random.default_rng(317)
def swish(t,mid,width,freq):
 n=r.normal(size=t.size)
 spec=np.fft.rfft(n)
 f=np.fft.rfftfreq(len(t),1/sr)
 spec*=np.exp(-.5*(np.log((f+1)/freq)/.62)**2)
 n=np.fft.irfft(spec,n=t.size)
 return n/n.std()*np.exp(-.5*((t-mid)/width)**2)*(1+.19*np.sin(2*np.pi*36*t))
def knock(t,start,f):
 x=np.maximum(0,t-start)
 modes=sum(a*np.sin(2*np.pi*f*q*x)*np.exp(-x/b) for a,q,b in [(1,1,.024),(.47,2.4,.014),(.2,6.73,.008),(.11,11,.006)])
 return (1-np.exp(-x/.0004))*modes+.24*swish(t,start+.003,.002,1950)
def save(name,s,db):
 s[:200]*=np.linspace(0,1,200)
 s[-800:]*=np.linspace(1,0,800)
 s*=10**(db/20)/max(abs(s))
 with wave.open(str(d/(name+'.wav')),'wb') as out:
  out.setparams((1,3,sr,0,'NONE',''))
  out.writeframes((s*8388607).astype('<i4').view('u1').reshape(-1,4)[:,:3].tobytes())
 return s
def cue(name,length,db,hits,cloth):
 t=np.arange(int(sr*length))/sr
 return save(name,sum(a*knock(t,m,f) for m,f,a in hits)+sum(a*swish(t,m,w,f) for m,w,f,a in cloth),db)
# Preserve four noise draws here and six in Swap for the approved downstream seeds.
def air(name,length,db,bands):
 t=np.arange(int(sr*length))/sr
 f=np.fft.rfftfreq(len(t),1/sr)
 soft=1/np.sqrt(1+(f/1650)**6)
 mix=np.zeros_like(t)
 for mid,width,freq,level in bands:
  spectrum=np.fft.rfft(r.normal(size=len(t)))
  spectrum*=soft*np.exp(-.5*(np.log((f+1)/freq)/.64)**2)
  wind=np.fft.irfft(spectrum,n=len(t))
  mix+=level*wind/wind.std()*np.exp(-.5*((t-mid)/width)**2)
 edge=np.minimum(t,length-t)
 return save(name,mix*np.sin(np.pi/2*np.clip(edge/.056,0,1))**2,db)
# One smooth pass, with a light trailing breath of air.
take=air('Draw',.367,-23,[(.115,.047,350,.58),(.158,.059,565,1),
          (.186,.054,880,.31),(.208,.058,1130,.13)])
stow=cue('Stow',.300,-18,[(.186,133,.63),(.213,376,.35)],[(.108,.045,630,.10)])
# Downstroke darkens, then a brighter return stroke crosses the hidden grip exchange.
swap=air('Swap',.6,-22,[(.119,.053,770,.28),(.161,.063,510,.74),
    (.202,.060,330,.57),(.358,.064,380,.53),(.395,.066,590,.9),(.443,.058,940,.29)])
place=cue('Place',.205,-22,[(.038,158,.65),(.061,430,.19)],[(.035,.016,880,.098)])
refuse=cue('Blocked',.165,-23,[(.013,192,.64),(.062,137,.49)],[(.03,.013,530,.075)])
gap=np.zeros(int(.38*sr))
save('Review',np.concatenate([take,gap,swap,gap,stow,gap,place,gap,refuse]),-12)

