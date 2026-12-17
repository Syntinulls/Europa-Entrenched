"""Original P01 painted, woven, and plated surfaces. Generates fresh PBR maps."""
from pathlib import Path
import sys
from PIL import Image,ImageDraw,ImageFont
try: import numpy as np
except ImportError:
    sys.path.append(r'C:\Workspaces\Blender\blender-5.2.5-windows-x64\5.2\python\lib\site-packages')
    import numpy as np
art=Path(__file__).resolve().parents[1]
out=art/'Wear-v02'/'Maps'
out.mkdir(parents=True,exist_ok=True)
def sat(x):return np.clip(x,0,1)
def noise(w,h=None):
    a=rng.standard_normal((h or w,w),dtype='f')
    return np.asarray(Image.fromarray(a).resize((N,N),Image.Resampling.BICUBIC))
def write(tag,v):
    Image.fromarray(np.clip(v,0,255).astype('uint8')).save(out/(name+'-'+tag+'.png'),compress_level=2)
for idx,(name,tint,rough,metal) in enumerate([
    ('ochre',[176,109,28],.53,.09),('titanium',[113,111,103],.5,.76),
    ('dark_alloy',[66,70,73],.58,.68),('ink',[41,45,48],.57,.38),
    ('rubber',[31,33,34],.76,.01),('weave',[44,43,41],.8,.0),
    ('tread',[62,63,61],.62,.56),('tag',[31,33,32],.47,.44)]):
    N=1024 if name in ('ochre','weave','tread') else 512
    rng=np.random.default_rng(165+idx)
    y,x=np.mgrid[:N,:N].astype('f')/N
    e=np.minimum(np.minimum(x,1-x),np.minimum(y,1-y))
    edge=np.exp(-e*39)
    grit=noise(N)
    cloud=noise(7)*.5+noise(26)*.28+noise(80)*.25
    scab=noise(22)*.37+noise(63)*.43+noise(192)*.39+grit*.24
    cuts=Image.new('L',(N,N))
    d=ImageDraw.Draw(cuts)
    for _ in range(105):
        a=rng.uniform(0,np.pi)
        u,v=rng.random(2)*N
        length=N*rng.uniform(.004,.08)
        for q in range(rng.integers(1,4)):
            d.line((u,v,u+np.cos(a)*length,v+np.sin(a)*length),int(rng.uniform(70,245)),width=1)
            v+=rng.uniform(1,4)
    scratch=sat(np.asarray(cuts)/255.+.12*grit-.12)
    contact=sat((scab+.36*cloud+edge*(2.8 if name=='ochre' else 2.15)-(1.21 if name=='ochre' else 1.44))*5)
    stain=sat(.16-.31*cloud+.10*noise(150,16)+.08*grit)
    paint=np.array(tint)*(1+.145*cloud+.052*grit-.48*stain)[:,:,None]
    paint+=stain[:,:,None]*[23,12,3]
    flake=sat(contact+scratch*.88)
    height=grit*.035+.07*cloud-.41*contact-.28*scratch
    if name=='tread':
        ribs=np.maximum(np.cos((x+y)*np.pi*30),np.cos((x-y)*np.pi*30))
        tread=sat((ribs-.56)*4)
        path=np.exp(-((x-.5)*3.3)**2)
        height+=.62*tread
        paint+=(tread*(12+21*path)+8*path)[:,:,None]
        rough=rough-.16*tread*path
    if name in ('weave','rubber'):
        flake*=.14
        height*=.56
        if name=='weave':
            twill=np.sin(2*np.pi*104*(x+y))*np.cos(2*np.pi*76*(x-y))
            height+=.125*twill
            paint+=(twill*12)[:,:,None]
        paint+=np.maximum(0,grit*5)[:,:,None]
    under=np.where((scab+edge*.3>1.13)[:,:,None],[105,102,96],[46,41,36]) if name=='ochre' else np.array([137,134,124])
    paint=paint*(1-flake[:,:,None])+under*flake[:,:,None]
    r=sat(rough+stain*.18+.06*grit+.07*cloud-.19*flake)
    m=sat(metal+(1-metal)*flake*.79-stain*.14)
    if name=='tag':
        plaque=Image.new('L',(N,N))
        pen=ImageDraw.Draw(plaque)
        pen.rounded_rectangle((14,14,497,497),20,outline=255,width=5)
        for line,top,size in [('ER / 07',30,104),('SUBSEA',160,113),('LOT 03',330,82)]:
            pen.text((256,top),line,fill=255,font=ImageFont.truetype(str(art/'Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf'),size),anchor='mt')
        for j in range(23):pen.rectangle((46+18*j,424,51+18*j+j%6,459),fill=230)
        mask=sat(np.asarray(plaque)/255.-.7*flake-.26*stain)
        paint=paint*(1-mask[:,:,None])+mask[:,:,None]*[204,192,157]
    write('Color',paint)
    write('ORM',255*np.stack([1-.28*stain,r,m],axis=2))
    gy,gx=np.gradient(height)
    normal=np.stack([-gx,gy,np.ones_like(gx)*.67],axis=2)
    write('Normal',127.5*(1+normal/np.linalg.norm(normal,axis=2,keepdims=True)))
    print(name,round(100*float(flake.mean()),1))
