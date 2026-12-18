from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
from random import Random
root=Path(__file__).resolve().parent
font=root/'../../Carryover/Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf'
r=Random(71)
sheet=Image.new('RGB',(1024,1024))
for i,line in enumerate(('SUPPLIES','FABRICATOR','A','B','PULL   ↓','INSPECT','HV  /  ISOLATE','LOCK  •  RELEASE')):
    tile=Image.new('RGB',(1024,128),(28,36,39))
    d=ImageDraw.Draw(tile)
    f=ImageFont.truetype(str(font),115 if i<4 else 90)
    d.text((512,58),line,font=f,anchor='mm',fill=(239,182,69) if i>=4 else (223,221,196),stroke_width=3)
    for j in range(560):
        x,y=r.randrange(1024),r.randrange(128)
        d.line((x,y,x+r.randrange(-15,15),y+r.randrange(-5,5)),fill=(36,40,41),width=r.randrange(1,4))
    for j in range(95):
        x,y=r.randrange(1024),r.randrange(128)
        d.line((x,y,x+r.randrange(-18,18),y+2),fill=(99,101,100))
    sheet.paste(tile,(0,i*128))
sheet.save(root/'Stencils.png')
