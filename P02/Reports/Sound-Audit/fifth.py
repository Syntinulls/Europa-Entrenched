"""Industrial repair beds and light plastic power-on cues."""
import fourth as fx
from master import base, np, json, digest

fx.folder = base/'Clips'/'Fifth'
fx.folder.mkdir(exist_ok=True)
sr = fx.rate
repair = fx.current('Fab_Engage','Industrial repair · each loop lasts longer than the entire repair')
seat = fx.current('Filter_Seat','Light plastic snap followed by a power-on jingle')
repair['round'] = seat['round'] = 5

for name,duration,pump,compressor,blend,cutoff in [
    ('Hydraulic pump',7,.82,.72,.18,1450),
    ('Pneumatic press',8,.71,.88,.78,2050),
    ('Low geared conveyor',9,.56,.68,.42,1050)]:
    fx.sources = []
    x = fx.loop(529215,.12,duration,pump)
    y = fx.loop(162400,1.22,duration,compressor)
    t = np.arange(len(x))/sr
    # Integer stroke counts keep pressure modulation continuous at the seam.
    phase = 2*np.pi*t/duration
    pulses = (.5+.5*np.cos((duration+3)*phase+.32*np.sin(phase)))**3
    bed = (1-blend)*x + blend*y
    bed *= .82+.18*pulses
    if duration==8:
        bed += .23*pulses*x
    f = np.fft.rfftfreq(len(x),1/sr)
    bed = np.fft.irfft(np.fft.rfft(bed)*(1-np.exp(-(f/46)**4))/(1+(f/cutoff)**4))
    fx.render(repair,name,bed)

for name,key,start,speed,notes,spacing in [
    ('Soft tab · two rising notes',211175,0,1.08,[523.25,783.99],.115),
    ('Plastic catch · bright triad',686167,.635,1.17,[493.88,622.25,739.99],.087),
    ('Light clip · octave bloom',151778,.069,1.12,[392,587.33,784],.122)]:
    fx.sources = []
    snap = fx.cut(key,start,.175,speed)
    snap[:144] *= np.linspace(0,1,144)
    snap[-2400:] *= np.linspace(1,0,2400)
    x = np.zeros(sr)
    x[960:960+len(snap)] = snap
    click = round(float(np.argmax(abs(x))/sr),5)
    for i,hz in enumerate(notes):
        t = np.maximum(0,np.arange(sr)/sr-click-.118-i*spacing)
        env = (1-np.exp(-t/.008))*np.exp(-t/(.115 if i==len(notes)-1 else .063))
        phase = 2*np.pi*hz*(t-.0008*(1-np.exp(-t/.019)))
        x += .19*env*(np.sin(phase)+.15*np.sin(phase*2)+.052*np.sin(phase*3))
    x[-2400:] *= np.linspace(1,0,2400)
    fx.render(seat,name,x,click,trim=-3)

target = base/'fifth.json'
data = json.dumps([repair,seat],indent=2)
assert not target.exists() or target.read_text()==data
target.write_text(data)
print(digest(target))
