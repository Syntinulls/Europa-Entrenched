"""Build transparent, unlabelled slot art from the Blender stills. No runtime 3D preview."""
from PIL import Image, ImageFilter, ImageOps,ImageDraw
from pathlib import Path
import csv
d=Path(__file__).resolve().parent
out=d/'Textures';out.mkdir(exist_ok=True)
items={'suit':(2,2),'helmet':(2,2),'tank':(2,3),'lamp':(1,2),'scanner':(1,2),'kit':(2,1),'food':(1,1),'water':(1,1)}
sheet=Image.new('RGB',(1280,640),'#131719')
with (d/'Textures.csv').open('w',newline='') as f:
 c=csv.writer(f);c.writerow(['ID','Source','Texture','Width','Height','ContentRect'])
 for n,(k,(u,v)) in enumerate(items.items()):
  source=(d if k in ['helmet','suit'] else d.parent/'Stores/Icons')/(k+'.png')
  image=Image.open(source).convert('RGBA')
  image=image.crop(image.getchannel('A').point(lambda a:255 if a>24 else 0).getbbox())
  size=(u*128,v*128)
  rgb=ImageOps.contain(image,(size[0]-12,size[1]-12),Image.Resampling.LANCZOS)
  plate=Image.new('RGBA',size)
  x,y=(size[0]-rgb.width)//2,(size[1]-rgb.height)//2
  plate.alpha_composite(rgb,(x,y))
  plate.save(out/source.name)
  c.writerow([k,source.relative_to(d.parent).as_posix(),'Textures/'+source.name,*size,f'{x} {y} {rgb.width} {rgb.height}'])
  xx,yy=n%4*320,n//4*320
  im=ImageOps.contain(image,(238,239),Image.Resampling.LANCZOS)
  sheet.paste(im,(xx+(320-im.width)//2,yy+(276-im.height)//2),im)
  ImageDraw.Draw(sheet).text((xx+160,yy+285),k.upper(),anchor='mm',font_size=18,fill='#edeadd')
sheet.save(d/'Items.png')
back=Image.open(d.parents[2]/'Verification/Step-02/Views/Locker-open.webp').convert('RGB').resize((1600,900)).filter(ImageFilter.GaussianBlur(13))
Image.blend(back,Image.new('RGB',(1600,900),(11,15,18)),.74).save(d/'Deck.jpg',quality=92)
for name,fill,edge in [('Empty','#0f1419af','#535b60'),('Focus','#879caa2e','#eecc89'),('Place','#79c1b330','#9ad4c6'),('Blocked','#d8695030','#ff9579'),('Reserved','#14191da0','#858e90')]:
 im=Image.new('RGBA',(128,128),fill);draw=ImageDraw.Draw(im)
 draw.rectangle((0,0,127,127),outline=edge,width=1 if name=='Empty' else 3)
 if name in ('Blocked','Place'):
  pts=[[(10,10),(28,28)],[(28,10),(10,28)]] if name=='Blocked' else [[(9,18),(17,25),(32,9)]]
  for line in pts:draw.line(line,edge,4)
 if name=='Reserved':
  for x in range(10,121,14):draw.line((x,114,x+6,114),edge,2)
 im.save(out/('Cell-'+name+'.png'))
