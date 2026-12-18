"""Offline artwork for the paired instruments and their actual-size reference."""
from PIL import Image, ImageDraw, ImageFont, ImageChops, ImageFilter
import Studies as g
from math import sin,cos,pi
root=g.root
out=root/'Instruments'
out.mkdir(exist_ok=True)
g.folder=out
g.abc=0
g.family='A'
states=[
 ('Steady',0,45,0,''),
 ('Cooling',0,45,-2,''),
 ('Low',1,64,-1,''),
 ('Critical',2,74,-3,'COLD'),
 ('Recovery',0,73,2,'COLD'),
 ('Hot',0,17,3,'HEAT'),
 ('Empty',3,80,0,'COLD')]
def visor(name,i,cap,trend,temp,sharp=False):
 g.start(624,380)
 level=[148,50,20,0][i]
 def arc(share,w,c):
    if not share:return
    a=[(153+234*share*j/120)*pi/180 for j in range(121)]
    g.line([(208+113*cos(t),237+114*sin(t)) for t in a],w,c)
 arc(1,9,62)
 arc(level/200,9,g.hot)
 g.text(208,172,'O2',27,76,g.main,'c')
 g.text(191,219,f'{level:03}',44,131,g.hot,'c')
 g.text(264,237,'L',26,32,g.main)
 g.thermometer(338,108,2,cap,trend)
 if i:
    g.text(208,41,['','O2 LOW','CRITICAL','O2 EMPTY'][i],28,218,g.hot,'c',i>=2)
 if temp:g.text(436,41,temp,28,148,g.hot,'c')
 if sharp:return
 mask=g.im.resize((624,380),Image.Resampling.LANCZOS)
 soft=mask.filter(ImageFilter.GaussianBlur(2))
 spill=mask.filter(ImageFilter.GaussianBlur(6))
 alpha=ImageChops.add(mask,ImageChops.add(soft.point(lambda p:p*.36),spill.point(lambda p:p*.23)))
 raster=Image.new('L',(1,380))
 raster.putdata([int(240+15*cos(j*2*pi/4)) for j in range(380)])
 v=Image.merge('RGBA',tuple(mask.point(lambda p:lo+(hi-lo)*(p/255)**1.5) for lo,hi in [(48,158),(203,255),(91,158)])+(ImageChops.multiply(alpha,raster.resize(mask.size,Image.Resampling.NEAREST)),))
 v.save(out/('Visor-'+name+'.png'))
font=root.parents[1]/'Carryover/Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf'
def sheet():
 im=Image.new('RGB',(1080,1520),'#101819')
 pen=ImageDraw.Draw(im)
 def txt(x,y,t,size=18,c='#d9ded2'):
    pen.text((x,y),t,font=ImageFont.truetype(str(font),size),fill=c)
 txt(33,22,'ER 07   /   PAIRED INSTRUMENTS',28)
 txt(33,69,'720p   /   100% zoom',15,'#acbcb8')
 txt(310,69,'WRIST   /   320 x 192',16,'#edbd7c')
 txt(706,69,'VISOR   /   312 x 190',16,'#edbd7c')
 for j,k in enumerate(range(7)):
    n,i,cap,t,warning=states[k]
    y=107+199*j
    txt(34,y+60,'0'+str(j+1)+'   '+n.upper(),20)
    txt(34,y+96,['Stable','Cooling','Slow cooling','Rapid cooling','Warming while cold','Rapid warming','Stable, cold'][j],16,'#94b8aa')
    im.paste(Image.open(out/('Wrist-'+n+'.png')).resize((320,192),Image.Resampling.LANCZOS),(310,y))
    v=Image.open(out/('Visor-'+n+'.png')).resize((312,190),Image.Resampling.LANCZOS)
    pen.rectangle((706,y,1017,y+189),'#091a22')
    im.paste(v,(706,y),v)
 im.save(out/'Pair.png')
if __name__=='__main__':
 for row in states:
  name,i,cap,trend,warning=row
  g.wrist(i,cap,trend,'Wrist-'+name)
  visor(*row)
 sheet()
 # Studio environment and bearing surrogate for checking glass projection.
 import random
 rng=random.Random(719)
 water=Image.new('RGB',(1280,720))
 for y in range(720):
  for x in range(1280):
     fall=max(0,1-((x-806)/915)**2-((y+105)/865)**2)
     k=fall**2*48+1.2*rng.random()
     water.putpixel((x,y),(int(1+k*.23),int(6+k*.95),int(10+k*1.22)))
 pen=ImageDraw.Draw(water)
 for j in range(900):
  x=rng.randrange(1280)
  y=rng.randrange(720)
  k=rng.random()**5
  color=tuple(int(v+55*k) for v in water.getpixel((x,y)))
  pen.line((x,y,x+int(k*2),y+int(k*1.3)),color)
 water.save(out/'Water.png')
 signal=Image.new('RGBA',(640,96))
 pen=ImageDraw.Draw(signal)
 for j in range(153):
  x=16+j*4
  k=max(0,1-abs(x-458)/75)**3
  amp=int((1.3+6*rng.random()+34*k*rng.random()))
  pen.line((x,48-amp,x,48+amp),fill=(100,230,129,int(95+120*k)),width=2)
 signal.save(out/'Trace.png')
 # Summary plates use the current wrist face.
 summary=Image.new('RGB',(1500,1490),'#101719')
 pen=ImageDraw.Draw(summary)
 def title(x,y,t,size,col='#e8e8da'):
  pen.text((x,y),t,font=ImageFont.truetype(str(font),size),fill=col)
 title(48,32,'ER 07    /    SELECTED TERMINALS',42)
 title(1100,44,'P02   B A C C D A A',26,'#ebba73')
 for key,x,y,w,titlecode in [('B/Clock',48,144,700,'01   B    COUNTDOWN'),('C/Cells',786,144,666,'04   C    POWER BANK'),('A/Filter',48,444,680,'02   A    OXYGEN FILTRATION'),('C/Fabricator',772,444,680,'03   C    FABRICATOR'),('A/Wrist',48,912,600,'06   A    WRIST'),('A/Log',692,912,760,'07   A    PERSONAL LOG'),('D/Hatch',48,1343,360,'05   D    DECK HATCH')]:
  face=Image.open(root/(key+'.png'))
  title(x,y-39,titlecode,23,'#ebba73')
  summary.paste(face.resize((w,round(face.height*w/face.width)),Image.Resampling.LANCZOS),(x,y))
 title(692,1330,'PANEL METER    /    SHARED LETTERING',28)
 title(692,1382,'STEP 02    /    DESIGN REFERENCE',22,'#91b8a5')
 summary.save(root/'Selected.png')
 plates=[Image.open(root/a/(n+'.png')) for n in 'Clock Filter Fabricator Cells Hatch Wrist Log'.split() for a in 'ABCD']
 hh=[round(272*i.height/i.width)+5 for i in plates[::4]]
 grid=Image.new('RGB',(1104,sum(hh)),'#292929')
 for j,i in enumerate(plates):
  grid.paste(i.resize((272,hh[j//4]-5)),(j%4*277,sum(hh[:j//4])))
 grid.save(root/'Sheet.png')
