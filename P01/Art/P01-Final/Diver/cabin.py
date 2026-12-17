"""Render cabin poses for the art review, with a moving eye and static camera."""
import bpy as b
from mathutils import Vector as V
from pathlib import Path
from math import cos,pi
assert b.app.background and not b.data.filepath
out=Path(__file__).resolve().parent
import sys
empty='--empty-cabin' in sys.argv
cache=out.parents[2]/'Verification'/('Empty-frames' if empty else 'Cabin-frames')
cache.mkdir(exist_ok=True)
b.ops.wm.open_mainfile(filepath=str(out/('CabinEmpty.blend' if empty else 'Diver.blend')))
S=b.context.scene
cam=S.camera
rig=S.objects['Diver']
cam.location=(3 if empty else -3,1.55,-.25)
cam.rotation_euler=(V((0,-.13,-.755))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.type='ORTHO'
cam.data.ortho_scale=2.25
S.cycles.samples=3
S.render.resolution_x=420
S.render.resolution_y=568
S.render.filepath=str(cache)
b.ops.mesh.primitive_plane_add(size=10,location=(0,0,-1.68))
floor=b.context.object
floor.data.materials.append(b.data.materials['rubber'])
for v in floor.data.uv_layers.active.data:v.uv*=26
for name,steps in [('Walk',28),('Sprint',20),('Crouch',16),('CrouchWalk',36)]:
    rig.animation_data.action=b.data.actions['Cabin_'+name]
    for i in range(0,steps,2):
        S.frame_set(i*2)
        squat=.5-.5*cos(pi*i/15) if name=='Crouch' else int(name=='CrouchWalk')
        rig.location.z=-.6*squat-(.014*cos(4*pi*i/steps) if name!='Crouch' else 0)
        S.render.filepath=str(cache/f'{name}-{i:02d}.png')
        b.ops.render.render(write_still=True)
