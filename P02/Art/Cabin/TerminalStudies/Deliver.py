"""Offline plate separations for the selected instrument artwork."""
from PIL import Image
import csv
import Studies as art
from Instruments import visor,states
root=art.root/'Delivery'
for sub in ['Faces','Icons','Layers']:(root/sub).mkdir(parents=True,exist_ok=True)
rows=[]
pending=[]
draw=art.text
icon=art.glyph
def write(folder,name,source=None):
    mask=(source if source is not None else art.im).resize((art.W,art.H),Image.Resampling.LANCZOS)
    assert mask.getbbox(),name
    white=Image.new('RGBA',mask.size,'white')
    white.putalpha(mask)
    white.save(root/folder/(name+'.png'))
def record(x,y,st,h,w=0,c=art.main,anchor='l',inv=False):
    adv=min(.94*h,(w or 99999)/len(st))
    left=x-{'c':.5,'r':1,'l':0}[anchor]*adv*len(st)
    assert left>=0 and left+len(st)*adv<=art.W and y+h<=art.H
    pending.append([st,x,y,h,w,anchor,round(adv,4),int(inv),c])
    draw(x,y,st,h,w,c,anchor,inv)
def save(name):
    write('Faces',name)
    rows.extend([[name,art.W,art.H]+r for r in pending])
    pending.clear()
art.export=save
art.text=record
def select(f):
    art.family=f
    art.abc='ABCD'.index(f)
select('B')
for i,title in enumerate(['Clock','Reserve','Trip','Zero']):
    art.timer(i)
    if i<3:
        art.box(0,120,1080,216,0)
        write('Layers',title+'-Header')
select('C')
art.fab()
art.box(0,330,896,174,0)
write('Layers','Fabricator')
for i in (0,1):art.cells(i)
select('D')
art.exit_panel()
select('A')
for i in (0,1):art.filtration(i)
for i in range(3):art.log(i)
art.box(140,0,640,110,0)
art.box(0,110,942,210,0)
art.box(0,320,580,88,0)
write('Layers','Log')
for name,i,cap,trend,temp in states:
    art.wrist(i,cap,trend,'Wrist-'+name)
    visor(name,i,cap,trend,temp,sharp=True)
    save('Visor-'+name)
with (root/'Fields.csv').open('w',newline='') as f:
    w=csv.writer(f)
    w.writerow(['Face','Width','Height','Text','AnchorX','Top','CapHeight','WidthLimit','Align','Advance','Inverse','Ink'])
    w.writerows(rows)
for sym,n in [('a','OreLeft'),('b','OreRight'),('slot','EmptySeat'),('filter','Cassette'),('breaker','OpenContact'),('hatch','Deck'),('heat','Heat'),('snow','Snow')]:
    art.start(256,256)
    icon(sym,0,0,256,255)
    write('Icons',n)
# Glass art uses a shared 100-unit space sampled at 5x.
art.start(500,500)
art.thermometer(0,0,5,None,0)
write('Layers','Tube')
for direction,slope in [('Up',1),('Down',-1)]:
    art.start(100,60)
    art.line([(10,30+slope*20),(50,30-slope*20),(90,30+slope*20)],17.5,255)
    write('Layers','Trend'+direction)
# Check the export channels and lettering coverage.
fields=list(csv.DictReader((root/'Fields.csv').open()))
available={chr(int(r['Codepoint'])) for r in csv.DictReader((root/'Type/Metrics.csv').open()) if r['Face']=='Panel'}
assert not (set(''.join(r['Text'] for r in fields))-available)
assert len(list((root/'Faces').glob('*.png')))==27
for f in root.glob('*/*.png'):
    if f.name=='Proof.png':continue
    with Image.open(f) as im:
        assert im.mode=='RGBA' and im.getchannel('A').getbbox(),f
        assert im.getchannel('A').getextrema()[0]==0,f
print('All 27 face masks and live fields checked. All sample text has glyphs.')
