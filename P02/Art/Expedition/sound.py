"""48 kHz dry suit transducer cues. Periodic one-second sweep."""
from pathlib import Path
import math as m, wave, random
from PIL import Image,ImageDraw,ImageFont
root=Path(__file__).parent
out=root/'Audio'
out.mkdir(exist_ok=True)
rng=random.Random(405)
rate=48000
def osc(x):return m.sin(m.tau*x)
def bell(t,f,d):
    if t<0:return 0
    return (1-m.exp(-t*210))*m.exp(-t/d)*(osc(t*f)+.12*osc(t*f*2.007))
def electronics():
    # Wrap tails at the buffer boundary. Seed separately to preserve pickup.
    seq=random.Random(288)
    tracks=[[0.]*(rate*2) for _ in range(3)]
    for j,count in enumerate([30,74,260]):
        for i in range(count):
            start=round(rate*(2*i/count+seq.uniform(-.006,.006)))
            width=round(rate*seq.uniform(*[(.063,.118),(.014,.039),(.034,.092)][j]))
            f=seq.choice([[1220,1285,1370,1435,1530],[1710,1810,2040,2130],[940,1110,1490,1780,2180,2420]][j])
            power=[.86,.46,.082][j]*seq.uniform(.38,1)
            shift=seq.uniform(-90,90)
            for k in range(width):
                t=k/rate
                u=k/width
                env=m.sin(m.pi*u)**2
                v=osc((f+shift*u)*t)+.42*osc((f*1.045-shift*u)*t)
                tracks[j][(start+k)%len(tracks[j])]+=power*env*v
    return tracks
parts=electronics()
def sweep(t):return sum(a[round(t*rate)] for a in parts)
def complete(t):
    return bell(t,536,.108)+.74*bell(t-.097,804,.14)+.23*bell(t-.117,808,.085)
def pickup(t):
    global low,high
    n=rng.uniform(-1,1)
    low+=.038*(n-low)
    high+=.21*(n-high)
    return (.63*bell(t,171,.043)+.36*bell(t-.06,249,.032)
        +(high-low)*sum(max(0,1-abs(t-a)/w)**2 for a,w in [(.022,.022),(.062,.042),(.13,.09)]))
low=high=0
img=Image.new('RGB',(1500,384),'#0c1b20')
draw=ImageDraw.Draw(img)
font=ImageFont.truetype(str(root.parent/'Carryover/Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf'),24)
for row,(name,fn,duration,peak) in enumerate([('ScanLoop',sweep,2,.094),('ScanComplete',complete,.84,.23),('Pickup',pickup,.32,.18)]):
    size=round(rate*duration)
    samples=[fn(i/rate)*(1 if not row else min(1,(size-i-1)/2400)) for i in range(size)]
    gain=peak/max(map(abs,samples))
    v=[s*gain for s in samples]
    assert abs(v[0]-v[-1])<.02
    if not row:
        for label,part in zip(['Packets','Chatter','Air'],parts):
            with wave.open(str(root/(label+'.wav')),'wb') as stem:
                stem.setparams((1,3,rate,0,'NONE',''))
                stem.writeframes(b''.join(round(s*gain*8388607).to_bytes(3,'little',signed=True) for s in part))
    path=out/(name+'.wav')
    with wave.open(str(path),'wb') as w:
        w.setparams((1,3,rate,0,'NONE',''))
        w.writeframes(b''.join(round(s*8388607).to_bytes(3,'little',signed=True) for s in v))
    with wave.open(str(path)) as w:assert w.getnframes()==size
    y=64+128*row
    draw.text((30,y-30),name,font=font)
    draw.text((30,y),f'{size//48} ms',font=font,fill='#83adae')
    draw.line((240,y,1440,y),'#285058')
    for i in range(0,size,80):
        block=v[i:i+80]
        x=240+i//80
        draw.line((x,y-220*max(block),x,y-220*min(block)),'#6af2df')
    print(name,round(10*m.log10(sum(x*x for x in v)/size),2),'dBFS RMS')
img.save(out/'Cues.png')
