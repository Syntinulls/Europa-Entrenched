"""Offline review pass for mono 48 kHz effects. Never change reviewed sources."""
import hashlib
import json
from pathlib import Path
import sys

base = Path(__file__).resolve().parent
sys.path.insert(0, str(base / '.audio'))
import numpy as np
import soundfile as sf


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def measure(x):
    # BS.1770 K weighting at 48 kHz, zero padded to avoid circular wrap.
    # Short effects use the loudest 200 ms instead of integrated programme LUFS.
    n = len(x) + 4800
    z = np.exp(-2j * np.pi * np.fft.rfftfreq(n))
    shelf = (1.53512486 - 2.69169619*z + 1.19839281*z*z) / (1 - 1.69065929*z + .73248077*z*z)
    hp = (1 - 2*z + z*z) / (1 - 1.99004745*z + .99007225*z*z)
    y = np.fft.irfft(np.fft.rfft(x, n) * shelf * hp, n)
    energy = np.cumsum(np.r_[0., y*y])
    w = min(len(x), 9600)
    return -0.691 + 10*np.log10(max(1e-14, (energy[w:] - energy[:-w]).max()/w))


def screen(x):
    # Persistent energy and broadband tails are flags for listening, never auto-removal.
    frames = x[:len(x)//960*960].reshape(-1, 960)
    levels = 10*np.log10(np.mean(frames**2, axis=1)+1e-14)
    floor, loud = np.percentile(levels, [15, 95])
    spectrum = abs(np.fft.rfft(frames*np.hanning(960)))**2 + 1e-18
    flat = np.exp(np.mean(np.log(spectrum), axis=1))/np.mean(spectrum, axis=1)
    flags = []
    if loud-floor < 14:
        flags.append('Sustained sound')
    if np.mean((flat > .06) & (levels > loud-35)) > .15:
        flags.append('Broadband sound')
    if np.mean(levels[-max(2,len(levels)//6):]) > loud-14:
        flags.append('Check tail')
    return flags


def master(x):
    if not np.isfinite(x).all() or np.max(abs(x)) < 1e-5:
        raise ValueError('Invalid or silent input')
    # Gentle 2:1 compression above the loud 10 ms frames, anticipatory attack.
    frames = np.pad(x, (0, -len(x)%480)).reshape(-1, 480)
    db = 10*np.log10(np.mean(frames**2, axis=1)+1e-14)
    reduction = np.clip((db - np.percentile(db, 90) + 4)/2, 0, 6)
    for i in range(1,len(db)):
        reduction[i] = max(reduction[i], reduction[i-1]*.88)
    y = x * 10**(-np.interp(np.arange(len(x)), np.arange(len(db))*480, reduction)/20)
    # Look-ahead peak limiter with 2 ms blocks, 60 ms release.
    peaks = abs(np.pad(y, (0, -len(y)%96))).reshape(-1,96).max(axis=1)
    def render(gain):
        cuts = np.maximum(0, gain+2+20*np.log10(peaks+1e-12))
        for i in range(1,len(cuts)):
            cuts[i] = max(cuts[i], cuts[i-1]*.967)
        edges = np.maximum(np.r_[cuts,0], np.r_[0,cuts])
        return y * 10**((gain-np.interp(np.arange(len(y)), np.arange(len(edges))*96, edges))/20)
    gain = -25-measure(y)
    for _ in range(5):
        out = render(gain)
        delta = -25-measure(out)
        if abs(delta)<.1:
            break
        gain += min(delta, 1)
    return out


def run(rows=None, output='mastered.json'):
    if rows is None:
        rows = json.loads((base/'choices.json').read_text())
    for row in rows:
        for opt in row['options']:
            src = base/opt['audio'][1:]
            assert digest(src)==opt['sha256']
            x, rate = sf.read(src)
            assert rate==48000 and x.ndim==1
            if row.get('round')==2 and row['cue']=='Fab_Cycle':
                # Warm the compressor and limiter across the wrap boundary.
                y = master(np.tile(x,3))[len(x):2*len(x)]
            else:
                y = master(x)
            trim = row.get('trim_db',0)
            y *= 10**(trim/20)
            target = src.with_name('Balanced-'+src.name)
            sf.write(target,y,rate,subtype='PCM_24')
            out, sr = sf.read(target)
            assert sr==rate and len(x)==len(out) and abs(out).max()<.795
            level = round(float(measure(out)),2)
            flags = screen(out)
            if abs(level+25-trim)>1:
                flags.append('Check level')
            opt.update(original_sha256=opt['sha256'],sha256=digest(target),
                       audio='/'+target.relative_to(base).as_posix(),level=level,flags=flags,
                       peak=round(float(20*np.log10(abs(out).max())),2))
            if len(opt['sources'])>1:
                opt['id'] = '+'.join(str(s['id']) for s in opt['sources'])
        assert len({o['id'] for o in row['options']})==len(row['options'])
    if not output:
        return
    manifest = base/output
    manifest.write_text(json.dumps(rows,indent=2))
    opts = [o for r in rows for o in r['options']]
    print(len(opts), min(o['level'] for o in opts),max(o['level'] for o in opts),
          max(o['peak'] for o in opts),sum(bool(o['flags']) for o in opts),digest(manifest))


if __name__=='__main__':
    run()
