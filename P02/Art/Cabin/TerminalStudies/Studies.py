"""Render original monochrome industrial instrument studies. Offline art only."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFilter,ImageChops

from math import sin,cos,pi
import sys
sys.dont_write_bytecode=True
from Letters import paths
root=Path(__file__).resolve().parent
S=3
hot,main,dim=248,201,134
def start(w,h):
 global W,H,im,d
 W,H=w,h
 im=Image.new('L',(w*S,h*S),0)
 d=ImageDraw.Draw(im)
def line(pts,t=4,c=main):
 p=[(round(x*S),round(y*S)) for x,y in pts]
 r=max(1,round(t*S))
 d.line(p,c,r,joint='curve')
 if r>=5:
    for x,y in p:
        a=(r-1)/2
        d.ellipse((x-a,y-a,x+a,y+a),c)
def box(x,y,w,h,c=main):
 d.rectangle((round(x*S),round(y*S),round((x+w)*S)-1,round((y+h)*S)-1),c)
def poly(pts,c=main):d.polygon([(round(x*S),round(y*S)) for x,y in pts],c)
def text(x,y,st,h,w=0,c=main,anchor='l',inv=False):
 spacing=.94
 adv=min(h*spacing,(w or 99999)/len(st))
 wt=adv*len(st)
 x-={'l':0,'c':.5,'r':1}[anchor]*wt
 if inv:
    box(x-h*.135,y-h*.165,wt+h*.27,h*1.33,c)
    c=0
 for char in st:
    stroke=min(h*.105,adv*.228)
    for path in paths[char].split():
        pts=[(x+adv*.17+int(u)*adv*.165,y+stroke*.5+int(v)*(h-stroke)/6) for u,v in zip(path[::2],path[1::2])]
        line(pts,stroke,c)
    x+=adv
def label(x,y,s,h,w=0,c=hot):text(x,y,s,h,w,c,'l',True)
def middle(y,s,h,w,c=hot,inv=False):text(W/2,y,s,h,w,c,'c',inv)
def glyph(name,x,y,size,c=main):
 def L(pts,b=4.2):line([(x+i*size/100,y+j*size/100) for i,j in pts],size*b/100,c)
 def P(pts):poly([(x+i*size/100,y+j*size/100) for i,j in pts],c)
 def rect(a,b,w,h):box(x+a*size/100,y+b*size/100,w*size/100,h*size/100,c)
 if name=='filter':
    L([(32,18),(68,18),(74,27),(74,76),(65,85),(35,85),(26,76),(26,27),(32,18)])
    L([(39,18),(39,8),(61,8),(61,18)])
    L([(42,85),(42,93),(58,93),(58,85)])
    for j in [29,73]:L([(27,j),(73,j)],3)
    for i in range(34,71,9):L([(i,38),(i,64)],2.7)
    L([(6,36),(16,36),(16,66),(6,66)],3)
    L([(94,36),(84,36),(84,66),(94,66)],3)
 elif name=='slot':
    for i in [0,1]:
        L([(10+80*i,26),(10+80*i,89),(90-80*i,89)])
    for j in range(4):
        L([(31,25+13*j),(31,30+13*j)],3)
        L([(69,25+13*j),(69,30+13*j)],3)
    L([(31,16),(31,9),(69,9),(69,16)],3)
    L([(31,75),(69,75)],3)
    for i in [38,50,62]:rect(i-2,81,4,8)
 elif name=='press':
    L([(8,11),(92,11),(92,24),(8,24),(8,11)])
    L([(27,24),(27,43),(39,43),(45,54),(55,54),(61,43),(73,43),(73,24)])
    for i in [14,86]:rect(i-3,31,6,45)
    rect(7,83,86,8)
    L([(32,76),(42,66),(58,66),(68,76)])
    for i in range(36,70,10):L([(i,37),(i+4,30)],2.4)
 elif name=='a':
    L([(6,65),(27,21),(63,10),(94,43),(78,82),(44,92),(6,65)],6)
    L([(27,21),(54,44),(94,43)],4)
    L([(54,44),(44,92)],4)
    P([(16,62),(29,35),(43,47),(37,76)])
 elif name=='b':
    L([(7,82),(12,37),(36,9),(48,49),(72,25),(95,51),(88,88),(7,82)],6)
    L([(7,82),(48,49),(63,86)],4)
    L([(72,25),(76,58),(95,51)],4)
    P([(18,59),(21,40),(32,26),(40,47)])
 elif name=='cell':
    L([(4,22),(85,22),(85,78),(4,78),(4,22)],6)
    rect(86,40,10,20)
    P([(51,28),(23,54),(43,54),(36,73),(67,46),(47,46)])
 elif name=='hatch':
    L([(5,80),(5,66),(29,66)],6)
    L([(95,80),(95,66),(71,66)],6)
    P([(43,10),(57,10),(57,51),(76,51),(50,87),(24,51),(43,51)])
 elif name=='snow':
    for i in range(6):
        a=i*pi/3+pi/6
        def at(k,m):return (50+k*cos(a)-m*sin(a),50+k*sin(a)+m*cos(a))
        L([at(0,0),at(44,0)],6)
        L([at(37,-10),at(26,0),at(37,10)],5)
 elif name=='heat':
    for i in (20,50,80):L([(i+6*sin(j*pi/10),15+j*3.5) for j in range(21)],7)
 elif name=='breaker':
    L([(4,50),(28,50),(64,15)],7)
    L([(71,50),(96,50)],7)
    for i in [27,72]:rect(i-6,44,12,12)
def export(n):
 # Phosphor response, subtle line modulation and uneven mask density.
 a=im.resize((W,H),Image.Resampling.LANCZOS)
 g=ImageChops.add(a.filter(ImageFilter.GaussianBlur(max(.8,H*.006))).point(lambda p:p*.28),a.filter(ImageFilter.GaussianBlur(H*.026)).point(lambda p:p*.19))
 a=ImageChops.add(a.point(lambda p:p*.89),g)
 raster=Image.new('L',(1,H))
 raster.putdata([int(233+22*cos(j*2*pi/(5))) for j in range(H)])
 a=ImageChops.multiply(a,raster.resize((W,H),Image.Resampling.NEAREST))
 rgb=Image.merge('RGB',tuple(a.point(lambda p:round(low+(hi-low)*(p/255)**power)) for low,hi,power in [(3,154,1.7),(16,255,.86),(9,155,1.33)]))
 rgb.save(folder/(n+'.png'))
def timer(idx):
 start(1080,336)
 time=['01:00:00','00:15:00','00:05:00','00:00:00'][idx]
 if family=='D':
    text(37,31,'P07',71,234,dim)
    text(1045,31,'CUTOFF',71,625,hot,'r')
    for j in range(min(idx,2)):box(333+j*57,35,33,63,hot)
 elif family=='A':
    glyph('breaker',34,14,112)
    text(166,32,'PWR CUT',76,525,main)
    text(1040,32,'07',76,178,main,'r',idx>0)
    if idx>=2:box(741,32,35,76,hot)
 elif family=='B':
    text(36,28,'07',76,152,hot,'l',True)
    text(245,28,['SHUTDOWN','CUT PEND','PWR CUT','PWR CUT'][idx],76,792,main,'l',idx>=2)
 else:
    text(44,24,'BUS 07',76,470,main)
    text(1034,24,'T-CUT',76,411,main,'r',idx>=2)
    if idx>=1:box(547,25,21,73)
 # Seven-segment clock with cut corners and narrow colons.
 pos=40
 for v in time:
     if v==':':
         for j in (180,256):box(pos+21,j,23,23,hot)
         pos+=68
         continue
     for i in ['abcdef','bc','abdeg','abcdg','bcfg','acdfg'][int(v)]:
         if i in 'agd':
             Y=146+'agd'.index(i)*78
             poly([(pos+18,Y),(pos+28,Y-10),(pos+101,Y-10),(pos+111,Y),(pos+101,Y+10),(pos+28,Y+10)],hot)
         else:
             X=pos+(115 if i in 'bc' else 14)
             Y=146+(78 if i in 'ce' else 0)
             poly([(X,Y+3),(X+10,Y+13),(X+10,Y+65),(X,Y+75),(X-10,Y+65),(X-10,Y+13)],hot)
     pos+=145
 export(['Clock','Reserve','Trip','Zero'][idx])
def filtration(asked):
 start(896,504)
 if family=='D':
    text(25,38,'F03',65,232,dim)
    text(868,38,'O2 FILL',65,524,hot,'r')
    middle(188,'NO CASS' if asked else 'BLOCK',121,845)
    glyph('breaker',365,337,162,dim)
 elif family=='A':
    label(50,41,'O2',53)
    text(182,41,'FILT',53)
    text(856,41,'F-03',53,c=dim,anchor='r')
    glyph('slot' if asked else 'filter',28,142,309)
    text(373,174,'NO' if asked else 'FILL',80,465,main)
    text(373,291,'CASS' if asked else 'INHIB',96,471,hot)
 elif family=='B':
    text(40,41,'F03/O2 FILL',55,796)
    label(51,172,'E-12',76)
    text(378,173,'CASS' if asked else 'INHIB',76,454,hot)
    text(39,340,'> NO INSERT' if asked else '> FLOW NIL',58,803)
 else:
    glyph('slot' if asked else 'filter',24,80,343,main)
    text(400,65,'O2-03',59,460,dim)
    text(400,195,'CASS' if asked else 'FILL',91,454,hot)
    text(400,352,'OUT' if asked else 'CUT',64,460,main)
 export('Filter-Inspect' if asked else 'Filter')
def fab():
 start(896,504)
 if family=='D':
    middle(45,'M02  REPAIR',68,848)
    for j in range(2):
        glyph('ab'[j],34+j*443,171,142)
        text(193+j*443,202,['0/2','0/1'][j],82,243,hot)
        for k in range(2-j):
            x=51+j*443+k*177
            line([(x,365),(x+151,365),(x+151,436),(x,436),(x,365)],7,dim)
 elif family=='A':
    label(48,46,'M-02',54)
    text(851,46,'MAN SVC',55,521,main,'r')
    glyph('press',28,142,313)
    for i in (0,1):
        glyph('ab'[i],381,157+i*161,128)
        text(552,173+i*161,['0/2','0/1'][i],89,300,hot)
 elif family=='B':
    text(40,44,'M02/',59)
    label(279,44,'SVC REQD',59)
    for i in (0,1):
        text(35,199+i*156,['>01','>02'][i],61,201)
        glyph('ab'[i],285,167+i*156,129,main)
        text(497,187+i*156,['0/2','0/1'][i],87,349,hot)
 else:
    text(37,38,'FAB-02',61,416)
    text(857,38,'SVC',61,300,hot,'r')
    for i in (0,1):
        glyph('ab'[i],131+453*i,136,182)
        text(221+453*i,352,['0/2','0/1'][i],88,364,hot,'c')
 export('Fabricator')
def cells(asked):
 start(1024,256)
 if family=='D':
    if asked:
        middle(24,'P07 FAIL',84,955)
        middle(160,'T01 REG OFF',63,948,main)
    else:
        for j in (0,1):
            text(22+j*512,79,'AB'[j],102,104,hot)
            glyph('breaker',143+j*512,26,196,hot)
            text(367+j*512,93,'E7',63,137,main)
 elif asked:
    if family=='A':
        label(45,34,'AB',61)
        text(259,34,'CELL FAIL',61,715,hot)
        text(37,158,'THERM CUT',65,949)
    elif family=='B':
        text(40,32,'P07  A+B FAIL',61,937,hot)
        text(40,154,'T01  REG OFF',61,937)
    else:
        glyph('breaker',28,51,153)
        text(226,30,'A+B FAIL',69,745,hot)
        text(226,159,'TEMP OFF',57,745)
 elif family=='A':
    for i in (0,1):
        glyph('cell',42+i*511,17,120)
        text(207+i*511,39,'AB'[i],71,131,hot)
        text(45+i*511,154,'FAULT',67,408,hot,'l',True)
 elif family=='B':
    text(36,33,'P07/CELL',63,765)
    text(36,149,'A ERR  B ERR',67,942,hot)
 else:
    for i in (0,1):
        text(42+i*516,28,'AB'[i]+'-07',56,423,main)
        text(42+i*516,133,'FAIL',92,421,hot)
 export('Cells-Inspect' if asked else 'Cells')
def exit_panel():
 start(768,256)
 if family=='D':
    glyph('hatch',15,20,196)
    text(239,58,'D01',142,496,hot)
 elif family=='A':
    glyph('hatch',12,14,226,hot)
    text(252,37,'HATCH',79,479,hot)
    text(252,159,'D-01',55,467)
 elif family=='B':
    label(31,86,'D01',73)
    text(267,86,'HATCH',73,367)
    glyph('hatch',639,58,125,hot)
 else:
    text(37,75,'D-01',103,448,hot)
    glyph('hatch',499,10,231)
 export('Hatch')
# Shared numberless glass thermometer. Coordinates follow the 100-unit visor drawing.
def thermometer(x,y,z,cap,trend):
 def path(points,w,c=main):
    line([(x+a*z,y+b*z) for a,b in points],w*z,c)
 def arc(cx,cy,r,from_deg,to_deg):
    return [(cx+r*cos(t*pi/180),cy+r*sin(t*pi/180)) for t in [from_deg+(to_deg-from_deg)*j/48 for j in range(49)]]
 path([(43,82)]+arc(50,10,7,180,360)+[(57,82)]+arc(50,89.14,10,-45.57,225.57),2.35)
 path(arc(50,89,3,0,360),6)
 if cap is not None:
    path([(50,89),(50,cap)],5.7)
    path([(47,cap),(53,cap)],3.7,hot)
 for xx in (20,27,34):
    path([(xx+1.4*sin(j*pi/10),4+j*.75) for j in range(21)],2.35)
 glyph('snow',x+z*14,y+z*76,24*z)
 for j in range(abs(trend)):
    mid=50+10*(j-(abs(trend)-1)/2)
    a=4 if trend>0 else -4
    path([(19,mid+a),(27,mid-a),(35,mid+a)],3.5,hot)
def wrist(i,cap=45,trend=-2,name=None):
 start(960,576)
 level=[148,50,20,0][i]
 # Wrist hardware keeps the same fill arc, trend position and reserves.
 for j in range(30):
    pts=[]
    for k in range(5):
        ang=(153+(j+(k*.19 if family!='C' else k*.25))*7.8)*pi/180
        pts.append((292+236*cos(ang),257+202*sin(ang)))
    if family in 'BD':
        x,y=pts[1]
        box(x-8,y-9,16,18,hot if j<round(level*30/200) else 55)
    else:line(pts,17 if family!='C' else 12,hot if j<round(level*30/200) else 55)
 text(291,119,['O2','O2','O2','O2'][abc],40,210,main,'c')
 text(264,186,f'{level:03}',106,318,hot,'c')
 text(438,234,'L',54,60,main)
 text(292,373,'24.8 L/MIN' if level else '0.0 L/MIN',46,453,main,'c')
 if family=='A':
    thermometer(570,33,5,cap,trend)
 else:
    glyph('heat',770,4,104)
    glyph('snow',768,460,107)
    box(801,124,41,321,54)
    box(806,263,31,182,main)
    box(791,253,61,13,hot)
    for j in (0,1):line([(669,250+j*39),(703,280+j*39),(737,250+j*39)],11,hot)
 if i:
    text(293,462,['','O2 LOW','CRITICAL','O2 EMPTY'][i],56,522,hot,'c',i>=2 and family!='D')
 else:
    text(293,475,['SUIT 07','S07','S-07','SU-07'][abc],38,333,dim,'c')
 export(name or ['Wrist','Low','Critical','Empty'][i])
def log(i):
 start(942,408)
 titles=[['BUS LOSS','O2 FILL','MAN SVC'],['P07/FAIL','F03/INHIB','M02/SVC'],['PWR LOW','FILL CUT','FAB-02'],['P07 LOSS','F03 FAIL','M02 STOP']][abc]
 lines=[
 ['CELLS FAILING. NEED THE FABRICATOR','BEFORE THE POD GOES DARK.','EMERGENCY KIT AFT, PORT SIDE.'],
 ['EMPTY HOUSING. I COULD MAKE A CASSETTE','IF I CAN GET THE FABRICATOR RUNNING.'],
 ['I NEED RAW STOCK. CHECK THE ICE','OUTSIDE THE POD. THERE SHOULD BE','A SCANNER IN THE LOCKER.']][i]
 if family=='D':
    text(32,31,'REC 07',35,338)
    text(906,31,titles[i],36,491,hot,'r')
 elif family=='A':
    label(36,34,'LOG',33)
    text(160,34,titles[i],33,534,hot)
    text(904,34,'07',33,c=dim,anchor='r')
 elif family=='B':
    text(33,33,'> LOG.07',31,324)
    text(902,33,titles[i],31,482,hot,'r',True)
 else:
    text(35,28,'07 / '+titles[i],40,826,hot)
 for j,row in enumerate(lines):
    text(32,127+j*53,row,25,877,main)
 text(35,340,'[LT] CLOSE' if i==1 else '[L] CLOSE',25,367,main)
 text(900,340,'LIVE',25,180,dim,'r')
 export(['Log','Log-Filter','Log-Repair'][i])
if __name__=='__main__':
 for abc,family in enumerate('ABCD'):
  folder=root/family
  folder.mkdir(exist_ok=True)
  for i in range(4):
     timer(i)
     wrist(i,[45,64,74,80][i],[-2,-1,-3,0][i])
  for i in range(2):
     filtration(i)
     cells(i)
  fab()
  exit_panel()
  for i in range(3):log(i)
 # Contact sheet of face-on projected dimensions. No packaged scene is edited.
 from PIL import ImageFont
 paper=Image.new('RGB',(1280,720),'#11191b')
 pen=ImageDraw.Draw(paper)
 def legend(x,y,st,size=16):
  face=ImageFont.truetype(str(root.parents[1]/'Carryover/Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf'),size)
  pen.text((x,y),st,font=face,fill='#bdd3c7')
 legend(20,14,'ER / 07      720p     •     APPARENT SIZE AT 100%     /     FLAT PROJECTION',20)
 for j,(name,width,y,lab) in enumerate([('Clock',146,111,'CLOCK  3.63 m'),('Filter',195,205,'FILTER  1.70 m'),('Fabricator',218,346,'FAB  1.30 m'),('Cells',242,502,'CELLS  1.30 m'),('Hatch',104,624,'DECK  1.51 m')]):
  legend(20,y+7,lab)
  for k,letter in enumerate('ABCD'):
     x=285+k*274
     if j==0:legend(x,63,letter,21)
     face=Image.open(root/letter/(name+'.png'))
     paper.paste(face.resize((width,round(width*face.height/face.width)),Image.Resampling.LANCZOS),(x-width//2,y))
 legend(20,682,'Station distances measured to display face. The hatch is shown from directly overhead. No engine bloom or perspective.')
 paper.save(root/'Scale.png')
