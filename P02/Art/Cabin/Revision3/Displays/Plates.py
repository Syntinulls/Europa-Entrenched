"""Offline artwork for the third cabin pass. Previous build inputs stay pinned."""
from pathlib import Path
from PIL import Image
import sys,csv
p=Path(__file__).resolve().parent
sys.path.insert(0,str(p.parents[1]/'TerminalStudies'))
import Studies as a
a.folder=p/'Preview'
a.family='B'
masks=p/'Sharp'
for directory in (a.folder,masks):directory.mkdir(exist_ok=True)
draw=a.text
rows=[]
def ink(name):
 m=a.im.resize((a.W,a.H),Image.Resampling.LANCZOS)
 result=Image.new('RGBA',m.size,'white')
 result.putalpha(m)
 result.save(masks/(name+'.png'))
def text(x,y,st,h,w=0,c=a.main,anchor='l',inv=False):
 if name in ('Clock','Reserve','Trip') and y==28:
    y,h=25,82
 advance=min(.94*h,(w or 9999)/len(st))
 left=x-{'l':0,'c':.5,'r':1}[anchor]*advance*len(st)
 assert left>=0 and left+advance*len(st)<=a.W and y+h<=a.H
 rows.append([name,a.W,a.H,st,x,y,h,w,anchor,round(advance,4),int(inv),c])
 draw(x,y,st,h,w,c,anchor,inv)
a.text=text
for i,name in enumerate(('Clock','Reserve','Trip')):
 a.timer(i)
 a.box(0,128,1080,208,0)
 ink(name+'-Header')
for i,name in enumerate(('Filter','Filter-Inspect')):
 a.start(896,504)
 a.label(50,41,'O2',53)
 text(182,41,'FILT',53)
 text(856,41,'F-03',53,c=a.dim,anchor='r')
 a.glyph('slot' if i else 'filter',28,142,309)
 if i:
    text(370,160,'NO',82,457,a.main)
    text(370,285,'FILTER',87,482,a.hot)
 else:text(357,239,'OFFLINE',80,500,a.hot)
 ink(name)
 a.export(name)
name='Cells'
a.start(1024,256)
text(38,30,'A FAIL',67,431,a.hot)
text(986,30,'B FAIL',67,431,a.hot,'r')
a.middle(164,'TEMP OFF',55,688,a.main)
ink(name)
a.export(name)
# Menu plate. The shell carries only the common marks. Text and warnings stay live.
entries=[
 ('Log','BUS LOSS',['THE CELLS ARE FAILING.','I NEED THE FABRICATOR RUNNING','BEFORE THE POD GOES DARK.']),
 ('Log-Filter','O2 FILL',['THE FILTER HOUSING IS EMPTY.','I COULD MAKE A CASSETTE IF I CAN','GET THE FABRICATOR RUNNING.']),
 ('Log-Repair','MAN SVC',['I NEED RAW STOCK. CHECK THE ICE','OUTSIDE THE POD. THERE SHOULD BE','A SCANNER IN THE LOCKER.']),
 ('Log-Water','MAN SVC',['I NEED RAW STOCK. CHECK THE ICE','OUTSIDE THE POD.'])]
for name,subject,lines in entries:
 a.start(1280,720)
 a.label(86,64,'LOG',36)
 text(1194,64,'ER / 07',28,380,a.dim,'r')
 if name=='Log':ink('Log')
 text(80,191,subject,64,1010,a.hot)
 for j,st in enumerate(lines):text(82,332+j*62,st,31,1110,a.main)
 text(84,625,'[LT] CLOSE' if name=='Log-Filter' else '[L] CLOSE',27,359)
 if name=='Log-Water':
    text(965,625,'CRITICAL',26,271,a.hot,'r',True)
    text(1196,625,'COLD',26,175,a.hot,'r')
 a.export(name)
available={chr(int(r['Codepoint'])) for r in csv.DictReader((p.parents[1]/'TerminalStudies/Delivery/Type/Metrics.csv').open()) if r['Face']=='Panel'}
assert not set(''.join(r[3] for r in rows))-available
with (p/'Fields.csv').open('w',newline='') as f:
 w=csv.writer(f)
 w.writerow(['Face','Width','Height','Text','AnchorX','Top','CapHeight','WidthLimit','Align','Advance','Inverse','Ink'])
 w.writerows(rows)
print(len(rows),'text fields verified')
