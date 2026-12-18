from pathlib import Path
from PIL import Image
d=Path(__file__).resolve().parent
def frame(action,i):
    return Image.open(d/'Frames'/f'Tool_{action}{i:02}.png').convert('RGB')
clips=[];timing=[]
for action,end in [('Take',22),('Swap',36),('Stow',18)]:
    for i in range(0,end+1,2):
        clips.append(frame(action,i))
        timing.append(790 if i==end else (34 if i%6==0 else 33))
clips[0].save(d/'Sequence.webp',save_all=True,append_images=clips[1:],duration=timing,quality=92,loop=0)
out=Image.new('RGB',(1284,360),(16,42,47))
out.paste(frame('Take',22))
out.paste(frame('Swap',36),(644,0))
out.save(d/'Proof.jpg',quality=95)
