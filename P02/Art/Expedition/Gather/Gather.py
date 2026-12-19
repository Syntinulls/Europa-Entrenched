"""Bake an eye-space reach around the shoulder. Run with Blender 5.2.5."""
from pathlib import Path
import bpy as b
from mathutils import Vector, Quaternion, Matrix
from math import sqrt

d = Path(__file__).resolve().parent
b.ops.wm.open_mainfile(filepath=str(d.parents[1]/'Carryover/P01-Step3/Wrist/Diver.blend'))
s = b.context.scene
rig = s.objects['Diver']
rig.animation_data.action = b.data.actions['Inspect']
upper = rig.pose.bones['Bicep_L']
hand = rig.pose.bones['Hand_L']
def palm():
    return hand.matrix @ Vector((.064, -.006, 0))

s.frame_set(24)
origin = upper.matrix.translation
v = palm()-origin
target = Vector((0, origin.y+sqrt(v.length_squared-origin.x**2-origin.z**2), 0))
lift = v.rotation_difference(target-origin)
contact = lift @ upper.matrix.to_quaternion()
scale = upper.matrix.to_scale()
pose = {p.name:p.matrix_basis.copy() for p in rig.pose.bones}
rig.animation_data.action = None
for other in list(b.data.actions):
    b.data.actions.remove(other)
rig.animation_data.action = b.data.actions.new('Gather')
for p in rig.pose.bones:
    p.matrix_basis = pose[p.name]
    for path in ('location','rotation_quaternion','scale'):
        p.keyframe_insert(data_path=path,frame=0)
b.context.view_layer.update()

def ease(t):
    t = max(0,min(1,t))
    return t**3*(10-15*t+6*t*t)

def yaw(f):
    return -.72*ease((f-4)/32)+.72*ease((f-32)/24)

previous = None
for f in range(57):
    s.frame_set(f)
    pitch = -1.04*(1-ease(f/24)+ease((f-26)/30))
    rotation = Quaternion((0,0,1),yaw(f)-yaw(24)) @ Quaternion((1,0,0),pitch) @ contact
    upper.matrix = Matrix.LocRotScale(origin,rotation,scale)
    if previous and upper.rotation_quaternion.dot(previous)<0:
        upper.rotation_quaternion.negate()
    previous = upper.rotation_quaternion.copy()
    upper.keyframe_insert(data_path='rotation_quaternion',frame=f)
    b.context.view_layer.update()
    if f in (20,24,28):
        print('Palm',f,palm())
    if f==24:
        assert (palm()-target).length<.001

s.frame_start,s.frame_end = 0,56
b.ops.object.select_all(action='DESELECT')
rig.select_set(True)
b.context.view_layer.objects.active=rig
s.frame_set(0)
b.ops.export_scene.gltf(filepath=str(d/'Gather.glb'),export_format='GLB',use_selection=True,export_animation_mode='ACTIONS',export_force_sampling=True,export_yup=True)
for ob in s.objects:
    if ob.type=='MESH':
        ob.hide_render = ob.name not in ('Bicep_L','Forearm_L','Hand_L','P01_Wrist','P01_Screen','WatchLED')
cam=s.camera
cam.location=(0,0,0)
cam.rotation_euler=Vector((0,1,0)).to_track_quat('-Z','Y').to_euler()
cam.data.type='PERSP'
cam.data.angle=1.57079633
cam.data.clip_start=.01
s.render.film_transparent=True
s.render.resolution_percentage=100
s.render.resolution_x,s.render.resolution_y=800,450
s.render.image_settings.file_format='PNG'
s.render.image_settings.color_mode='RGBA'
s.cycles.samples=4
import tempfile
import subprocess
with tempfile.TemporaryDirectory() as frames:
  for f in range(57):
    s.frame_set(f)
    s.render.filepath=str(Path(frames)/f'Palm{f}.png')
    b.ops.render.render(write_still=True)
  subprocess.run(['python','-B',str(d/'Preview.py'),frames],check=True)
