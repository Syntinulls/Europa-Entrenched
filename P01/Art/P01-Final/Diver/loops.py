"""Build review loops from the Blender reel frames, holding the two endpoints."""
from PIL import Image,ImageDraw
from pathlib import Path
out=Path(__file__).resolve().parent
src=out.parents[2]/'Verification'/'DiverClips'
sheet=Image.new('RGB',(900,630))
for i,name in enumerate(sorted(set(p.stem.split('-')[0] for p in src.glob('*.png')))):
    paths=sorted(src.glob(name+'-*.png'))
    frames=[Image.open(p).convert('RGB') for p in paths]
    times=[round(int(p.stem.split('-')[-1])*1000/60) for p in paths]
    durations=[b-a for a,b in zip(times,times[1:])]+[650]
    durations[0]+=320
    file=out/(name+'.webp')
    frames[0].save(file,save_all=True,append_images=frames[1:],loop=0,quality=90,duration=durations)
    print(name,Image.open(file).n_frames)
    x,y=i%3*300,i//3*210
    sheet.paste(frames[len(frames)//2].resize((300,188)),(x,y))
    ImageDraw.Draw(sheet).text((x,y+189),name)
sheet.save(src.parent/'Reel.jpg')

def gif(name,paths,count):
    assert len(paths)==count
    frames=[Image.open(p).convert('RGB') for p in paths]
    times=[round(i*100/15)*10 for i in range(count+1)]
    frames[0].save(out/name,save_all=True,append_images=frames[1:],loop=0,
                   duration=[b-a for a,b in zip(times,times[1:])],disposal=2)

gif('Motion.gif',sorted((src.parent/'Diver-frames').glob('kick*.png')),18)
for folder,output in [('Cabin-frames','Cabin.gif'),('Empty-frames','CabinEmpty.gif')]:
    def cabin(action):
        return sorted((src.parent/folder).glob(action+'-*.png'))
    gif(output,cabin('Walk')*2+cabin('Sprint')*2+cabin('Crouch')+
        cabin('CrouchWalk')*2+cabin('Crouch')[::-1],100)
