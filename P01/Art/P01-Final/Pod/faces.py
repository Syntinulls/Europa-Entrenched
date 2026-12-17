"""Print and phosphor artwork for the return pod. Raster artwork only."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont,ImageFilter,ImageChops
from random import Random
out=Path(__file__).resolve().parent
r=Random(102)
def font(h):
    return ImageFont.truetype(str(out.parents[1]/'Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf'),h)
sea='#65f477'
fault='#90ff9d'
muted='#40ad50'
def surface(w,h):
    global im,d
    im=Image.new('RGB',(w,h),'#031706')
    d=ImageDraw.Draw(im)
def txt(x,y,s,h,c=sea):
    d.text((x,y),s,font=font(h),fill=c,anchor='lm')
def finish(name):
    emission=im.getchannel('G').point(lambda v:max(0,v-28))
    ink=im
    for radius,gain in [(3,.75),(12,.47)]:
        light=emission.filter(ImageFilter.GaussianBlur(radius))
        halo=Image.merge('RGB',tuple(light.point(lambda v:v*gain*k) for k in (.19,1,.26)))
        ink=ImageChops.screen(ink,halo)
    ink=Image.blend(im,ink,.70)
    mask=Image.new('L',ink.size,0)
    pen=ImageDraw.Draw(mask)
    for y in range(0,ink.height,6):
        pen.line((0,y,ink.width,y),fill=153)
        pen.line((0,y+1,ink.width,y+1),fill=82)
    ink.paste('#000800',(0,0,ink.width,ink.height),mask)
    ink.save(out/(name+'.png'))
surface(896,504)
txt(53,70,'TANK FILTER',62)
txt(671,72,'ER / 07',32,muted)
d.line((54,126,842,126),fill=muted,width=3)
d.polygon([(59,295),(129,172),(199,295)],outline=fault,width=8)
d.line((129,215,129,255),fill=fault,width=9)
d.ellipse((123,267,135,279),fill=fault)
txt(240,231,'OFFLINE',108,fault)
txt(56,362,'REFILL UNAVAILABLE',41)
for x in range(57,846,20):d.rectangle((x,439,x+9,451),fill=muted)
finish('Filter')
surface(768,256)
txt(29,61,'LOWER HATCH',55)
d.line((30,115,731,115),fill=muted,width=3)
d.line((589,38,589,91,565,65,589,91,614,65),width=6,fill=sea)
txt(32,179,'EXIT POD',59,fault)
d.rounded_rectangle((532,145,721,216),8,outline=muted,width=3)
txt(555,179,'DECK',40)
finish('Exit')
surface(1024,256)
d.rectangle((0,0,1024,256),fill='#252e32')
d.rectangle((12,12,1011,243),outline='#b3ad93',width=5)
txt(39,121,'ER / 07',164,'#d8d2b9')
d.line((763,28,763,228),fill='#b3ad93',width=5)
for j,s in enumerate(['LIFE','POD','003']):txt(812,60+66*j,s,51,'#d5a04d')
for i in range(3100):
    x,y=r.randrange(1024),r.randrange(256)
    d.line((x,y,x+r.randrange(1,9),y-r.randrange(3)),fill=r.choice(['#252e32','#354345','#344248']),width=r.choice([1,1,2]))
im.save(out/'Plate.png')
