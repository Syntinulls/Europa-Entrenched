"""Offline Step 05 interaction masters and listening comparisons."""
import wave, hashlib, csv
from pathlib import Path
from math import log10
import struct, sys
out=Path(__file__).resolve().parent
art=out.parent
rate=48000

def read(p,seconds=10):
    with wave.open(str(p),'rb') as w:
        assert w.getframerate()==rate
        b=w.readframes(rate*seconds)
        n=w.getsampwidth()
        return [int.from_bytes(b[i:i+n],'little',signed=True)/2**(8*n-1)
                for i in range(0,len(b),n*w.getnchannels())]

def write(path,x):
    assert max(map(abs,x))<1
    with wave.open(str(path),'wb') as w:
        w.setparams((1,3,rate,0,'NONE',''))
        w.writeframes(b''.join(round(s*8388607).to_bytes(3,'little',signed=True) for s in x))

def denial(source):
    with wave.open(source,'rb') as w:
        assert w.getparams()[:4]==(2,2,rate,71040)
        pairs=struct.iter_unpack('<hh',w.readframes(28800))
        x=[(l+r)/65536 for l,r in pairs]
    for i in range(96):
        x[i]*=i/96
    for i in range(1920):
        x[-1-i]*=i/1920
    # Match the prior refusal over the active double pulse (440 ms).
    gain=10**(-15.8/20)/(sum(s*s for s in x[:21120])/21120)**.5
    write(out/'Denied.wav',[gain*s for s in x])

# A normal rebuild uses the delivered master without needing Downloads.
if len(sys.argv)>1:
    denial(sys.argv[1])
sources={'Equipment/Audio':'Blocked Draw Swap Stow Place',
         'Expedition/Audio':'Pickup ScanComplete ScanLoop',
         'Cabin/Audio/Cues':'Locker-Open Locker-Close Filter-Seat Log-Open Log-Close',
         'Carryover/Audio/P01':'Lamp-Switch-v01 Wrist-Raise-v01 Helmet-Seal-v01 Helmet-Release-v01'}
masters=[out/'Denied.wav']
for folder,names in sources.items():
    for name in names.split():
        p=art/folder/(name+'.wav')
        x=read(p,60)
        with wave.open(str(p)) as w:
            assert w.getnchannels()==1 and len(x)==w.getnframes(),p
        gain=min(2,.89/max(map(abs,x)))
        print(name,round(20*log10(gain),2))
        write(out/p.name,[gain*s for s in x])
        masters.append(out/p.name)

with (out/'Import.csv').open('w',newline='') as f:
    rows=csv.writer(f)
    rows.writerow(['File','Bytes','SHA256'])
    for p in masters:
        rows.writerow([p.name,p.stat().st_size,hashlib.sha256(p.read_bytes()).hexdigest().upper()])

# Same bed and sequence for both passes. Only the interaction level changes.
for bed in ['Cabin-Air-v01','Current']:
    x=read(art/'Carryover/Audio/P01'/(bed+'.wav'),6)
    rms=(sum(s*s for s in x)/len(x))**.5
    for label,k in [('Low',.5),('High',1)]:
        y=[s*.04/rms for s in x]
        for start,p in [(.4,out/'Denied.wav'),(1.4,art/'Fabrication/Lock.wav'),
                        (3,out/'Draw.wav'),(4.6,out/'Pickup.wav')]:
            for i,s in enumerate(read(p),round(start*rate)):
                if i<len(y): y[i]+=k*s
        for i in range(2400):
            y[i]*=i/2400
            y[-1-i]*=i/2400
        write(out/(bed+label+'.wav'),y)
