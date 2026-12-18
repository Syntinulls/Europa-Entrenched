"""Painted wayfinding plate, original texture."""
from PIL import Image,ImageDraw,ImageFont
import random
from pathlib import Path
p=Path(__file__).resolve().parent
im=Image.new('RGB',(1024,400),'#efb74c')
d=ImageDraw.Draw(im)
black='#1c201f'
d.rounded_rectangle((9,9,1014,390),20,outline=black,width=10)
d.rounded_rectangle((30,30,369,369),12,fill=black)
d.arc((106,75,288,256),180,360,fill='#efb74c',width=49)
d.rectangle((240,156,288,302),fill='#efb74c')
d.rectangle((106,158,154,217),fill='#efb74c')
d.polygon(((46,203),(214,203),(130,312)),fill='#efb74c')
for t,y,w in [('SUPPLIES',38,565),('AFT',191,530)]:
    f=ImageFont.truetype(str(p.parents[1]/'Carryover/Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf'),190)
    m=Image.new('L',(1100,290))
    ImageDraw.Draw(m).text((16,0),t,255,font=f,stroke_width=6,stroke_fill=255)
    m=m.crop(m.getbbox()).resize((w,126 if y==38 else 159))
    im.paste(black,(396,y,396+w,y+m.height),m)
r=random.Random(707)
for i in range(5500):
 x,y=r.randrange(1024),r.randrange(400)
 if i<2500:y=r.choice([0,399])+int(r.gauss(0,10))
 c=r.choice(['#645e4d','#928a78','#343936','#c5b394'])
 d.line((x,y,x+r.randrange(1,8 if i%45 else 70),y+r.randrange(-3,4)),c,r.choice([1,1,1,2,4]))
im.save(p/'Supplies.png')
