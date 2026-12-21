"""Compose approved cabin art and instrument references for Step 06."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
here=Path(__file__).resolve().parent
root=here.parents[1]
report=root/'Reports/Step-06'
def art(name):
    return Image.open(root/'Art/Fabrication'/(name+'.png')).convert('RGBA')
def font(size):
    return ImageFont.truetype(str(root/'Art/Carryover/Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf'),size)
base=art('Socket')
cart=art('Cassette').resize((578,289))
def housing(k):
    im=base.copy()
    d=ImageDraw.Draw(im)
    d.rectangle((140,119,480,195),'#0c191b')
    im.alpha_composite(cart,(int(31-190*(1-k)),15))
    for i in range(5):
        d.rounded_rectangle((213+i*42,286,244+i*42,295),3,'#81ffdc' if i<round(5*k) else '#253331')
    return im
housing(1).save(here/'Installed.png')
green='#98ff91'
def panel(state,level,tag,progress,stored=120):
    im=Image.new('RGB',(640,320),'#00240b')
    d=ImageDraw.Draw(im)
    d.rectangle((22,18,246,69),green)
    d.text((34,41),'O2 FILTER',font=font(36),fill='#00240b',anchor='lm')
    d.text((615,41),tag,font=font(34),fill=green,anchor='rm')
    d.text((21,142),state,font=font(74),fill=green,anchor='lm')
    if stored is not None: d.text((345,224),f'POD {stored} L',font=font(36),fill=green,anchor='lm')
    d.text((24,224),level,font=font(36 if stored is not None else 48),fill=green,anchor='lm')
    for i in range(20):
        d.rectangle((24+30*i,270,48+30*i,292),green if i<round(20*progress) else '#145226')
    return im
def wall(stock,tag):
    return panel('RESERVE',f'{stock} / 1000 L',tag,stock/1000,None)
states=[('Low',100,'LOW 20%'),('Reserve',0,'EMPTY'),('Charge',120,'100%'),('Ready',1000,'92%')]
for key,*args in states:
    wall(*args).save(here/(key+'.png'))
frames=[]
for i in range(41):
    k=min(1,i/25)
    im=Image.new('RGB',(640,656),'#101c21')
    im.paste(panel('FITTING' if i<40 else 'ONLINE','040 / 200 L','LOCK' if i<40 else '100%',i/40 if i<40 else .2))
    h=housing(k*k*(3-2*k))
    im.paste(h,(0,336),h)
    frames.append(im)
frames[0].save(report/'Seat.webp',save_all=True,append_images=frames[1:],duration=[50]*40+[1400],loop=0,quality=90)
def view(name):
    return Image.open(root/f'Verification/Step-02/Views/{name}.webp').convert('RGB').resize((1600,900))
wrist=view('Wrist-low').crop((0,290,1250,775))
for key in ['Reserve','Charge']:
    scene=view('Filter-asked').crop((360,240,1240,900))
    scene.paste(Image.open(here/(key+'.png')).resize((414,201)),(233,122))
    h=housing(1).resize((321,161))
    scene.paste(h,(287,423),h)
    # Same 40 L wrist reading on either side of the latch.
    if key=='Reserve':
        scene.paste(wall(0,'EMPTY').resize((414,201)),(233,122))
    page=Image.new('RGB',(1600,660),'#0a1519')
    page.paste(scene)
    page.paste(wrist.crop((285,0,1005,485)),(880,86))
    d=ImageDraw.Draw(page)
    d.text((921,42),'CONNECTED   /   TANK A',font=font(27),anchor='lm',fill='#a4d8cf')
    d.text((921,612),'CASSETTE   /   EMPTY' if key=='Reserve' else 'FLOW START   /   +4 L/s',font=font(27),anchor='lm',fill='#a4d8cf')
    page.save(report/(key+'.webp'),quality=95)
    if key=='Charge':page.resize((800,330)).save(report/'Compare.png')
