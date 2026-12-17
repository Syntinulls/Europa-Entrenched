from PIL import Image, ImageChops, ImageDraw, ImageFilter
from math import *
from pathlib import Path
from random import Random
from functools import lru_cache
import re, shutil, subprocess, sys, tempfile
root=Path(__file__).resolve().parent
check=root.parents[2]/'Verification/ImpactWater'
old=root.parents[1]/'Instruments/Runoff-v03/PNG'
def save(im,name):
    path=root/name
    path.parent.mkdir(exist_ok=True,parents=True)
    im.save(path,compress_level=3)
def anim(frames,name,duration):
    frames[0].save(root/(name+'.webp'),save_all=True,append_images=frames[1:],duration=duration,quality=91,loop=0)
def clamp(x):return min(1,max(0,x))
@lru_cache(None)
def bubble(v):
    n=256
    m=Image.new('RGBA',(n,n))
    normal=Image.new('RGB',(n,n),(128,128,255))
    def radius(a):return 1+.046*sin(3*a+v)+.025*sin(5*a-v)+.023*cos(2*a+2*v)
    for j in range(n):
        for i in range(n):
            x,y=(i-127.5)/112,(j-127.5)/112
            a=atan2(y,x)
            r=hypot(x,y)/radius(a)
            if r>=1:continue
            b=a-atan((radius(a+.01)-radius(a-.01))*50)*r
            u,w,z=r*cos(b),r*sin(b),sqrt(1-r*r)
            normal.putpixel((i,j),tuple(round(127.5*(k+1)) for k in (u,w,z)))
            rim=exp(-((r-.936)/.042)**2)
            shine=max(0,-.32*u-.74*w+.591*z)**90
            caustic=exp(-((r-.72-.054*cos(4*a+v))/.055)**2)*max(0,w)**3
            light=clamp(.1+.29*r**4+.48*rim+shine+1.4*caustic-.22*w)
            alpha=clamp(.065+.18*r**3+.48*rim+shine+1.7*caustic+.13*max(-w,0))
            m.putpixel((i,j),(int(35+220*light),int(79+176*light),int(90+165*light),int(255*alpha)))
    return m,normal
@lru_cache(2000)
def sprite(v,w,h):
    im,n=bubble(v)
    return im.resize((w,h),Image.Resampling.LANCZOS),n.resize((w,h))
def put(im,x,y,r,v,ratio=1,normal=None):
    w,h=max(3,round(2*r)),max(3,round(2*r*ratio))
    p=(round(x-w/2),round(y-h/2))
    b,n=sprite(v,w,h)
    im.alpha_composite(b,p)
    if normal is not None:normal.paste(n,p,b.getchannel('A').point(lambda a:min(255,24*a)))
def plumes():
    for k in range(4):
        im=Image.new('RGBA',(256,256))
        norm=Image.new('RGB',im.size,(128,128,255))
        put(im,128,128,128,k,[1,.74,.89,.61][k],norm)
        save(im,f'Plume/Single-{k}.png')
        save(norm,f'Plume/Single-{k}-N.png')
    frames=[Image.new('RGBA',(768,256),'#03101a') for i in range(64)]
    for k in range(3):
        rng=Random(83+k)
        seeds=sorted([(rng.uniform(2,4)+rng.random()**6*[19,29,10][k],rng.uniform(-1,1),rng.uniform(-1,1),rng.random()*tau,i%4) for i in range([70,37,144][k])])
        atlas=Image.new('RGBA',(2048,2048))
        normals=Image.new('RGB',atlas.size,(128,128,255))
        for i in range(64):
            im=Image.new('RGBA',(256,256))
            n=Image.new('RGB',im.size,(128,128,255))
            t=i/63
            for r,x,y,a,v in seeds:
                size=r*(.7+.3*t)
                cx=128+x*(28+38*t)+13*sin(t*5+a)+k*10*y
                cy=155+y*(43+16*t)-42*t-r*.78*t+5*sin(a+t*6)
                put(im,cx,cy,size,v,.88+.13*cos(a+t*11),n)
            assert min(*im.getbbox()[:2],256-im.getbbox()[2],256-im.getbbox()[3])>=2
            p=(256*(i%8),256*(i//8))
            atlas.paste(im,p)
            normals.paste(n,p)
            frames[i].alpha_composite(im,(256*k,0))
        save(atlas,f'Plume/Cluster-{k}.png')
        save(normals,f'Plume/Cluster-{k}-N.png')
    frames[32].save(check/'Clusters.png')
    anim(frames,'Plumes',14)
if 'plume' in sys.argv:plumes()
W,H=2560,1440
def blank():return Image.new('RGBA',(W,H))
def aeration():
    # Backlit pockets in the moving body of the water, behind the near bubbles.
    rng=Random(663)
    field=Image.new('RGBA',(1280,1500),'#03141d')
    for j in range(410):
        x,y=rng.uniform(-20,1300),rng.uniform(-20,1520)
        d=rng.uniform(18,70)
        for k in range(23):
            put(field,x+rng.gauss(0,d),y+rng.gauss(0,d*.7),rng.uniform(2,9),k%4,.83)
    field=field.filter(ImageFilter.GaussianBlur(2.25))
    return Image.blend(Image.new('RGBA',field.size,'#02151f'),field,.51)

def turbulence(width,height,freq,octaves,seed,pad):
    """Red channel of the W3C feTurbulence fractalNoise reference, sampled half a pixel past center as Chrome does.

    Same Park-Miller generator and lattice as the browser, so the field matches Drain.html."""
    def rand(s):
        s=16807*(s%127773)-2836*(s//127773)
        return s if s>0 else s+2147483647
    lattice=list(range(256))
    grad=[]
    for channel in range(4):
        for k in range(256):
            g=(0,0)
            while g==(0,0):
                seed=rand(seed)
                gx=(seed%512-256)/256
                seed=rand(seed)
                g=(gx,(seed%512-256)/256)
            if channel==0:grad.append((g[0]/hypot(*g),g[1]/hypot(*g)))
    for k in range(255,0,-1):
        seed=rand(seed)
        j=seed%256
        lattice[k],lattice[j]=lattice[j],lattice[k]
    def cells(n,f):
        out=[]
        for k in range(-pad,n+pad):
            t=(k+1)*f+4096
            r=t-int(t)
            out.append((int(t)&255,r,r*r*(3-2*r)))
        return out
    rows=[[.5]*(width+2*pad) for y in range(height+2*pad)]
    for o in range(octaves):
        columns=cells(width,freq[0]*2**o)
        for row,(b,ry,sy) in zip(rows,cells(height,freq[1]*2**o)):
            last=None
            for x,(a,rx,sx) in enumerate(columns):
                if a!=last:
                    last=a
                    i,j=lattice[a],lattice[(a+1)&255]
                    (ax,ay),(bx,by),(cx,cy),(dx,dy)=[grad[lattice[(p+q)&255]] for q in (b,(b+1)&255) for p in (i,j)]
                    ux,vx=ax+sy*(cx-ax),bx+sy*(dx-bx)
                    uy=ry*ay+sy*((ry-1)*cy-ry*ay)
                    vy=ry*by+sy*((ry-1)*dy-ry*by)-vx
                u=rx*ux+uy
                row[x]+=(u+sx*(rx*vx+vy-u))/2**(o+1)
    return rows
@lru_cache(None)
def wetness():
    """The fixed noise field N of Drain.html over the whole glass, blurred by 1.4 at 1280 x 720."""
    pad=8
    rows=turbulence(1280,720,(.009,.0065),4,37,pad)
    k=[exp(-(d/1.4)**2/2) for d in range(6)]
    k=[v/(2*sum(k)-1) for v in k]
    def blur(rows):
        out=[]
        for y in range(len(rows)):
            near=[rows[min(len(rows)-1,max(0,y+d))] for d in range(-5,6)]
            out.append([k[0]*f+k[1]*(e+g)+k[2]*(d+h)+k[3]*(c+i)+k[4]*(b+j)+k[5]*(a+l) for a,b,c,d,e,f,g,h,i,j,l in zip(*near)])
        return out
    rows=blur(list(zip(*blur(rows))))
    field=Image.new('F',(1280+2*pad,720+2*pad))
    field.putdata([v for row in zip(*rows) for v in row])
    # Noise past the border keeps the outer pixels as wet as the rest.
    return field.resize((W,H),Image.Resampling.BICUBIC,(pad,pad,1280+pad,720+pad))
def patches(sheet,offset):
    """Reveal the sheet where 22 N + offset is positive. Only alpha changes."""
    mask=wetness().point(lambda n:n*(22*255)+(offset*255+.5)).convert('L')
    sheet.putalpha(ImageChops.multiply(sheet.getchannel('A'),mask))
    return sheet
@lru_cache(None)
def droplet(v,w,h,plain=False):
    """A clinging water drop, w x h pixels. Narrow shoulder, heavy lower belly, light only where a drop has it."""
    rng=Random(409+v)
    # Each side has its own outline, so one shoulder hangs straighter than the other.
    sides=[(rng.uniform(.40,.56),rng.uniform(4,7)),(rng.uniform(.60,.82),rng.uniform(2.8,5))]
    sides[0]+=(rng.uniform(.80,.96),)
    sides[1]+=(1.04,)
    if v%3==1:sides.reverse()
    lean,sag=rng.uniform(-.2,.2),rng.uniform(-.09,.09)
    dent,at=rng.uniform(.02,.07),rng.uniform(.3,.5)
    lit=rng.uniform(-.56,-.40)
    ss=5
    def bump(x,c,d):return exp(-((x-c)/d)**2)
    def ramp(x,a,b):
        x=clamp((x-a)/(b-a))
        return x*x*(3-2*x)
    def outline(s,side):
        t,b,scale=sides[side]
        return scale*(s**t*sqrt(1-s**b)-dent*bump(s,at+.2*side,.13))
    def middle(s):return lean*(.5-s)+sag*sin(pi*s*1.35)
    edges=[(middle(k/100)-outline(k/100,0),middle(k/100)+outline(k/100,1)) for k in range(1,100)]
    left,right=min(e[0] for e in edges),max(e[1] for e in edges)
    out=Image.new('RGBa',(w*ss,h*ss))
    px=out.load()
    for j in range(h*ss):
        s=(j+.5)/(h*ss)
        for i in range(w*ss):
            x=left+(right-left)*(i+.5)/(w*ss)-middle(s)
            reach=outline(s,x>0)
            if abs(x)>=reach:continue
            u=x/reach
            # Distance in from the edge: the belly closes round the bottom, the neck stays thin.
            rim=1-sqrt(1-u*u)
            low=ramp(s,.34,.93)
            foot=ramp(s+.10*u*u,.80,1.02)
            color=[0,0,0]
            alpha=0
            for c,a in (
                ((74,104,117),.16+.12*(1-low)),                                             # film of water
                ((9,22,29),clamp(.14*low+.80*rim*(.22+.78*low)+.84*foot)),                  # refracted lower edge
                ((168,193,201),.26*(1-low)*bump(u,.66,.22)*ramp(s,.10,.3)),                 # thin far side of the neck
                ((222,187,143),.62*bump(s,.845-.13*u*u,.030)*bump(u,.28,.42)),              # cabin light gathered low
                ((232,246,249),.93*bump(u,lit,.15)*ramp(s,.13,.24)*(1-ramp(s,.34,.58)))):   # reflection
                if plain and c[0]>160 and c[0]<232:continue # no far side or cabin glint when tiny
                color=[k*(1-a)+q*a for k,q in zip(color,c)]
                alpha=alpha*(1-a)+a
            px[i,j]=(*[round(k) for k in color],round(255*alpha))
    return out.resize((w,h),Image.Resampling.BOX).convert('RGBA')
def drip(im,x,y,r,v,ratio,neck=None):
    w,h=round(1.75*r),round(2*r*ratio)
    drop=droplet(v,w,h)
    left=x-w/2
    if neck is not None:
        # Hang the top of the drop from its stream rather than centering the belly.
        a,_,b,_=drop.crop((0,0,w,round(h*.14))).getbbox()
        left=neck-(a+b)/2
    im.alpha_composite(drop,(round(left),round(y-h/2)))
def chrome(svg):
    """Render an SVG as the v03 sheets were made. With the GPU on, Chrome repeats them exactly."""
    exe=shutil.which('chrome') or r'C:\Program Files\Google\Chrome\Application\chrome.exe'
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as folder:
        page,shot=Path(folder)/'sheet.html',Path(folder)/'sheet.png'
        page.write_text('<!doctype html><meta charset="utf-8"><style>body{margin:0}svg{display:block}</style>'+svg,encoding='utf-8')
        subprocess.run([exe,'--headless=new','--hide-scrollbars','--force-device-scale-factor=1','--default-background-color=00000000',
            f'--window-size={W},{H}',f'--user-data-dir={folder}/profile',f'--screenshot={shot}',page.as_uri()],check=True,capture_output=True)
        return Image.open(shot).convert('RGBA')
def spray(sheet,i):
    """Swap the ringed ovals along the draining edge of a v03 sheet for tiny teardrops."""
    svg=(old.parent/f'Sheet-{i:02}.svg').read_text(encoding='utf-8')
    clean,groups=re.subn(r'<g [^>]*>(?:<ellipse[^>]*>)+</g>','',svg)
    if not groups:return sheet
    ovals=[[float(k) for k in oval] for oval in re.findall(r'<ellipse cx="([^"]+)" cy="([^"]+)" rx="([^"]+)" ry="([^"]+)"',svg)]
    # Only the ovals' own pixels come from the clean render. The rest stays as delivered.
    hole=Image.new('L',(W,H))
    draw=ImageDraw.Draw(hole)
    for x,y,rx,ry in ovals:draw.ellipse((2*(x-rx)-3,2*(y-ry)-3,2*(x+rx)+3,2*(y+ry)+3),255)
    clean=chrome(clean)
    sheet=Image.composite(clean,sheet,hole)
    if ImageChops.difference(sheet,clean).getbbox(alpha_only=False):print(f'Sheet {i:02}: this Chrome renders the film differently, check the patched ovals')
    layer=blank()
    for x,y,rx,ry in ovals:
        # An oval keeps its column on every sheet, so the column picks a steady shape.
        w,h=max(4,round(3.7*rx)),max(6,round(5*ry))
        drop=droplet(12+int(x*10)%7,w,h,True)
        p=(round(2*x-w/2),round(2*y-h/2))
        layer.alpha_composite(drop.crop((max(0,-p[0]),max(0,-p[1]),w,h)),(max(0,p[0]),max(0,p[1])))
    layer.putalpha(layer.getchannel('A').point(lambda a:round(a*.75)))
    sheet.alpha_composite(layer)
    return sheet
def trail(im,path):
    """The same three strokes as before, drawn at four times the size for clean edges."""
    ss=4
    x0,y0=int(min(x for x,y in path))-12,path[0][1]-8
    part=Image.new('RGBA',(ss*48,ss*(path[-1][1]-y0+8)))
    draw=ImageDraw.Draw(part)
    for dx,color,width in ((0,(38,73,83,125),10),(-4,(182,210,216,174),2),(4,(247,219,168,110),2)):
        draw.line([(ss*(x+dx-x0+.5),ss*(y-y0+.5)) for x,y in path],color,ss*width)
    part=part.convert('RGBa').resize((part.width//ss,part.height//ss),Image.Resampling.BOX).convert('RGBA')
    # Thin out over the last stretch so the stroke dissolves into the drop.
    end=path[-1][1]-y0
    fade=Image.new('L',(1,part.height))
    fade.putdata([round(255*clamp((end-y)/18)) for y in range(part.height)])
    part.putalpha(ImageChops.multiply(part.getchannel('A'),fade.resize(part.size)))
    im.alpha_composite(part,(x0,y0))

def glass(entry):
    name='Plunge' if entry else 'Exit'
    if entry:
        bg=Image.open(check.parent/'P01-Playtest1/Captures/P01-05-below.png').convert('RGBA').resize((W,H))
        rng=Random(36)
        foam=[]
        for j in range(280):
            a=rng.random()*tau
            dx,dy=cos(a),sin(a)
            d=max(abs(dx),abs(dy))
            x,y=dx/d,dy/d
            depth=rng.uniform(.05,.4)
            z=rng.random()
            for i in range(rng.randint(13,34)):
                r=rng.uniform(12,62) if i==0 else rng.uniform(3,16)
                foam.append((x+rng.gauss(0,.035),y+rng.gauss(0,.065),depth+rng.gauss(0,.035),r,i%4,z))
        field=aeration()
        near=[]
        for j in range(420):
            x,y,z=rng.uniform(-135,2695),rng.uniform(-135,2270),rng.random()
            for k in range(rng.randint(5,17)):
                r=rng.uniform(29,107) if k==0 else rng.uniform(4,22)
                near.append((r,x+rng.gauss(0,60),y+rng.gauss(0,58),z,k%4))
        near.sort()
    else:bg=Image.open(old/'Frame-23.png').convert('RGBA').resize((W,H))
    frames=[]
    for i in range(24):
        t=i/23
        im=blank()
        if entry:
            if i<14:
                h=round(t*1260)
                im=field.crop((0,h,1280,h+720)).resize((W,H))
                veil=clamp((14-i)/10)
                im.putalpha(round(255*veil**2*(3-2*veil)))
            if i<20:
                layer=blank()
                for r,x,y,z,v in near:
                    px=x+47*sin(9*t+z*19)+.08*(x-1280)*t
                    py=y-(1150+1850*z)*t-970*t*t
                    if -120<py<H+120:
                        put(layer,px,py,r,v,.70+.17*sin(z*18+12*t))
                layer.putalpha(layer.getchannel('A').point(lambda a:round(a*clamp((20-i)/13)**1.5*.80)))
                im.alpha_composite(layer)
            for x,y,d,r,v,z in foam:
                rush=1-(1-exp(-15*t))*d+.14*max(0,t-.29)
                px=1280*(1+x*rush)+26*sin(12*t+z*12)
                py=720*(1+y*rush)-(340+z*870)*t**1.66
                if abs(px-1280)<1360 and abs(py-720)<800:
                    put(im,px,py,r*(.8+.4*t),v,.86+.34*z)
            im.putalpha(im.getchannel('A').point(lambda a:round(a*clamp((1-t)*2.15))))
            if i<=4:assert im.getchannel('A').getextrema()==(255,255)
            if i==23:assert im.getchannel('A').getbbox() is None
        else:
            # Wet patches spread through one fixed noise field, merge on 04, then the sheet drains.
            if i<19: im=Image.open(old/f'Sheet-{max(4,i):02}.png').convert('RGBA')
            if i<4: im=patches(im,[-13.6,-11.9,-10.5,-8.9][i])
            elif i<6:assert im.getchannel('A').getextrema()[0]>0
            elif i<19: im=spray(im,i)
            if i>=6:
                layer=blank()
                for j,(x,y,r) in enumerate([(95,302,24),(355,495,18),(2160,251,25),(2415,598,21)]):
                    u=clamp((i-6-j*.7)/14)
                    end=y+(1690-y)*u**1.7
                    start=y+max(0,2*u-1)**2*1550
                    path=[(x+9*sin(.012*h+j)+3*sin(.027*h),h) for h in range(int(start),int(end),3)]
                    if len(path)>1:
                        # The stroke ends in the neck of its drop.
                        neck=path[:max(2,len(path)-int(r*.36))]
                        trail(layer,neck)
                        drip(layer,*path[-1],r*.8,j,1.75,neck[-1][0])
                for j,(x,y,r) in enumerate([(96,302,18),(357,491,14),(2165,254,19),(2410,600,18),(194,886,21),(2309,1030,12),(535,149,10),(1989,420,11)]):
                    drip(layer,x,y+int(12*t),r,4+j,1.42)
                layer.putalpha(layer.getchannel('A').point(lambda a:round(a*clamp((i-6)/5))))
                im.alpha_composite(layer)
        save(im,f'{name}/PNG/Sheet-{i:02}.png')
        frame=Image.alpha_composite(bg,im).resize((960,540))
        frames.append(frame)
        if i in [5,15,23]:frame.save(check/f'{name}-{i}.png')
    anim(frames,name,[26]*22+[28,500])
if 'glass' in sys.argv or 'plunge' in sys.argv:glass(True)
if 'glass' in sys.argv or 'exit' in sys.argv:glass(False)

def trunk():
    rng=Random(109)
    spray=[(rng.random()*tau,rng.uniform(.47,1),rng.uniform(2,15),rng.random()*.25) for i in range(510)]
    frames=[]
    for i in range(16):
        t=i/15
        im=Image.new('RGBA',(1024,1024))
        draw=ImageDraw.Draw(im)
        for dr,c,w in [(-7,'#072533aa',28),(0,'#4c869d90',14),(5,'#b6d5dcce',4),(10,'#9fc7d488',2),(-17,'#7ab6cd75',4)]:
            path=[]
            for j in range(1025):
                a=tau*j/1024
                r=154+315*t+dr+(18*sin(a*3+t)+10*cos(a*8-t)+6*sin(21*a+3*t)+3*sin(45*a))*(1-.7*t)
                path.append((512+r*cos(a),512+r*(.92+.08*t)*sin(a)))
            draw.line(path,c,w)
        for a,s,r,start in spray:
            u=(t-start)/(.44*s+.31)
            if not 0<u<1:continue
            d=122+248*u*s+20*cos(7*a)
            put(im,512+d*cos(a),512+d*sin(a)-54*sin(pi*u),r*sin(pi*u)**.5,int(a*2)%4,1.45)
        im.putalpha(im.getchannel('A').point(lambda a:round(a*clamp((1-t)*5))))
        save(im,f'Trunk/Boot-{i:02}.png')
        frame=Image.new('RGBA',im.size,'#0c202a')
        frame.alpha_composite(im)
        frames.append(frame.resize((512,512)))
    frames[5].save(check/'Ring.png')
    anim(frames,'Trunk',[19]*14+[24,460])
    mask=Image.new('L',(2048,2048))
    draw=ImageDraw.Draw(mask)
    for i in range(100):
        x=rng.uniform(-509,509)
        y=rng.uniform(511,591)
        if i%2:x,y=y,x
        if i%4<2:x,y=-x,-y
        for j in range(80):
            d=rng.random()**4
            u=1024+x+rng.gauss(0,49+130*d)
            v=1024+y+rng.gauss(0,48+130*d)
            r=(rng.uniform(11,54) if j<7 else rng.uniform(1,12))*(1-d*.75)
            if max(abs(u-1024),abs(v-1024))+r>995:continue
            draw.ellipse((u-r,v-r,u+r,v+r),255)
    draw.rectangle((512,512,1535,1535),0)
    mask=mask.filter(ImageFilter.GaussianBlur(1.7))
    save(mask,'Deck-Wetness.png')
    mask.resize((512,512)).save(check/'Wetness.png')
if 'trunk' in sys.argv:trunk()

