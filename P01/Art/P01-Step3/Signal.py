"""Offline art review, accelerated reserve states over the existing listening study."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont,ImageFilter
import subprocess,math
root=Path(__file__).resolve().parent
art=root.parent
ff=r'C:/Program Files/Shotcut/ffmpeg.exe'
args=[ff,'-hide_banner','-loglevel','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s','960x440','-r','30','-i','-', '-i',str(art/'Audio/P01/Suit-Return-Preview-v02.wav')]
for key in ['Low','Critical','Depleted']:args+=['-i',str(root/f'Audio/Helmet-{key}.wav')]
mix=''.join(f'[{i+2}:a]pan=stereo|c0=0.65*c0|c1=0.65*c0,adelay={ms}:all=1[a{i}];' for i,ms in enumerate([3100,6600,10750]))+'[1:a][a0][a1][a2]amix=inputs=4:normalize=0:duration=first,volume=0.86[m]'
args+=['-filter_complex',mix,'-map','0:v','-map','[m]','-t','14','-c:v','libx264','-crf','16','-pix_fmt','yuv420p','-c:a','aac','-b:a','224k','-movflags','+faststart',str(root/'Signal.mp4')]
font=lambda size:ImageFont.truetype(str(art/'Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf'),size)
small,big=font(16),font(27)
rail,peak=[Image.open(root/f'Displays/Trace-{n}.png').convert('RGBA') for n in ['Rail','Peak']]
base=Image.new('RGB',(960,440),'#071116')
d=ImageDraw.Draw(base)
for y in [56,322]:d.line((32,y,928,y),'#264148')
for x,y,s in [(32,17,'ER / 07     RECOVERY SIGNAL'),(704,17,'P01    TIMING STUDY'),(32,80,'01   TWIN LAMPS'),(32,196,'02   BEARING'),(32,346,'03   HELMET'),(320,396,'ACCELERATED RESERVE TEST     /     4.4 S PING')]:d.text((x,y),s,font=small,fill='#89a6aa')
base.paste(rail,(308,190),rail)
proc=subprocess.Popen(args,stdin=subprocess.PIPE)
for frame in range(420):
 t=frame/30
 idx=sum(frame>=i for i in (66,198,330))
 a=0 if not idx else math.exp(-(frame-[66,198,330][idx-1])/12)
 im=base.copy()
 lights=Image.new('RGBA',im.size)
 d=ImageDraw.Draw(lights)
 for x in [589,667]:
  d.rounded_rectangle((x-17,89,x+17,134),5,fill=(255,165,55,int(32+223*a)))
  d.rounded_rectangle((x-10,94,x+10,129),4,fill=(255,235,182,int(240*a)))
 if idx:
  p=peak.copy()
  p.putalpha(peak.getchannel('A').point(lambda v:v*a))
  lights.alpha_composite(p,([410,492,568][idx-1],190))
 glow=lights.filter(ImageFilter.GaussianBlur(9))
 im.paste(glow,mask=glow.getchannel('A'))
 im.paste(lights,mask=lights.getchannel('A'))
 d=ImageDraw.Draw(im)
 d.text((32,110),f'{t:05.2f} s',font=small,fill='#ffc881')
 status=next((label for start,end,label in [(3.1,4.39,'OXYGEN LOW'),(6.6,8.31,'OXYGEN CRITICAL'),(10.75,11.90,'OXYGEN DEPLETED')] if start<=t<=end),'—')
 d.text((320,338),status,font=big,fill='#9cffa4')
 proc.stdin.write(im.tobytes())
proc.stdin.close()
assert proc.wait()==0
