"""Fabrication R2. Render Parts.py in Blender first. Run with Python and Pillow."""
from PIL import Image, ImageDraw, ImageFont
from pathlib import Path
from math import sin, pi, exp
import random, wave, array, hashlib
root=Path(__file__).parent
font=ImageFont.truetype(str(root.parent/'Carryover/Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf'),28)
rng=random.Random(52)
files=[]
ink='#0c1519'
sea='#8be2ca'
amber='#f2b14c'
def panel(x,y,w,h,c,r=12):
    d.rounded_rectangle((x,y,x+w,y+h),r,c,ink,4)
    d.line((x+r,y+5,x+w-r,y+5),'#dae6dc',2)
    d.line((x+r,y+h-6,x+w-r,y+h-6),ink,5)
def bolt(x,y):
    d.ellipse((x-10,y-10,x+10,y+10),'#859396',ink,3)
    d.line((x-5,y+4,x+5,y-4),ink,4)
def bed(x,y,w,h):
    panel(x,y,w,h,'#54656b',22)
    panel(x+14,y+14,w-28,h-28,'#202f36')
    for i in range(x+34,x+w-30,16):
        d.line((i,y+31,i,y+h-31),ink,7)
    for i in [x+23,x+w-23]:
        for j in [y+23,y+h-23]:bolt(i,j)
for name,w,h in [('Tray',960,320),('Lever',192,320),('Medium',320,320),('Cassette',640,320),('Socket',640,320)]:
    if name in ('Medium','Cassette'):
        path=root/(name+'.png')
        with Image.open(path) as item:
            assert item.mode=='RGBA' and item.size==(w,h)
        files.append(path)
        # Preserve R1 socket grain and audio noise after removing the two illustrations.
        for _ in range(53129 if name=='Medium' else 116105):
            rng.gauss(0,4)
        continue
    im=Image.new('RGBA',(w,h))
    d=ImageDraw.Draw(im)
    if name=='Tray':
        bed(6,6,948,308)
        for i in [66,500]:
            panel(i,46,394,228,'#132026')
            for j in range(8):d.line((i+38+j*45,258,i+38+j*45,244),amber,5)
    elif name=='Lever':
        panel(58,22,76,268,'#89989b')
        panel(12,26,168,88,amber)
        for i in range(36,160,16):d.line((i,46,i-8,90),ink,6)
        d.ellipse((30,174,162,306),'#38494e',ink,6)
        d.ellipse((54,198,138,282),'#a0aba9',ink,5)
        bolt(96,240)
    else:
        bed(4,4,632,312)
        outline=[(54,48),(492,48),(542,98),(542,118),(592,118),(592,202),(542,202),(542,272),(54,272)]
        d.polygon(outline,ink,sea,6)
        for y in (130,156,182):d.rectangle((548,y,584,y+9),'#637477')
        d.text((296,160),'O2   /   EMPTY',sea,font,anchor='mm')
    for y in range(h):
        for x in range(w):
            *p,a=im.getpixel((x,y))
            if a:
                v=int(rng.gauss(0,4)+8*sin(6*y/h))
                im.putpixel((x,y),tuple(max(0,min(255,c+v)) for c in p)+(255,))
    path=root/(name+'.png')
    im.save(path)
    files.append(path)

from Mechanics import render
render()
