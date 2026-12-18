"""Offline synthesis of one continuous annunciator stroke. Python 3 and NumPy."""
import wave
import hashlib
from pathlib import Path
import numpy as np

out = Path(__file__).resolve().parent
carry = out.parents[2] / 'Carryover'
rate = 48000
rng = np.random.default_rng(70203)
t = np.arange(48000)/rate
tau = np.pi*2

def ramp(x):
    return .5 - .5*np.cos(np.pi*np.clip(x,0,1))

def db(v):
    return 20*np.log10(v)

def read(f):
    with wave.open(str(f),'rb') as w:
        assert w.getparams()[:3] == (1,3,48000)
        u = np.frombuffer(w.readframes(w.getnframes()),dtype='u1').astype('i4').reshape(-1,3) @ [1,256,65536]
        return ((u+8388608)%16777216-8388608)/8388608

def write(name,signal):
    f = out/(name+'.wav')
    assert np.max(abs(signal)) < 1
    samples = np.rint(signal*8388607).astype('<i4')
    with wave.open(str(f),'wb') as w:
        w.setparams((1,3,rate,0,'NONE','not compressed'))
        w.writeframes(samples.view('u1').reshape(-1,4)[:,:3].tobytes())
    result = read(f)
    assert np.max(abs(result-signal)) < 2/8388608
    print(name,len(result)/rate,'s',round(db(np.max(abs(result))),2),'peak',round(db(np.mean(result**2)**.5),2),'RMS',hashlib.sha256(f.read_bytes()).hexdigest())

# A single voiced envelope, gentle negative inflection as the supply sags.
frequency = 429 + 13*np.exp(-t/.021) - 51*ramp((t-.225)/.332)
phase = tau*np.cumsum(frequency)/rate + .016*np.sin(tau*54*t)
voice = np.sin(phase) + .185*np.sin(2*phase+.4) + .136*np.sin(3*phase-.55) + .066*np.sin(5*phase)
speaker = np.tanh(1.2*voice) + .155*np.sin(phase*.5)
envelope = ramp((t-.008)/.016)*(1-ramp((t-.53)/.075))*(.81+.19*np.exp(-t/.09))
dry = speaker*envelope*(1+.045*np.sin(tau*54*t))
# Short diffuse industrial enclosure, no hard relay click or separate ring.
ir = rng.normal(size=rate)*np.exp(-t/.061)*ramp((t-.013)/.01)
ir *= .121/np.linalg.norm(ir)
for ms,a in [(7.6,.098),(11.7,-.068),(17.4,.056),(22.1,.043)]:
    ir[round(ms*48)] += a
cue = dry + np.fft.irfft(np.fft.rfft(dry,rate*2)*np.fft.rfft(ir,rate*2))[:rate]
cue *= (1-ramp((t-.88)/.1))*ramp(t/.004)
cue *= 10**(-18/20)/np.max(abs(cue))
write('Shutdown-Warning',cue)
preview = np.zeros(rate*4)
for name,gain in [('Audio/P01/Cabin-Air-v01.wav',1.6),('P01-Final/Audio/Hull.wav',1)]:
    preview += np.resize(read(carry/name),preview.size)*gain
preview[rate:rate*2] += cue
u=np.arange(preview.size)/rate
write('Cabin-preview',preview*ramp(u/.275)*ramp((4-u)/.47))
