"""Print three cargo silhouettes at 4x before reduction."""
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
from math import sin
from random import Random
d=Path(__file__).resolve().parent
rng=Random(82)
font=next((d.parent/'Carryover').rglob('IBMPlexMono-Medium.ttf'))
def poly(points,c):pen.polygon([(4*x,4*y) for x,y in points],c)
def line(points,c,w=1):pen.line([(4*x,4*y) for x,y in points],c,round(w*4))
def box(a,b,c,e,color):pen.rectangle((4*a,4*b,4*c,4*e),color)
for name in ['Ration','Water','Ice']:
    im=Image.new('RGBA',(512,512))
    pen=ImageDraw.Draw(im)
    if name=='Ice':
        a,b,c,e,f,g,h,i,j,k,l,m=[(7,73),(22,41),(54,23),(95,29),(120,57),(111,89),(68,108),(15,93),(36,67),(79,75),(94,48),(59,43)]
        for pts,t in [([a,b,j],'71aac3'),([b,c,m,j],'c5edf0'),([c,e,l,m],'9cd0df'),([l,e,f],'70b2c9'),([j,m,l,k],'84c1d7'),([k,l,f],'56849e'),([a,j,i],'456887'),([j,k,h,i],'33617c'),([k,f,g,h],'193d58')]:poly(pts,'#'+t)
        for pts in [[a,b,c,e],[b,j,k,l,e],[a,j,m,l,f],[k,h],[c,m,(49,54),(52,61),j],[m,(70,58),(68,65),k]]:
            line(pts,'#d9f7ff',.8)
        for n in range(180):
            x,y=rng.randrange(138,379),rng.randrange(178,354)
            pen.ellipse((x,y,x+3,y+3),'#a2d8e5')
    else:
        wet=name=='Water'
        accent='#68b1cb' if wet else '#d89a53'
        if wet:
            box(74,6,98,22,'#364854')
            box(71,5,101,15,accent)
            for x in range(73,100,3):box(x,6,x+1,14,'#395970')
        poly([(14,17),(110,17),(107,30),(114,110),(108,119),(18,119),(12,104),(18,29)],'#575859')
        for x in range(18,109):
            a=int(95+22*sin(x/7)+9*sin(x/2)+30*sin(x/21))
            box(x,18,x+1,117,(a+12,a+6,a))
        for y in [18,20,22,112,114,116]:
            box(15,y,110,y+1,'#c2baab')
            box(15,y+1,110,y+2,'#373634')
        box(21,31,105,103,'#21282b')
        box(22,32,104,81,accent)
        box(23,33,103,34,'#e2dbc9')
        ink='#242c30'
        if wet:
            poly([(63,38),(76,59),(74,68),(67,74),(59,74),(51,68),(50,59)],ink)
            line([(55,60),(55,65),(61,69)],'#badbe0',2)
        else:
            poly([(42,57),(84,57),(77,70),(69,74),(56,74),(49,70)],ink)
            for x in [54,63,72]:line([(x,53),(x+2,49),(x,44),(x+1,40)],ink,2.6)
        pen.text((252,366),'WATER' if wet else 'RATION',anchor='mm',font=ImageFont.truetype(str(font),58),fill='#eee8dc')
        for n in range(1000):
            x,y=rng.randrange(88,410),rng.randrange(130,403)
            if rng.random()<.45:pen.line((x,y,x+4,y-5),'#bcb1a3',1)
        im=im.rotate(5 if wet else -5,Image.Resampling.BICUBIC)
    im.resize((128,128),Image.Resampling.LANCZOS).save(d/(name+'.png'))
