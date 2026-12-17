"""Render additional studio loops of the delivered actions for the gallery."""
import bpy as b
from mathutils import Vector as V
from math import radians
from pathlib import Path
out=Path(__file__).resolve().parent
folder=out.parents[2]/'Verification'/'DiverClips'
folder.mkdir(exist_ok=True)
assert b.app.background
b.ops.wm.open_mainfile(filepath=str(out/'Diver.blend'))
s=b.context.scene
cam=s.camera
rig=s.objects['Diver']
scr=s.objects['P01_Screen']
scr.active_material=scr.active_material.copy()
nt=scr.active_material.node_tree
tx=nt.nodes.new('ShaderNodeTexImage')
tx.image=b.data.images.load(str(out/'Screen.png'))
light=nt.nodes.new('ShaderNodeEmission');light.inputs[1].default_value=1.3
nt.links.new(tx.outputs[0],light.inputs[0])
nt.links.new(light.outputs[0],nt.nodes.get('Material Output').inputs[0])
s.cycles.samples=2;s.render.resolution_x=576;s.render.resolution_y=360;s.render.resolution_percentage=100
import sys
requested=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
# Only the review camera sees the target. It belongs to the ice scene.
b.ops.import_scene.gltf(filepath=str(out.parent/'Ice'/'Inclusion.glb'))
target=s.objects['Loose_Silicate']
target.rotation_euler.z=radians(-90)
target.scale=(.34,)*3
target.location=(.038,.666,-.215)
for name in ('Wrist_Check','Inspect','Look_Lag','Lamp_Grip','Helmet_Seal','Helmet_Release','Hatch_Dive','Hatch_Return','Fin_Sprint'):
    if requested and name not in requested:continue
    target.hide_render=name!='Inspect'
    act=b.data.actions[name]
    rig.animation_data.action=act
    eye=name in ('Wrist_Check','Inspect','Look_Lag','Lamp_Grip')
    for k in ('Helmet','Faceplate'):s.objects[k].visible_camera=not eye
    if eye:
        cam.location=(0,0,0);aim=V((0,1,0));cam.data.type='PERSP';cam.data.angle=radians(70)
    else:
        if name.startswith('Helmet'):
            cam.location=(1.1,2.6,.21);aim=V((0,-.027,-.028));size=.78
        else:
            cam.location=(-3 if name=='Fin_Sprint' else 3,.85,.28);aim=V((0,-.68,-.57));size=3.9
        if name.startswith('Hatch_'):aim=V((0,-.54,-.76));size=4.1
        cam.data.type='ORTHO';cam.data.ortho_scale=size
    cam.rotation_euler=(aim-cam.location).to_track_quat('-Z','Y').to_euler()
    last=int(act.frame_range[1])
    step=1 if name.startswith('Helmet') else 4
    cues={'Hatch_Dive':{18,53,70,75,78},'Hatch_Return':{43,78,82,93,94}}
    indices=sorted(set(range(0,last,step))|{last}|cues.get(name,set()))
    for f in indices:
        if name=='Inspect':target.hide_render=f>=28
        s.frame_set(f)
        s.render.filepath=str(folder/(name+'-%03d.png'%f))
        b.ops.render.render(write_still=True)
        if name=='Helmet_Release' and f in (0,12,27):
            state={0:'Closed',12:'Opening',27:'Open'}[f]
            (out/f'Helmet-{state}.png').write_bytes(Path(s.render.filepath).read_bytes())
    if name=='Inspect':
        target.hide_render=False
        s.frame_set(24)
        s.render.resolution_x,s.render.resolution_y,s.cycles.samples=1280,720,6
        s.render.filepath=str(out/'Inspect.png')
        b.ops.render.render(write_still=True)
        s.render.resolution_x,s.render.resolution_y,s.cycles.samples=576,360,2
