"""Compose a synchronized art timing review with Pillow, then encode it.

python study.py encodes with ffmpeg and copies the audio of the previous film unchanged.
Running it inside background Blender instead mixes the sound again from Audio/Preview."""
from pathlib import Path
import sys

out=Path(__file__).resolve().parent
cache=out.parents[1]/'Verification'
temp=cache/'ImpactStudy'
temp.mkdir(exist_ok=True)
fps=30
previous,film=out/'Crossing-v6.mp4',out/'Crossing-v7.mp4'

def encode():
    import bpy
    assert bpy.app.background and not bpy.data.filepath
    scene=bpy.context.scene
    scene.frame_start=1
    scene.frame_end=390
    scene.view_settings.view_transform='Standard'
    strips=scene.sequence_editor_create().strips
    seq=strips.new_image('Impact',str(temp/'000.jpg'),1,1)
    for i in range(1,390):seq.elements.append(f'{i:03}.jpg')
    for index,cut in enumerate(('Entry','Exit')):
        strips.new_sound(cut,str(out/'Audio'/'Preview'/(cut+'.wav')),2+index,1+195*index)
    r=scene.render
    r.fps=fps
    r.resolution_x=1280
    r.resolution_y=720
    r.resolution_percentage=100
    r.image_settings.media_type='VIDEO'
    r.image_settings.file_format='FFMPEG'
    r.ffmpeg.format='MPEG4'
    r.ffmpeg.codec='H264'
    r.ffmpeg.audio_codec='AAC'
    r.ffmpeg.audio_bitrate=256
    r.ffmpeg.audio_mixrate=48000
    r.filepath=str(film)
    bpy.ops.render.render(animation=True)

def compose():
    from PIL import Image,ImageFont,ImageDraw
    import functools
    sheet=out/'Water'
    @functools.lru_cache(None)
    def font(size):
        return ImageFont.truetype(str(out.parent/'Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf'),size)
    def frames(file,size):
        with Image.open(sheet/(file+'.webp')) as im:
            seq=[]
            for i in range(im.n_frames):
                im.seek(i)
                seq.append(im.convert('RGB').resize(size))
            return seq
    orange='#ffc06b'
    green='#85efba'
    pale='#e3ece9'
    deck=Image.open(out.parent/'P01-Final/Pod/Deck18.png').convert('RGB').resize((800,500)).crop((0,25,800,475))
    deep=Image.open(cache/'P01-Playtest1/Captures/P01-05-below.png').convert('RGB').resize((800,450))
    pool=frames('Trunk',(230,230))
    wake=frames('Plumes',(384,128))
    for mode,clip,events in [
        ('Entry','Dive',[(0,'Visor closes'),(.88,'Boots hit'),(1.17,'Glass submerges'),(1.25,'Pocket closes'),(1.78,'Free swim')]),
        ('Exit','Return',[(.27,'Surface pull'),(.47,'Glass emerges'),(.72,'Boots emerge'),(1.3,'Landing'),(1.57,'Visor opens'),(2.02,'Drip tail')])]:
        down=mode=='Entry'
        poses={int(p.stem[-3:]):Image.open(p).convert('RGB').resize((384,240)) for p in (cache/'DiverClips').glob('Hatch_'+clip+'-*.png')}
        assert max(poses)==(107 if down else 121)
        art=frames('Plunge' if down else 'Exit',(800,450))
        for i in range(195):
            sec=i/fps
            pic=Image.new('RGB',(1280,720),'#081419')
            d=ImageDraw.Draw(pic)
            def label(x,y,string,pt=18,color=pale):
                d.text((x,y),string,font=font(pt),fill=color,anchor='lm')
            label(36,44,'ER / 07    +    RETURN SWIM',18,orange)
            label(390,44,('01    WATER ENTRY' if down else '02    RETURN TO DECK'),24)
            label(1064,44,f'{sec:04.2f} / 6.50 s',18,green)
            dt=sec-(1.17 if down else .47)
            if dt<0:image=deck if down else deep
            elif down or sec<1.57:image=art[min(len(art)-1,round(dt/.6*(len(art)-1)))]
            else:image=art[-1] if sec<2.02 else deck
            pic.paste(image,(36,86))
            if down and .88<=sec<1.17:
                pic.paste(pool[round((sec-.88)/.29*(len(pool)-1))],(321,196))
            pic.paste(poses[min(poses,key=lambda n:abs(n-sec*60))],(860,86))
            if down and .88<=sec<1.80:
                pic.paste(wake[min(len(wake)-1,int((sec-.88)/.92*len(wake)))],(860,328))
            label(860,485,'P01  /  STUDIO TIMING STUDY',16,orange)
            label(860,519,'Static backgrounds and pose samples',15)
            d.line((36,578,1244,578),fill='#435858',width=3)
            edge=36+int(1208*sec/6.5)
            d.line((36,578,edge,578),fill=green,width=4)
            d.ellipse((edge-5,573,edge+5,583),fill=pale)
            for j,(t,event) in enumerate(events):
                x=36+round(1208/len(events)*j)
                label(x,620,f'{t:.2f} s',16,orange if sec>=t else '#82989c')
                label(x,657,event,18,pale if sec>=t else '#82989c')
            pic.save(temp/f'{i+(0 if down else 195):03}.jpg',quality=94,subsampling=0)

def mux():
    import shutil,subprocess
    ffmpeg=shutil.which('ffmpeg') or r'C:\Program Files\Shotcut\ffmpeg.exe'
    # JPEG is full range BT.601. Convert to the limited range BT.709 of the earlier films.
    subprocess.run([ffmpeg,'-v','error','-y','-framerate',str(fps),'-i',str(temp/'%03d.jpg'),'-i',str(previous),
        '-map','0:v','-map','1:a','-vf','scale=in_color_matrix=bt601:in_range=full:out_color_matrix=bt709:out_range=limited,format=yuv420p',
        '-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-color_range','tv',
        '-c:v','libx264','-preset','slow','-crf','17','-c:a','copy','-movflags','+faststart',str(film)],check=True)

if 'bpy' in sys.modules:encode()
else:
    compose()
    mux()
