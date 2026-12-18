"""Offline art export for the approved ER 07 terminal designs."""
from pathlib import Path
import csv
import sys
from PIL import Image, ImageChops

out=Path(__file__).resolve().parent
sys.dont_write_bytecode=True
sys.path.insert(0,str(out.parents[1]))
import Studies as s

# Preserve the original seven-segment vertices, including the unequal colon advance.
segments=('abcdef','bc','abdeg','abcdg','bcfg','acdfg','acdefg','abc','abcdefg','abcdfg')
def seven(x,y,ch):
    if ch==':':
        for j in (44,120):
            s.box(x+21,y+j,23,23,255)
        return
    for part in segments[int(ch)]:
        if part in 'agd':
            Y=y+10+'agd'.index(part)*78
            s.poly([(x+18,Y),(x+28,Y-10),(x+101,Y-10),(x+111,Y),(x+101,Y+10),(x+28,Y+10)],255)
        else:
            X=x+(115 if part in 'bc' else 14)
            Y=y+10+(78 if part in 'ce' else 0)
            s.poly([(X,Y+3),(X+10,Y+13),(X+10,Y+65),(X,Y+75),(X-10,Y+65),(X-10,Y+13)],255)

atlas=Image.new('L',(2048,2048))
rows=[]
for family,chars in [('Panel',sorted(s.paths)),('Clock','0123456789:')]:
    for ch in chars:
        k=len(rows)
        x,y=(k%10)*204+8,(k//10)*256+16
        w,h=(188,200) if family=='Panel' else (68 if ch==':' else 145,176)
        s.start(w+16,h+16)
        if family=='Panel':
            s.text(8,8,ch,h,c=255)
        else:
            seven(8,8,ch)
        tile=s.im.resize((w+16,h+16),Image.Resampling.LANCZOS)
        assert bool(tile.getbbox())==(ch!=' ')
        assert x+w+8<=atlas.width and y+h+8<=atlas.height
        atlas.paste(tile,(x-8,y-8))
        rows.append([family,ord(ch),x,y,w,h,w])

rgba=Image.new('RGBA',atlas.size,(255,255,255,255))
rgba.putalpha(atlas)
rgba.save(out/'PanelMeter.png')
with (out/'Metrics.csv').open('w',newline='',encoding='ascii') as f:
    writer=csv.writer(f)
    writer.writerow(['Face','Codepoint','Left','Top','Width','Height','Advance'])
    writer.writerows(rows)

# Reassemble the approved clock examples from the final atlas, before phosphor.
atlas=Image.open(out/'PanelMeter.png').getchannel('A')
def compose(face,st,w,h):
    dst=Image.new('L',(w,h))
    pen=0
    for ch in st:
        _,_,x,y,tw,th,adv=next(r for r in rows if r[:2]==[face,ord(ch)])
        dst.paste(atlas.crop((x,y,x+tw,y+th)),(pen,0))
        pen+=adv
    return dst
s.family='B'
s.hot=255  # Compare opaque coverage before green tint.
s.export=lambda _:None
for idx,st in enumerate(('01:00:00','00:15:00','00:05:00','00:00:00')):
    s.timer(idx)
    ref=s.im.resize((1080,336),Image.Resampling.LANCZOS).crop((40,136,1046,312))
    check=compose('Clock',st,1006,176)
    assert ImageChops.difference(ref,check).getbbox() is None

proof=Image.new('RGB',(964,510),'#07160e')
for j,st in enumerate(('ABCDEFGHIJKLM','NOPQRSTUVWXYZ','0123456789',''.join(ch for ch in sorted(s.paths) if not ch.isalnum())[:14],''.join(ch for ch in sorted(s.paths) if not ch.isalnum())[14:])):
    mask=compose('Panel',st,188*len(st),200).resize((56*len(st),60),Image.Resampling.LANCZOS)
    proof.paste('#92ff98',(24,18+j*72,24+mask.width,18+j*72+mask.height),mask)
mask=compose('Clock','01234:56789',1518,176).resize((910,106),Image.Resampling.LANCZOS)
proof.paste('#92ff98',(24,390,934,496),mask)
proof.save(out/'Proof.png')
print(len(s.paths),'panel characters, 11 clock glyphs, four countdown comparisons passed')
