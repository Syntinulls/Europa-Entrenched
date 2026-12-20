"""Bake review sequences and context mixes so any native WAV player works."""
from pathlib import Path
import wave,array
root=Path(__file__).resolve().parent
def samples(p):
    with wave.open(str(p)) as f:
        b=f.getsampwidth()
        x=f.readframes(f.getnframes())
        return [int.from_bytes(x[i:i+b],'little',signed=True)/2**(8*b-1) for i in range(0,len(x),b)]
def save(name,x):
    assert max(map(abs,x))<1
    with wave.open(str(root/name),'wb') as f:
        f.setparams((1,2,48000,0,'NONE','NONE'))
        f.writeframes(array.array('h',(round(v*32767) for v in x)).tobytes())
bed=samples(root/'PodOcean.wav')
for key in ['Ref','A','B','C']:
    clips={}
    for id in 'Select Press Engage Lock Cycle Ready Denied Blocked'.split():
        p=root.parents[1]/'Art'/('Interaction' if id in ['Denied','Blocked'] else 'Fabrication')/(id+'.wav')
        clips[id]=samples(p if key=='Ref' else root/f'{key}-{id}.wav')
    for id,events in [('Run',[('Select',0),('Press',.36),('Cycle',.41),('Ready',6.41),('Press',7.5)]),('Repeat',[('Select',i*.175) for i in range(6)])]:
        z=[0.]*max(round(t*48000)+len(clips[c]) for c,t in events)
        for c,t in events:
            for i,v in enumerate(clips[c],round(t*48000)):z[i]+=v
        save(f'{key}-{id}.wav',z)
        clips[id]=z
    for id,x in clips.items():
        z=[0.]*21600+x+[0.]*19200
        y=[.81*(v+bed[i%len(bed)])*min(1,(len(z)-1-i)/5760) for i,v in enumerate(z)]
        save(f'Mix-{key}-{id}.wav',y)
