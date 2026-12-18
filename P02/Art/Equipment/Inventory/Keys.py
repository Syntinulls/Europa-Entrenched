"""Portable input legend art. Run with Pillow."""
from pathlib import Path
from PIL import Image,ImageFont,ImageDraw
root=Path(__file__).resolve().parent
out=root/'Keys';out.mkdir(exist_ok=True)
font=ImageFont.truetype(str(root.parents[1]/'Carryover/Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf'),48)
sheet=Image.new('RGB',(1200,360),'#13191e')
for n,key in enumerate(['LMB','RMB','Ctrl','Alt','Esc','Q','A','B','X','Y','LB','RB','RS','D-pad','Tab','Enter']):
 roundkey=key in ['A','B','X','Y','RS']
 w=96 if roundkey else max(128,round(font.getlength(key)+32))
 im=Image.new('RGBA',(w,96));d=ImageDraw.Draw(im)
 d.rounded_rectangle((3,3,w-4,92),44 if roundkey else 10,outline='white',width=5)
 d.text((w/2,46),key,font=font,anchor='mm',fill='white')
 im.save(out/(key+'.png'))
 x,y=divmod(n,6)
 sheet.paste(im,(y*200+(200-w)//2,x*120+12),im)
sheet.save(root/'Legend.png')

