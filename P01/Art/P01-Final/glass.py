"""Render the inner lip, compressed seal and faint scratches of the starter mask."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter
import random,math
here=Path(__file__).resolve().parent
out=here/'Glass'
out.mkdir(exist_ok=True)
W,H=2560,1440
im=Image.new('RGBA',(W,H))
d=ImageDraw.Draw(im)
# Recessed upper guide and short side channels for the sliding HUD glass.
# Keep the middle of the brow clear for the acoustic bearing.
for side in (0,1):
    def mirror(points):
        return [(W-x if side else x,y) for x,y in points]
    d.polygon(mirror([(98,0),(842,0),(799,32),(224,40),(159,61)]),fill='#090e12')
    d.line(mirror([(143,19),(211,32),(792,26),(824,5)]),fill='#35424a',width=4)
    d.line(mirror([(213,21),(790,15)]),fill='#16232a',width=5)
    for x in [257,743]:
        d.line(mirror([(x,9),(x+24,9)]),fill='#72532c',width=5)
    for cy in [334,929]:
        d.polygon(mirror([(3,cy),(36,cy+26),(36,cy+154),(3,cy+183)]),fill='#0d1317')
        d.line(mirror([(8,cy+7),(32,cy+29),(32,cy+152),(8,cy+175)]),fill='#43545a',width=3)
        d.line(mirror([(19,cy+35),(19,cy+146)]),fill='#020609',width=9)
        d.line(mirror([(20,cy+36),(20,cy+72)]),fill='#826133',width=4)
def lip(inset,r,col):
    d.rounded_rectangle((inset,inset,W-inset-1,H-inset-1),radius=r,fill=col)
lip(-5,226,'#090e13')
for i,c in enumerate(['#182025','#0d1217','#161b20','#252b2e','#44515a','#181e24','#0e1319','#242c30','#192126','#0d1519','#26333a','#51636c','#1e2930','#0d151a','#131b20','#0c1419']):
    lip((i-3)*2,236-i*2,c)
lip(26,203,(0,0,0,0))
rim=im.filter(ImageFilter.GaussianBlur(22))
im=Image.alpha_composite(rim,im)
d=ImageDraw.Draw(im)
for x in (42,W-42):
    for y in (42,H-42):
        for r,c in [(26,'#01070a'),(23,'#364349'),(21,'#111820'),(18,'#28323a')]:
            d.ellipse((x-r,y-r,x+r,y+r),fill=c)
        for sign in (-1,1):
            d.line((x-10,y-sign*10,x+10,y+sign*10),fill='#090e11',width=6)
        d.arc((x-18,y-18,x+18,y+18),191,292,fill='#708188',width=2)
rng=random.Random(807)
scratch=Image.new('RGBA',(W,H))
pen=ImageDraw.Draw(scratch)
for i in range(1050):
    x,y=rng.randrange(W),rng.randrange(H)
    dist=min(x,W-x,y,H-y)
    if dist>185 or rng.random()>math.exp(-dist/94):continue
    a=rng.uniform(0,6.28)
    length=rng.expovariate(.037)
    pen.line((x,y,x+math.sin(a)*length,y+math.cos(a)*length),fill=(152,192,211,rng.randrange(8,59)),width=rng.choice([1,1,2]))
scratch=scratch.filter(ImageFilter.GaussianBlur(.55))
scratch.save(out/'Scuffs.png')
im.save(out/'Seal.png')
for base,name in [('Return','Lit'),('Dark','Unlit')]:
    water=Image.open(here/'Ice'/(base+'.png')).convert('RGBA').resize((W,H))
    if base=='Return':
        Image.alpha_composite(water,scratch).convert('RGB').resize((1600,900)).save(out/'ThroughGlass.jpg',quality=96)
    Image.alpha_composite(Image.alpha_composite(water,scratch),im).convert('RGB').resize((1600,900)).save(out/(name+'.jpg'),quality=94)
