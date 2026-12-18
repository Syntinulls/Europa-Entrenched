"""Offline locker foley. Render after press.py to extend the cue sheet."""
from press import root, read, write, time, rate, shell, hit, add, band, np, csv, hashlib

def slide(up):
    t=time(.70)
    speed=np.sin(np.pi*np.clip((t-.04)/.58,0,1))**.75
    phase=2*np.pi*np.cumsum(speed)/rate
    rollers=.078*band(t,93,356)+.059*band(t,315,817)+.032*band(t,1450,3990)
    y=speed*rollers*(1+.25*np.sin(phase*18)+.14*band(t,15,78))
    y+=speed*.039*np.sin(phase*(238 if up else 185)+2*np.pi*61*t)
    # Lower stop cushioned by rubber, upper stop held by a spring catch.
    strikes=[(.012,1.22,.35,.49),(.038,.67,.59,.21),(.604,1.06,.55,.8),(.633,.52,1.4,.66)] if up else [
        (.009,.73,1.43,.77),(.032,1.04,.89,.54),(.589,1.26,.39,.91),(.614,.84,.56,.33)]
    for at,size,bright,gain in strikes:
        add(y,at,hit(size,bright),gain)
    for at in [.17,.284,.419,.48]:
        add(y,.66-at if up else at,hit(.39,.52),.057)
    return shell(y)

if __name__=='__main__':
    sheet=root/'Cues.csv'
    with sheet.open(newline='') as f:
        rows=[row for row in csv.reader(f) if not row[0].startswith('Cues/Locker-')]
    assert len(rows)==7
    for row in rows[1:]:
        assert hashlib.sha256((root/row[0]).read_bytes()).hexdigest()==row[-1]
    reel=read(root/'Cabin-preview.wav')[-rate*3:].copy()
    # Use original bed with no relay tail.
    reel-=read(root/'Dry-preview.wav')[-rate*3:]
    reel*=np.clip(time(3)/.15,0,1)
    for up,name,start in [(False,'Open',.35),(True,'Close',1.73)]:
        p=root/'Cues'/('Locker-'+name+'.wav')
        x=write(p,slide(up),-17)
        y=read(p)
        assert len(y)==33600 and abs(x-y).max()<1/8388608
        add(reel,start,y)
        rows.append(['Cues/'+p.name,.7,-17,round(10*np.log10(np.mean(y*y)),2),start,p.stat().st_size,hashlib.sha256(p.read_bytes()).hexdigest()])
    write(root/'Locker-preview.wav',reel)
    with sheet.open('w',newline='') as f:
        csv.writer(f).writerows(rows)
