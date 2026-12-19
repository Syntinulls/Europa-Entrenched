"""Tileable inclusion masks. Units are texels per 1.4 m of glacier ice."""
import math,random
from PIL import Image,ImageDraw,ImageChops
from pathlib import Path
out=Path(__file__).parent/'Route'
n=2048
rng=random.Random(420)
u=rng.uniform
img=Image.new('L',(3*n,3*n))
d=ImageDraw.Draw(img)
def fracture(x,y,a,length,width,depth):
    bend=u(-.28,.28)
    while length>0:
        a+=u(-.19,.19)+bend*.13
        step=u(9,35)
        xx,yy=x+step*math.cos(a),y+step*math.sin(a)
        mid=((xx+x)*.5+u(-1.8,1.8),(yy+y)*.5+u(-1.8,1.8))
        d.line([(x,y),mid,(xx,yy)],rng.randint(105,245),max(1,round(width)))
        if depth and u(0,1)<.11:
            fracture(xx,yy,a+rng.choice([-1,1])*u(.41,1.28),length*u(.17,.47),width*.54,depth-1)
        x,y=xx,yy
        width*=.971
        length-=step
def tile():
    result=Image.new('L',(n,n))
    for x in range(3):
        for y in range(3):
            result=ImageChops.lighter(result,img.crop((x*n,y*n,x*n+n,y*n+n)))
    return result
for j in range(70):
    fracture(u(n,2*n),u(n,2*n),u(0,math.tau),u(140,990),u(.8,3.5),3)
cracks=tile()
img.paste(0,(0,0,3*n,3*n))
for j in range(400):
    x,y=u(n,2*n),u(n,2*n)
    for k in range(rng.randint(4,38)):
        a=x+rng.gauss(0,39)
        b=y+.14*(a-x)+rng.gauss(0,8)
        w=1+u(0,1)**6*6
        h=w*u(.52,1)
        d.ellipse((a-w,b-h,a+w,b+h),rng.randint(52,98),rng.randint(120,190))
        d.arc((a-w,b-h,a+w,b+h),190,290,255,1)
bubbles=tile()
Image.merge('RGB',(cracks,bubbles,Image.new('L',(n,n)))).save(out/'Inclusions.png')
