"""Render the approved sample reading as a temporary reference in the Blender study."""
import bpy as b
from mathutils import Vector as V
from pathlib import Path
from math import radians
assert b.app.background and not b.data.filepath
out=Path(__file__).resolve().parent
cache=out.parents[2]/'Verification'/'Diver-frames'
b.ops.wm.open_mainfile(filepath=str(out/'Diver.blend'))
S=b.context.scene
cam=S.camera
rig=S.objects['Diver']
rig.animation_data.action=b.data.actions['Wrist_Check']
S.frame_set(12)
for key in ('Faceplate','Helmet'):S.objects[key].visible_camera=False
scr=S.objects['P01_Screen']
material=scr.active_material.copy()
scr.active_material=material
nt=material.node_tree
tx=nt.nodes.new('ShaderNodeTexImage')
tx.image=b.data.images.load(str(out/'Screen.png'))
em=nt.nodes.new('ShaderNodeEmission')
em.inputs[1].default_value=1.55
nt.links.new(tx.outputs[0],em.inputs[0])
nt.links.new(em.outputs[0],nt.nodes.get('Material Output').inputs[0])
cam.location=(0,0,0)
cam.rotation_euler=(V((0,1,0))).to_track_quat('-Z','Y').to_euler()
cam.data.type='PERSP'
cam.data.angle=radians(70)
S.render.resolution_x=1280
S.render.resolution_y=720
S.render.filepath=str(out/'Wrist.png')
b.ops.render.render(write_still=True)
for key in ('Faceplate','Helmet'):S.objects[key].visible_camera=True
rig.animation_data.action=b.data.actions['Fin_Cruise']
cam.location=(-3,.45,.1)
cam.rotation_euler=(V((0,-.646,-.37))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.type='ORTHO'
cam.data.ortho_scale=2.92
S.cycles.samples=3
S.render.resolution_x=832
S.render.resolution_y=496
for i in range(0,36,2):
    S.frame_set(2*i)
    S.render.filepath=str(cache/f'kick{i:02d}.png')
    b.ops.render.render(write_still=True)
