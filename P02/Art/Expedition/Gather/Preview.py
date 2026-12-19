"""Composite the rendered left arm over a center target for timing review."""
import sys
from pathlib import Path
from PIL import Image, ImageDraw

d = Path(__file__).resolve().parent
ore = Image.open(d.parent/'Geology/Icons/copper.png').convert('RGBA')
ore = ore.crop(ore.getbbox())
ore.thumbnail((90,90))
ground = Image.new('RGB',(800,450))
draw = ImageDraw.Draw(ground)
for r in range(480,0,-1):
    t = (1-(r/480)**2)**4
    draw.ellipse((400-r,225-r,400+r,225+r),(int(3+29*t),int(16+67*t),int(26+75*t)))
frames = []
for f in range(57):
    glove = Image.open(Path(sys.argv[1])/f'Palm{f}.png').convert('RGBA')
    view = ground.copy()
    if f<=24:
        view.paste(ore,(400-ore.width//2,225-ore.height//2),ore)
    if f==24:
        assert glove.getpixel((400,225))[3]>240
    view.paste(glove,(0,0),glove)
    ImageDraw.Draw(view).ellipse((398,223,402,227),fill='#d6ed61')
    frames.append(view)
    if f in (18,24):
        view.save(d/f'Palm{f}.png')
frames[0].save(d/'Gather.webp',save_all=True,append_images=frames[1:],
               duration=[17,16,17]*18+[17,16,850],loop=0,quality=92)
