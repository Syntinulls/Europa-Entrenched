"""Europa map concept. Run with Python 3, Pillow and NumPy. Coordinates in chart units, 80/km."""
from pathlib import Path
import sys, math, random
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageColor
try:
    import numpy as np
except ImportError:
    sys.path.append(r'C:\Workspaces\Blender\blender-5.2.5-windows-x64\5.2\python\lib\site-packages')
    import numpy as np
out=Path(__file__).parent
S=2
W,H=1120*S,840*S
rng=np.random.default_rng(617)
random.seed(617)
def noise(k):
    a=rng.standard_normal((int(840/k)+2,int(1120/k)+2),dtype='f')
    return np.asarray(Image.fromarray(a).resize((W,H),Image.Resampling.BICUBIC))
y,x=np.mgrid[:H,:W].astype('f')/S
def wiggle():
    return sum(noise(k)*s for k,s in [(64,12),(26,6),(10,2.6),(4,1.6),(1.5,.75)])
X=x+wiggle()
Y=y+wiggle()
relief=noise(90)*.45+noise(32)*.24+noise(12)*.13+noise(5)*.06+noise(2)*.03
def path(vertices,width=0,blur=0):
    p=Image.new('L',(W,H))
    d=ImageDraw.Draw(p)
    pt=[(a*S,b*S) for a,b in vertices]
    if width:
        d.line(pt,255,int(width*S),joint='curve')
        for a,b in [pt[0],pt[-1]]:
            r=S*width/2
            d.ellipse((a-r,b-r,a+r,b+r),255)
    else:d.polygon(pt,255)
    if blur:p=p.filter(ImageFilter.GaussianBlur(blur*S))
    return np.asarray(p)[np.clip((Y*S).astype(int),0,H-1),np.clip((X*S).astype(int),0,W-1)]/np.float32(255)
outline=[(55,402),(90,320),(66,250),(170,183),(212,108),(310,74),(396,111),(503,42),(639,77),(712,52),(804,109),(934,116),(988,189),(966,259),(1050,292),(1082,417),(1026,488),(1049,584),(957,625),(920,721),(795,704),(720,762),(609,792),(512,733),(419,768),(352,701),(206,703),(135,625),(146,573),(67,521)]
basin=path(outline,0,22)
walls=[[(174,162),(213,233),(190,282),(223,327)],[(398,86),(438,169),(413,240),(450,275)],[(63,507),(179,497),(224,542),(291,540)],[(532,253),(553,300),(522,336)],[(432,770),(428,685),(382,625)],[(872,85),(863,159),(896,210)],[(1060,547),(936,548),(923,502)],[(772,737),(757,677),(696,641)],[(638,479),(658,533)]]
ridge=np.maximum.reduce([path(p,45,18) for p in walls])
wet=np.minimum(basin,1-ridge)
sea=wet>.44
faults=[[(548,132),(599,218),(632,273),(611,332),(677,384),(733,410),(754,465),(820,523),(789,588),(839,640)],[(704,400),(773,331),(861,312),(926,249)],[(785,588),(687,602),(602,662),(549,707)],[(755,449),(899,406),(968,430)],[(600,317),(553,383),(527,468),(459,530)]]
def tunnel(lines,w,b):return np.maximum.reduce([path(p,w,b) for p in lines])
rift=tunnel(faults,48,16)
core=tunnel(faults,14,6)
cold=np.clip((405-Y)/300,0,1)
warm=np.clip((Y-465)/285,0,1)
east=np.clip((X-352)/610,0,1)
base=98+east**1.25*443+np.minimum(X-330,0)*.15+relief*(20+east*60)
base=base*(.23+.77*np.clip((wet-.43)*2,0,1))
depth=np.maximum(8,base+(rift*.62+core*.52)*(430+east*730))
caves=[[(252,360),(234,415),(284,465),(360,460),(422,510),(466,528)],[(335,268),(384,282),(407,328),(473,360),(519,424),(532,468)],[(233,415),(185,397),(153,430)],[(462,527),(419,587),(479,656),(564,673),(615,653)],[(454,515),(495,554),(575,530),(606,562),(697,601)],[(607,330),(529,276),(505,193),(555,145)],[(621,270),(684,181),(755,229),(784,301),(860,311)],[(859,313),(920,366),(951,426)],[(894,409),(870,485),(811,520)],[(784,585),(736,552),(686,601)],[(831,634),(888,606),(924,618)]]
cav=tunnel(caves,33,11)
pools=[(284,465,33),(409,330,27),(485,653,37),(574,530,26),(685,183,38),(917,365,33),(883,610,30),(740,551,18)]
for a,b,r in pools:
    cav=np.maximum(cav,np.clip(1.6-np.hypot(X-a,Y-b)/r,0,1))
def rgb(h):return np.array(ImageColor.getrgb('#'+h),dtype='f')
def mix(a,b,t):
    return a+(b-a)*np.clip(t,0,1)[:,:,None]
def png(a):return Image.fromarray(np.clip(a,0,255).astype('uint8'))
def field(under):
    z=depth.copy()
    coverage=np.maximum(cav,rift)
    if under:z+=np.where(rift<.36,65+east*170,0)
    color=mix(rgb('387b88'),rgb('08334f'),(z-40)/550)
    color=mix(color,rgb('68c0df'),cold*.83)
    color=mix(color,rgb('bd7459'),warm*.93)
    color=mix(color,rgb('071729'),(z-425)/680)
    color=mix(color,rgb('020916'),(z-950)/450)
    if under:
        color=mix(color*.27+rgb('07101b'),color*1.25+.8,(coverage-.17)*4)
    ground=rgb('27313b')+relief[:,:,None]*10
    light=wet*4+relief*.55
    if under:light+=coverage*1.3
    else:light-=z/170
    gy,gx=np.gradient(light)
    shade=np.clip((gx*.65+gy)*100,-22,26)
    color=np.where(sea[:,:,None],color,ground)+shade[:,:,None]
    # Contours at 50 metres with major isobaths each 200 metres
    def edge(arr):
        return (arr!=np.roll(arr,1,axis=1))|(arr!=np.roll(arr,1,axis=0))
    if under:
        color[edge(coverage>.32)&sea]+=rgb('64af9c')*.68
        color[edge(coverage>.65)&sea]+=rgb('5ea896')*.33
    else:
        for k,v in [(50,15),(200,18)]:
            mask=edge(np.floor(z/k))&sea
            color[mask]+=rgb('befafa')*v/100
    color[edge(sea)]+=rgb('94b7ab')*.82
    color+=rng.normal(0,2.3,(H,W,1)).astype('f')
    return png(color)
# Wonderdraft reads white as land and black as water.
marked='--marked' in sys.argv
if not marked: Image.fromarray((~sea).astype('uint8')*255).save(out/'Wonderdraft-Land.png')
ink='#f2f0df'; muted='#9db8c2'; aqua='#7fe6d7'; gold='#ffca73'; linecol='#385366'; frost='#9ae2ff'; rust='#ffa580'
def pt(p):return tuple(round(n*S) for n in p)
def line(points,color,w=1):d.line([pt(p) for p in points],fill=color,width=round(w*S),joint='curve')
def rect(a,b,c,fill=None,w=1):d.rectangle([pt(a),pt(b)],outline=c,fill=fill,width=w*S)
def dot(x,y,r,c,fill=None,w=1):d.ellipse([pt((x-r,y-r)),pt((x+r,y+r))],outline=c,fill=fill,width=w*S)
def label(x,y,t,n=14,c=ink,f='segoeui',anchor='lm',stroke=0):
    font=ImageFont.truetype('C:/Windows/Fonts/'+f+'.ttf',round(n*S))
    d.text(pt((x,y)),t,fill=c,font=font,anchor=anchor,stroke_width=round(stroke*S),stroke_fill='#071926')
def maplabel(x,y,t,n=15,c=ink,f='segoeuib'):
    label(x+50,y+155,t,n,c,f,'mm',1.5)
def marker(x,y,k):
    if k=='pod':
        dot(x,y,11,gold,'#112132',2);dot(x,y,4,gold,gold)
        for a,b in [(0,1),(1,0),(-1,0),(0,-1)]:line([(x+a*10,y+b*10),(x+a*16,y+b*16)],gold,1.5)
    elif k=='lift':
        rect((x-7,y-7),(x+7,y+7),gold,'#122032',2)
        for h in [-1,1]:line([(x-4,y+4*h),(x+4,y-4*h)],gold,1.5)
    elif k=='air':
        dot(x,y,8,aqua,'#102936',2);line([(x-4,y+1),(x+4,y+1)],aqua,2)
    elif k=='ruin':
        line([(x,y-10),(x+9,y+6),(x-9,y+6),(x,y-10)],gold,2);dot(x,y+1,1,gold,gold)
    elif k=='mouth':
        line([(x-7,y-6),(x,y+1),(x+7,y-6)],ink,2);line([(x-7,y+1),(x,y+8),(x+7,y+1)],ink,2)
def make(under):
    global d
    if not marked: m=field(under)
    stem='Underground' if under else 'Basin'
    if marked: m=Image.open(out/('Terrain-'+stem+'.png')).convert('RGB')
    else: m.save(out/('Terrain-'+stem+'.png'))
    frame=Image.new('RGB',pt((1600,1100)),'#0a1722')
    frame.paste(m,pt((50,155)))
    d=ImageDraw.Draw(frame,'RGBA')
    label(50,34,'E U R O P A    /    E N T R E N C H E D      +      W O R L D    D E S I G N',13,aqua,'consolab')
    label(48,88,'Erebus Basin',55,ink,'georgiab')
    label(459,96,'Underground passages' if under else 'Seafloor relief',27,muted,'georgia')
    label(1550,46,'C O N C E P T    0 1',16,gold,'consolab','rm')
    label(1550,88,('02' if under else '01')+'   /   02',29,ink,'consola','rm')
    line([(50,127),(1550,127)],linecol)
    for i in range(15):
        X0=50+80*i
        line([(X0,155),(X0,995)],(184,224,235,33),.5)
        label(X0,141,str(i),11,muted,'consola','mm')
    for i in range(11):
        Y0=155+80*i
        line([(50,Y0),(1170,Y0)],(184,224,235,33),.5)
        label(35,Y0,str(i),11,muted,'consola','rm')
    rect((50,155),(1170,995),'#638391')
    # Compass and reference bar
    label(103,188,'N',16,ink,'consolab','mm')
    d.polygon([pt((103,204)),pt((94,241)),pt((103,234)),pt((112,241))],fill=ink)
    line([(103,210),(103,234)],'#233749')
    for i in range(4):rect((78+i*40,947),(118+i*40,954),ink,ink if i%2==0 else '#172d3f')
    for i in range(3):label(78+i*80,969,str(i)+(' km' if i==2 else ''),12,ink,'consola','mm')
    # shared registration
    for a,b,k,t in [(331,377,'pod','POD  01'),(585,463,'lift','ELEVATOR')]:
        marker(a+50,b+155,k)
        if marked:
            maplabel(a,b-28,'START / ESCAPE POD' if k=='pod' else 'RUPTURED ELEVATOR',17,gold,'consolab')
        else: maplabel(a,b-27,t,14,gold,'consolab')
    if not under:
        zones=[(315,420,'THE  BARRENS'),(580,146,'FROST  SPIRES'),(269,608,'THE  BLOOM'),(765,250,'SPIRE  FOREST'),(917,384,'ARC  REACH'),(908,591,'THE  VEIL'),(615,709,'THERMAL  FIELDS')]
        for a,b,t in zones:maplabel(a,b,t,17)
        for a,b in [(318,299),(171,426),(488,421),(763,173),(979,477),(684,467),(531,608)]:
            maplabel(a,b,f'{round(depth[b*S,a*S]/5)*5} m',13,'#d5eeee','consola')
        for a,b in [(716,408),(801,534),(856,312),(691,604)]:
            marker(a+50,b+155,'mouth')
        maplabel(756,488,'THE  RIFT',14,aqua,'consolab')
        # Representative vent, vegetation, and pillar fields
        for a,b,kind in [(320,615,1),(766,203,1),(522,173,2),(574,740,3)]:
            for j in range(15):
                u=a+random.uniform(-57,57);v=b+random.uniform(-20,20)
                if not sea[int(v*S),int(u*S)]:continue
                u+=50;v+=155
                if kind==1:
                    line([(u-4,v-5),(u,v),(u+4,v-7)],(189,250,201,165),1)
                    line([(u,v-8),(u,v+4)],(189,250,201,165),1)
                elif kind==2:line([(u-4,v+4),(u,v-7),(u+4,v+4),(u-4,v+4)],(214,250,255,170),1)
                else:dot(u,v,3,rust);dot(u,v,1,gold,gold)
    else:
        for a,b in [(284,465),(406,323),(483,650),(687,182),(917,362)]:marker(a+50,b+155,'air')
        for a,b in [(716,408),(801,534),(856,312),(691,604)]:marker(a+50,b+155,'mouth')
        for a,b in [(757,458),(827,520),(874,295),(834,635)]:
            assert sea[b*S,a*S] and depth[b*S,a*S]>1000
            marker(a+50,b+155,'ruin')
        for a,b,t in [(253,506,'Sand galleries'),(429,282,'Upper conduit'),(692,135,'Frost vault'),(483,697,'Garden cave'),(912,454,'Arc passage'),(605,596,'Vent conduit'),(864,574,'Lower vault')]:maplabel(a,b,t,17,ink,'georgia')
        maplabel(704,500,'ABYSSAL RIFT',14,aqua,'consolab')
    if marked:
        key=[('mouth','Trench access')]
        if under: key.extend([('air','Air cavern'),('ruin','Alien ruins')])
        for i,(k,t) in enumerate(reversed(key)):
            y=952-30*i
            marker(1005,y,k)
            label(1026,y,t,15,ink,'segoeuib','lm',1.5)
        sheet=frame.crop((*pt((50,155)),*pt((1170,995))))
        sheet.save(out/('Marked-'+stem+'.png'))
        sheet.resize((1120,840),Image.Resampling.LANCZOS).save(out/('Marked-'+stem+'-preview.png'))
        return
    label(1210,164,'SUBSURFACE' if under else 'BASIN SURVEY',17,aqua,'consolab')
    label(1210,197,'Caves & trenches' if under else 'Terrain & habitats',26,ink,'georgiab')
    label(1210,233,'Same grid as sheet 01' if under else '14 × 10.5 km survey frame',15,muted)
    line([(1210,259),(1550,259)],linecol)
    for i,(k,t) in enumerate([('pod','Escape pod at ice ceiling'),('lift','Ruptured elevator'),('mouth','Deep trench access')]+([('air','Breathable cavern'),('ruin','Alien remains   /   >1,000 m')] if under else [])):
        marker(1224,288+i*36,k);label(1250,288+i*36,t,16)
    if not under:
        label(1210,412,'DEPTH BELOW ICE',14,muted,'consolab')
        for i,c in enumerate(['#3b7b88','#275b72','#123d57','#092741','#020916']):
            rect((1210+68*i,432),(1277+68*i,451),None,c)
        for i,t in enumerate(['0','150','350','600','1,000+ m']):label(1210+68*i,469,t,12,ink,'consola')
        label(1210,497,'Contours every 50 m   /   gray is rock',14,muted)
    else:
        label(1210,475,'Lit corridors show the proposed network.',14,muted)
        label(1210,497,'Dim terrain above gives a reference.',14,muted)
    line([(1210,523),(1550,523)],linecol)
    label(1210,552,'THERMAL GRADIENT',15,aqua,'consolab')
    for i in range(135):
        col=tuple(int(v) for v in (rgb('88d8fb')*(1-i/134)+rgb('f98c63')*(i/134)))
        line([(1211,577+i),(1225,577+i)],col,1)
    for i,(t,col,sub) in enumerate([('N   /   Colder',frost,'Ice pillars and frigid caves'),('Mid-basin',ink,'Sparse shelf and slope'),('S   /   Warmer',rust,'Forests, vents and hot passages')]):
        label(1241,583+53*i,t,16,col,'segoeuib')
        label(1241,604+53*i,sub,14,muted)
    line([(1210,745),(1550,745)],linecol)
    label(1210,774,'FIELD NOTES',15,aqua,'consolab')
    notes=[('Air pockets','Breathe and change gear here.','Tanks require powered filtration.'),('Evidence at depth','Structures appear in the deepest','fractures. Their origin is unknown.')] if under else [('West to east','The 100 m shelf falls into deep water.','Ridges reach the ice and divide routes.'),('Beyond the shelf','Trenches cut below 1,000 m. Use the','second sheet to trace hidden passages.')]
    for i,(title,one,two) in enumerate(notes):
        label(1210,811+94*i,title,18,ink,'segoeuib')
        label(1210,837+94*i,one,15,muted)
        label(1210,859+94*i,two,15,muted)
    line([(50,1023),(1550,1023)],linecol)
    label(50,1057,('02' if under else '01')+'    /    EREBUS BASIN      •      DESIGN STUDY      /      GRID  1 km',14,muted,'consolab')
    label(1550,1057,'Provisional names, scale and geography    /    15 DEC 2026',14,muted,'segoeui','rm')
    frame.save(out/('Erebus-'+stem+'.png'))
    frame.resize((1200,825),Image.Resampling.LANCZOS).save(out/(stem+'-preview.png'))
for under in (False,True):make(under)
