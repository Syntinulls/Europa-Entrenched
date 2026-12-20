"""Original modal tool sounds. No recording or external dependency required."""
import array, random, wave
from math import exp, sin, tau, tanh, sqrt, log10
from pathlib import Path

rate = 48000
review = Path(__file__).resolve().parents[2] / 'Reports/Step-05'

def stroke():
    rng = random.Random(606)
    size = round(rate*1.24)
    shell, steel, teeth = tracks = [[0.0]*size for _ in range(3)]

    def hit(track, at, modes, gain, scale, decay):
        # Multiple slightly detuned resonances per mode break up pure pitches.
        for freq, weight in modes:
            for _ in range(5):
                start = round(rate*(at+rng.uniform(0,.0017)))
                f = freq*scale*rng.uniform(.956,1.044)
                d = decay*rng.uniform(.64,1.37)/(1+f/4500)
                phase = rng.uniform(-1.7,1.7)
                for i in range(min(size-start, round(rate*d*7))):
                    t = i/rate
                    u = t+.00021*(1-exp(-t/.002))
                    track[start+i] += gain*weight*sin(tau*f*u+phase)*exp(-t/d)*(1-exp(-t/.00052))

    body = [(181,.46),(398,.62),(516,1),(808,.71),(1140,.57)]
    edge = [(1430,.47),(1740,.48),(2290,.72),(2710,.68),(3360,.53),(4250,.4),(5310,.35)]
    for at,g,p in [(.018,1,.98),(.055,.23,1.09),(.432,.46,1.12),(.856,.65,.91),(.918,.14,1.15)]:
        hit(shell,at+.001,body,g,p,.033)
        hit(steel,at,edge,.84*g,p,.023)
        hit(steel,at+.008,[(1148,.5),(2326,.27),(3330,.15)],g*.37,p,.086)
    # A free spin meets increasing resistance. The pawl seats, then the hand resets.
    for times, strength, pitch in [
        ([153,165,179,196,219,249,290,346,429], .91, 1.04),
        ([634,644,658,679,712,765,853], 1.06, .94),
    ]:
        for j,ms in enumerate(times):
            at=ms/1000
            load=j/(len(times)-1)
            seat=j==len(times)-1
            g=strength*(.135+.13*load**2)*rng.uniform(.81,1.16)
            tune=pitch*(1.12-.32*load)*rng.uniform(.96,1.04)
            hit(teeth,at,edge,g,tune,.009+.006*load)
            hit(teeth,at+.002,body,g*(.62+load),.83*tune,.012+.016*load)
            if seat:
                hit(teeth,at+.007,body,.32*strength,.64,.031)
                hit(teeth,at+.032,edge,.067,.82,.011)
    # Early bench reflections and a softer, dispersed return.
    for track in tracks:
        dry=track.copy()
        for delay,g in [(.012,.18),(.021,-.12),(.038,.094),(.057,.06),(.079,-.043),(.106,.027)]:
            lag=round(delay*rate)
            for i in range(lag,size):
                track[i]+=dry[i-lag]*g
        for i in range(480):
            track[-i-1]*=i/480

    mix=list(map(sum,zip(*tracks)))
    def rms(x):
        return sqrt(sum(v*v for v in x)/size)
    # Fit the approved RMS and ceiling together with soft peak compression.
    lo,hi=0.,10.
    for _ in range(20):
        k=(lo+hi)/2
        master=[.60*tanh(k*v) for v in mix]
        if rms(master)<.077625:
            lo=k
        else:
            hi=k
    for name,track in zip(('Housing','Metal','Ratchet','Repeat'),tracks+[master]):
        audio=master*3 if name=='Repeat' else [v*.60*tanh(k*m)/m if m else 0 for v,m in zip(track,mix)]
        with wave.open(str(review/(name+'.wav')),'wb') as out:
            out.setparams((1,2,rate,0,'NONE',''))
            out.writeframes(array.array('h',(round(v*32767) for v in audio)).tobytes())
    print('Repair peak and RMS dBFS',20*log10(max(map(abs,master))),20*log10(rms(master)), 'drive',k)
    return master
