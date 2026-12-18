"""Offline art and reference plates. Requires Pillow and the carried IBM Plex Mono font."""
from PIL import Image,ImageDraw,ImageFont,ImageFilter,ImageChops
from pathlib import Path
import csv, hashlib
p=Path(__file__).resolve().parent
fontpath=p.parents[1]/'Carryover/Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf'
for folder in ['Sharp','Icons','Preview']:(p/folder).mkdir(exist_ok=True)
bg='#021005'; line='#328B42'; ink='#65F477'; hot='#94FF9F'; dim='#40AD50'; point='#88FF96'
fields=['Face','Element','Copy','Left','Top','RightExclusive','BottomExclusive','Em','Ink','Baseline']
rows=[]
def font(n):return ImageFont.truetype(str(fontpath),n)
def symbol(key):
    icon=Image.new('RGBA',(256,256))
    stroke=ImageDraw.Draw(icon)
    def path(coords,w=4):
        stroke.line([v*4 for v in coords],fill='white',width=w*4,joint='curve')
    if key=='Fault':
        path([32,6,60,55,4,55,32,6,34,10],5);path([32,22,32,38],6);path([32,42,32,48],6)
    elif key=='Cell':
        path([21,17,6,17,6,50,27,50]);path([35,50,53,50,53,39,59,39,59,28,53,28,53,17,42,17])
        path([37,5,24,35,38,30,25,60],5)
    elif key=='Copper':
        path([6,39,13,16,38,6,56,19,58,41,38,58,18,54,6,39,13,16]);path([13,16,29,23,20,39,6,39]);path([29,23,56,19]);path([20,39,38,58,36,37,49,28],3)
    elif key=='Iron':
        path([5,44,9,22,24,11,54,12,60,38,48,52,15,52,5,44,9,22]);path([9,22,42,23,54,12]);path([42,23,48,52]);path([13,34,37,34]);path([18,43,39,43],3)
    elif key=='Manual':
        path([9,54,30,33,29,21,35,12,46,7,39,21,44,26,58,17,54,31,44,37,35,37,14,58,7,53],5)
    elif key=='Log':
        path([9,11,35,11,35,18,56,18,56,54,9,54,9,9]);path([17,30,46,30]);path([17,41,38,41])
    icon=icon.resize((128,128),Image.Resampling.LANCZOS)
    icon.save(p/'Icons'/(key+'.png'))
    return icon
icons={i:symbol(i) for i in ('Fault','Cell','Copper','Iron','Manual','Log')}
def start(face,w,h):
    global img,draw,name
    name=face
    img=Image.new('RGB',(w,h),bg)
    draw=ImageDraw.Draw(img)
def record(kind,v,rect,em,color,b=''):
    x,y,r,t=rect
    assert x>=0 and y>=0 and r<=img.width and t<=img.height,(name,v,rect)
    rows.append([name,kind,v,*rect,em,color,b])
def rect(x,y,r,t,c=line):
    draw.rectangle([x,y,r-1,t-1],fill=c)
    record('Rect','',(x,y,r,t),'',c)
def caption(v,x,top,n,c=ink,align='l'):
    f=font(n)
    x=round(x-f.getlength(v)*{'l':0,'c':.5,'r':1}[align])
    b=top-f.getbbox('H',anchor='ls')[1]
    draw.text((x,b),v,font=f,anchor='ls',fill=c)
    record('Type',v,draw.textbbox((x,b),v,font=f,anchor='ls'),n,c,b)
def glyph(key,x,y,size,c=hot):
    mask=icons[key].getchannel('A').resize((size,size),Image.Resampling.LANCZOS)
    img.paste(c,(x,y,x+size,y+size),mask)
    record('Icon',key,(x,y,x+size,y+size),'',c)
def save():
    if name.startswith('Log'):
        mask=Image.new('L',img.size)
        ImageDraw.Draw(mask).rectangle([169,100,1110,507],fill=255)
        out=img.copy()
        out.putalpha(mask)
        out.save(p/'Sharp'/(name+'.png'))
    else:
        img.save(p/'Sharp'/(name+'.png'))
    glow=ImageChops.add(img,img.filter(ImageFilter.GaussianBlur(5)),scale=1.0)
    bloom=Image.blend(img,glow,.42)
    pr=ImageDraw.Draw(bloom,'RGBA')
    for h in range(0,img.height,3 if name.startswith('Log') else 6):
        pr.line((0,h,img.width,h),fill=(0,0,0,90),width=1 if name.startswith('Log') else 2)
    bloom.save(p/'Preview'/(name+'.png'))
for face,title,digits in [('Clock','SHUTDOWN IN','01:00:00'),('Clock-Reserve','SHUTDOWN IN','00:15:00'),('Clock-Warning','SHUTDOWN IN','00:05:00'),('Clock-Zero','SHUTDOWN IN','00:00:00')]:
    start(face,1080,336)
    caption(title,540,25,120,ink,'c')
    for x in [32,966]:
        for j in range(3):rect(x,30+j*28,x+82,45+j*28,dim if face=='Clock' else hot if face!='Clock-Reserve' or j==1 else dim)
    rect(34,129,1046,134)
    caption(digits,540,161,200,hot,'c')
    save()
def top(title,tag):
    caption(title,42,39,72)
    caption(tag,855,53,39,ink,'r')
    rect(42,108,854,113)
start('Filter',896,504)
top('TANK FILTER','ER / 07')
glyph('Fault',46,164,136)
caption('OFFLINE',211,186,141,hot)
rect(42,349,854,354)
caption('REFILL UNAVAILABLE',448,394,69,ink,'c')
save()
start('Filter-Inspect',896,504)
top('TANK FILTER','ER / 07')
glyph('Fault',46,164,136)
caption('NO CASSETTE',205,202,96,hot)
rect(42,349,854,354)
caption('REFILL UNAVAILABLE',448,394,69,ink,'c')
save()
start('Fabricator',896,504)
top('FABRICATOR','ER / 07')
glyph('Manual',43,130,90)
caption('MANUAL REPAIR',154,149,84,hot)
rect(43,245,854,250)
caption('HELD / REQUIRED',448,272,65,ink,'c')
rect(446,357,450,464)
for x,key,val in [(58,'Copper','0/2'),(488,'Iron','0/1')]:
    glyph(key,x,351,118)
    caption(val,x+146,373,101,hot)
save()
start('Cells',1024,256)
caption('REPLACE CELLS',512,24,94,hot,'c')
rect(38,112,986,118)
rect(510,139,514,229)
for x,slot in [(46,'A'),(548,'B')]:
    glyph('Cell',x,135,90)
    caption(slot+' FAULT',x+112,157,73,ink)
save()
start('Cells-Inspect',1024,256)
glyph('Cell',35,13,96)
caption('CELLS DAMAGED',163,31,91,hot)
rect(38,123,986,129)
glyph('Fault',35,146,96)
caption('CLIMATE OFFLINE',163,160,87,ink)
save()
for face,key in [('Log','L'),('Log-Pad','LT')]:
    start(face,1280,720)
    draw.rectangle((0,0,1279,719),fill='black')
    rect(169,100,1111,508,line)
    rect(173,104,1107,504,bg)
    glyph('Log',207,126,43,ink)
    caption('PERSONAL LOG',268,136,32)
    caption('ER / 07',1069,141,25,dim,'r')
    rect(210,182,1070,185)
    caption('POWER LOSS',210,212,46,hot)
    for i,t in enumerate(['The cells are failing. I need the fabricator','running before the pod goes dark. The emergency','locker is behind me, on the port side.']):
        caption(t,210,282+42*i,29,point)
    rect(210,423,1070,426)
    caption(key+'   CLOSE',210,453,26,ink)
    caption('LIVE',1070,453,26,ink,'r')
    save()
with open(p/'Layout.csv','w',newline='') as f:
    w=csv.writer(f);w.writerow(fields);w.writerows(rows)
with open(p/'Import.csv','w',newline='') as f:
    w=csv.writer(f)
    w.writerow(['Asset','Bytes','SHA256'])
    for a in sorted([p/'Layout.csv',*p.glob('Icons/*.png'),*p.glob('Sharp/*.png')]):
        w.writerow([a.relative_to(p).as_posix(),a.stat().st_size,hashlib.sha256(a.read_bytes()).hexdigest().upper()])
sheet=Image.new('RGB',(1280,720),'#121718')
pen=ImageDraw.Draw(sheet)
for x,y,face,width,d in [(30,40,'Clock',1.08,3.634),(30,215,'Clock-Warning',1.08,3.634),(30,390,'Clock-Zero',1.08,3.634),(390,40,'Fabricator',.576,1.3),(390,300,'Filter',.677,1.7),(390,505,'Cells',.64,1.3),(860,40,'Fabricator',.576,.85),(860,350,'Cells',.64,.85),(860,518,'Cells-Inspect',.64,.85)]:
    original=Image.open(p/'Sharp'/(face+'.png'))
    s=491*width/d/original.width
    tiny=original.resize(tuple(round(v*s) for v in original.size),Image.Resampling.LANCZOS)
    pen.text((x,y),f'{face.upper()} / {d:.2f} m',font=font(18),fill='#a5b8ba')
    sheet.paste(tiny,(x,y+40))
pen.text((30,665),'1280 x 720   /   VIEW AT 100%   /   FACE-ON SCALE STUDY   /   BEFORE MATERIAL AND LIGHTING',font=font(18),fill='#a5b8ba')
sheet.save(p/'Preview/Scale-720.png')

