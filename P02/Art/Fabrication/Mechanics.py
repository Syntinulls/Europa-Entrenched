"""Rebuild mechanical cues and manifest. Keep the original Ready intervals at lower gain."""
from pathlib import Path
from math import exp, pi, sin, cos, tau
import random, wave, array, hashlib

root=Path(__file__).resolve().parent
rate=48000

def render():
    paths=[root/(key+'.png') for key in ('Tray','Lever','Medium','Cassette','Socket')]
    for key,length,peak in [('Select',.065,.074),('Press',.125,.119),('Engage',.52,.165),
                            ('Lock',1.24,.30),('Cycle',6,.044),('Ready',.91,.11)]:
        rng=random.Random(key)
        samples=[0.0]*round(length*rate)

        def contact(start,weight,scale=1,tail=.018):
            # Damped inharmonic housing modes excited by a rounded contact.
            pos=round(start*rate)
            modes=[(f*scale*rng.uniform(.94,1.06),g,decay) for f,g,decay in
                   [(174,.77,1),(419,.54,1.6),(728,.45,2),(1271,.27,2.3),(2033,.13,3.2)]]
            for i in range(min(round(7*tail*rate),len(samples)-pos)):
                t=i/rate
                u=t+.00045*(1-exp(-t/.002))
                strike=sum(g*sin(tau*f*u)*exp(-decay*t/tail) for f,g,decay in modes)
                samples[pos+i]+=weight*strike*(1-exp(-t/.00082))

        def pawl(start,count,spacing,g):
            for j in range(count):
                t=start+spacing*(j+.21*j*j/count)
                contact(t,g*rng.uniform(.42,1),rng.uniform(.86,1.24),.008)
                contact(t+.009,g*.22,.69,.012)

        if key=='Select':
            contact(0,.7,1.36,.008)
            contact(.011,.19,1.17,.006)
        elif key=='Press':
            contact(0,.85,.92,.013)
            contact(.024,.36,.74,.014)
        elif key=='Engage':
            contact(0,.57)
            pawl(.046,6,.028,.42)
            contact(.275,.85,.73,.025)
        elif key=='Lock':
            from Repair import stroke
            samples=stroke()
        elif key=='Ready':
            for i in range(len(samples)):
                t=i/rate
                u=max(0,t-.135)
                samples[i]=(sin(tau*522*t)*exp(-6*t)+.66*sin(tau*783*u)*exp(-5*u))*min(1,t*250,(length-t)*80)
        else:
            # One revolution per two seconds. Integer tooth counts keep phase
            # continuous across revolutions, with slower travel under load.
            period=2*rate
            for i in range(period):
                a=tau*i/period
                angle=a-.19*sin(a)+.046*sin(2*a)+.011*sin(5*a)
                load=.72-.23*cos(a)+.05*cos(3*a)
                mesh=sin(389*angle+.42*sin(31*angle))
                spindle=sin(147*angle+.19*sin(17*angle))
                samples[i]=load*(.33*spindle+.14*mesh+.056*sin(781*angle)+.04*sin(1131*angle))
            for j in range(38):
                t=(j+.5)/19
                contact(t+.042*sin(pi*t),rng.uniform(.07,.19),.8,.007)
            pawl(.18,7,.038,.47)
            pawl(1.21,5,.046,.35)
            contact(.607,.46,.64,.026)
            contact(1.59,.39,.69,.028)
            samples=samples[:period]*3
            assert samples[:period]==samples[period:2*period]
            for i in range(len(samples)):
                fade=min(1,i/(rate*.23),(len(samples)-1-i)/(rate*.37))
                samples[i]*=.5-.5*cos(pi*fade)
        if key=='Lock':
            gain=32767
        else:
            # Gentle two-pole rolloff to soften metal contact on headphones.
            for _ in range(2):
                y=0
                for i,x in enumerate(samples):
                    y+=.21*(x-y)
                    samples[i]=y
            for i in range(240):
                samples[-1-i]*=i/240
            gain=2*peak*32767/max(map(abs,samples))
        path=root/(key+'.wav')
        with wave.open(str(path),'wb') as out:
            out.setparams((1,2,rate,0,'NONE',''))
            out.writeframes(array.array('h',(round(x*gain) for x in samples)).tobytes())
        paths.append(path)

    (root/'Import.csv').write_text('File,Bytes,SHA256\n'+''.join(
        f'{p.name},{p.stat().st_size},{hashlib.sha256(p.read_bytes()).hexdigest().upper()}\n' for p in paths))

if __name__=='__main__':
    render()
