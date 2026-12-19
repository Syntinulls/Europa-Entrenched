"""Run with Python -B and Pillow. All output stays beside this file."""
import csv
import random
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter

root = Path(__file__).resolve().parent
source = root.parents[1] / 'Cabin/TerminalStudies'
sys.path.insert(0, str(source))
import Studies as a

a.folder = root / 'Preview'
sharp = root / 'Sharp'
for folder in [sharp, a.folder]:
    folder.mkdir(exist_ok=True)
a.family = 'B'
rows = []

def begin(key, w=896, h=504):
    global name
    name = key
    a.start(w, h)

def mask():
    plate = Image.new('RGBA', (a.W,a.H), 'white')
    plate.putalpha(a.im.resize(plate.size, Image.Resampling.LANCZOS))
    plate.save(sharp / (name+'.png'))

def text(x,y,s,h,width,c=a.hot,anchor='c',inverse=False):
    step = min(.94*h,width/len(s))
    left = x - {'l':0,'r':1,'c':.5}[anchor]*step*len(s)
    assert left >= 0 and left+step*len(s) <= a.W and 0 <= y <= a.H-h
    rows.append([name,a.W,a.H,s,x,y,h,width,anchor,round(step,4),int(inverse),c])
    a.text(x,y,s,h,width,c,anchor,inverse)

def finish():
    mask()
    a.export(name)

# Preserve the original cut-corner digits as a sample only.
for i,key in enumerate(['Clock','Reserve','Trip','Zero']):
    a.timer(i)
    digits = a.im.crop((0,130*a.S,1080*a.S,336*a.S))
    begin(key,1080,336)
    text(540,15,'POWER FAILURE IMMINENT' if i<3 else 'EMERGENCY POWER LOST',52,1024,
         a.hot,'c',i>=2)
    text(25,88,'POWER CELLS FAILING' if i<3 else 'POWER CELLS FAILED',32,533,a.main,'l')
    text(1055,84,'SHUTDOWN IN' if i<3 else 'SHUTDOWN',37,465,a.hot,'r')
    mask()
    a.im.paste(digits,(0,130*a.S))
    a.export(name)
begin('Stable',1080,336)
a.glyph('breaker',28,54,228)
text(655,57,'POWER',78,650,a.main)
text(655,165,'STABLE',120,740)
finish()

# The lower band on the bank is an independent climate instrument.
for key,slots in [('Cells','00'),('Cells-A','10'),('Cells-B','01'),('Cells-Stable','11')]:
    begin(key,1024,256)
    text(512,14,'POWER CELLS   DAMAGED' if '0' in slots else 'POWER STABLE',46,965)
    if '0' in slots:
        a.box(592,31,12,12,a.hot)
    text(512,82,'REPLACE POWER CELL' if '0' in slots else 'BOTH CELLS ONLINE',39,960,a.main)
    for j,x in enumerate([110,914]):
        good = slots[j]=='1'
        text(x,169,'AB'[j]+(' OK' if good else ' FAIL'),35,186,a.hot,'c',not good)
    text(512,166,'CLIMATE OFFLINE',36,552,a.main)
    finish()

for key in ['Filter','Filter-Inspect','Filter-Online']:
    begin(key)
    online = key.endswith('Online')
    text(35,32,'O2 FILTER',53,550,a.hot,'l',True)
    text(856,37,'F-03',43,236,a.dim,'r')
    a.glyph('slot' if key.endswith('Inspect') else 'filter',12,134,283)
    text(585,160,'ONLINE' if online else 'OFFLINE',74,536)
    text(585,281,'REFILL READY' if online else 'NO O2 REFILLS',40,552,a.main)
    text(585,393,'CASSETTE FITTED' if online else 'FIT CASSETTE',35,542)
    finish()

for key in ['Fabricator','Fabricator-Ready','Fabricator-Online']:
    begin(key)
    if key.endswith('Online'):
        text(448,62,'FABRICATOR',72,812)
        text(448,206,'ONLINE',88,744,a.hot,'c',True)
        text(448,379,'CRAFTING ENABLED',42,810,a.main)
        finish()
        continue
    text(448,23,'FABRICATOR',51,812)
    text(448,101,'DAMAGED   OFFLINE',44,790,a.hot,'c',True)
    a.box(421,116,13,13,0)
    text(448,180,'REPAIR BY HAND TO ENABLE CRAFTING',32,850,a.main)
    for j,x in enumerate([221,674]):
        a.glyph('ab'[j],x-70,229,140)
    mask()
    for x,count in [(221,2),(674,1)]:
        text(x,384,f'{count if key.endswith("Ready") else 0}/{count}',79,340)
    a.export(key)

for key in ['Vitals','Log']:
    begin(key,1280,720)
    log = key=='Log'
    text(78,46,'LOG 2/2' if log else 'VITALS 1/2',40,480,a.hot,'l',True)
    text(1202,49,'> VITALS 1/2' if log else '> LOG 2/2',33,505,a.main,'r')
    mask()
    if log:
        text(78,182,'BUS LOSS',64,1020,a.hot,'l')
        for j,s in enumerate(['THE CELLS ARE FAILING.','I NEED THE FABRICATOR RUNNING','BEFORE THE POD GOES DARK.']):
            text(80,319+60*j,s,31,1110,a.main,'l')
    else:
        # Use the approved instrument artwork at its native proportions.
        face = Image.open(source/'Instruments/Wrist-Steady.png').convert('RGB')
    a.export(key)
    if not log:
        path = a.folder/'Vitals.png'
        panel = Image.open(path).convert('RGB')
        panel.paste(face.resize((845,507),Image.Resampling.LANCZOS),(217,110))
        panel.save(path)
        low = Image.open(source/'Instruments/Wrist-Low.png').convert('RGB')
        panel.paste(low.resize((845,507),Image.Resampling.LANCZOS),(217,110))
        panel.save(a.folder/'Vitals-Low.png')

# Player UI uses the inventory's 1600 x 900 layout, including the input legend.
from PIL import ImageFont
def sans(size):
    return ImageFont.truetype('arialbd.ttf',size)
basic=[('X','Hold for belt'),('Tab','Inventory'),('Q','Wrist monitor')]
for suffix,labels in [
        ('',basic),('-Scanner',basic+[('LMB','Hold to scan')]),
        ('-Lamp',basic+[('LMB','Toggle flashlight')]),
        ('-Wrist',basic+[('LMB RMB','Flip page')]),
        ('-Inventory',[('LMB','Drag'),('Ctrl LMB','Transfer'),('Alt LMB','Equip'),('RMB','Actions'),('Esc','Cancel')])]:
    im=Image.new('RGBA',(1600,100),(0,0,0,0))
    draw=ImageDraw.Draw(im)
    x=38
    for keys,label in labels:
        for key in keys.split():
            cap=Image.open(root.parents[1]/'Equipment/Inventory/Keys'/(key+'.png')).convert('RGBA')
            if key=='X':
                # Inventory X is a round gamepad button. Use a square keyboard X here.
                cap=Image.new('RGBA',(96,96))
                mark=ImageDraw.Draw(cap)
                mark.rounded_rectangle((3,3,92,92),10,outline='white',width=5)
                font=ImageFont.truetype(str(root.parents[1]/'Carryover/Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf'),48)
                mark.text((48,46),'X',font=font,anchor='mm',fill='white')
            cap=cap.resize((round(30*cap.width/cap.height),30),Image.Resampling.LANCZOS)
            im.alpha_composite(cap,(x,34))
            x+=cap.width+6
        draw.text((x,49),label,font=sans(19),anchor='lm',fill='#c3cdd2')
        x+=round(draw.textlength(label,font=sans(19)))+38
    assert x<1360
    im.save(a.folder/('Controls'+suffix+'.png'))

# Reuse the hatch offer geometry at twice its design size for inspection.
plex=str(root.parents[1]/'Carryover/Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf')
green='#65f477'
for key,result in [('Belt-Empty','Belt empty'),('Cell-Short','MISSING POWER CELLS'),('Cell-Ready','POWER CELL INSTALLED'),
                   ('Cell-B','POWER STABLE'),('Cell-Craft',''),('Service-Short','MISSING MATERIALS'),
                   ('Service-Ready','FABRICATOR ONLINE')]:
    im=Image.new('RGBA',(800,320))
    draw=ImageDraw.Draw(im)
    for sx in (-1,1):
        for sy in (-1,1):
            pts=[(400+sx*x*2,84+sy*y*2) for x,y in [(11,4),(11,8),(8,11),(4,11)]]
            draw.line(pts,'#021005',7)
            draw.line(pts,green,3)
    draw.ellipse((397,81,403,87),'#88ff96')
    failure=key.endswith('Short') or key=='Belt-Empty'
    if not result or (failure and key!='Belt-Empty'):
        draw.rounded_rectangle((291,150,339,198),7,fill='#021005',outline=green,width=3)
        draw.text((315,173),'E',font=ImageFont.truetype(plex,32),anchor='mm',fill='#88ff96')
        draw.text((359,174),'INTERACT',font=ImageFont.truetype(plex,32),anchor='lm',fill=green,stroke_width=3,stroke_fill='#021005')
    if result:
        # Existing belt refusal at (650,520) on 1600 x 900. This crop is 2x.
        draw.rectangle((100,224,699,287),fill=(39,39,39,179))
        draw.text((400,256),result,font=sans(36),anchor='mm',fill='#ffad9b' if failure else '#95edb8')
    im.save(a.folder/(key+'.png'))

with (root/'Fields.csv').open('w',newline='') as f:
    writer = csv.writer(f)
    writer.writerow('Face Width Height Text AnchorX Top CapHeight WidthLimit Align Advance Inverse Ink'.split())
    writer.writerows(rows)
chars = {chr(int(r['Codepoint'])) for r in csv.DictReader((source/'Delivery/Type/Metrics.csv').open()) if r['Face']=='Panel'}
assert not set(''.join(row[3] for row in rows))-chars

# Chipped enamel and split metal. 2 px/mm. Preserve the 576 x 324 mm aperture.
rng = random.Random(704)
size = (1444,816)
damage = Image.new('RGBA',size)
d = ImageDraw.Draw(damage)
routes = [
 [(8,102),(55,126),(90,202),(130,190),(150,233)],
 [(90,202),(57,261),(72,340),(22,406),(32,469),(0,506)],
 [(57,261),(18,277),(4,321)],[(72,340),(138,374)],
 [(90,202),(108,111),(223,34),(348,54),(421,0)],
 [(223,34),(196,0)],[(348,54),(512,92)],
 [(1443,374),(1397,455),(1341,449),(1296,508)],
 [(1397,455),(1417,514),(1376,606),(1401,705),(1350,805)],
 [(1376,606),(1317,577)],[(1401,705),(1443,724)],
 [(1350,805),(1268,766),(1173,744),(1057,799),(964,777),(873,816)],
 [(1173,744),(1156,815)]]
def fracture(p,q):
    x,y=p
    u,v=q
    if abs(u-x)+abs(v-y)<14:
        return [p]
    return_path=((u+x)/2+rng.uniform(-5,5),(v+y)/2+rng.uniform(-5,5))
    return fracture(p,return_path)+fracture(return_path,q)

for i,route in enumerate(routes):
    points = sum([fracture(p,q) for p,q in zip(route,route[1:])],[])+route[-1:]
    w = 12 if i in [0,1,4,7,8,11] else 5
    for x,y in points:
        for _ in range(5):
            u,v=x+rng.gauss(0,w*1.2),y+rng.gauss(0,w*1.2)
            r=rng.uniform(1,w*.75)
            d.polygon([(u,v),(u+r,v-r),(u+r*1.6,v+r*.4),(u,v+r)],rng.choice(['#c6b991','#865035','#252322','#44372d']))
    for offset,width,col in [(3,w+7,'#c9ba97'),(-3,w+5,'#553626'),(0,w,'#090f10')]:
        d.line([(x+offset,y+offset) for x,y in points],col,width,joint='curve')
d.rectangle((146,84,1297,731),fill=(0,0,0,0))
damage.save(root/'Damage.png')
for key,path in [('Cabin','Cabin/Revision3/Pod/Wake.jpg'),('Inventory','Equipment/Inventory/Packed.png')]:
    context = Image.open(root.parents[1]/path).convert('RGB')
    context.thumbnail((1600,900),Image.Resampling.LANCZOS)
    context.save(root/(key+'.webp'),quality=92)
print(len(rows),'fields validated')
