"""Transparent Blender foreground for the instrument fit study."""
import bpy as b
from mathutils import Vector
from math import radians
from pathlib import Path
root=Path(__file__).resolve().parent
assert b.app.background
b.ops.wm.open_mainfile(filepath=str(root/'Diver/Diver.blend'))
s=b.context.scene
cam=s.camera
cam.location=(0,0,0)
cam.rotation_euler=Vector((0,1,0)).to_track_quat('-Z','Y').to_euler()
cam.data.type='PERSP';cam.data.angle=radians(70)
s.objects['Diver'].animation_data.action=b.data.actions['Lamp_Grip']
s.frame_set(0)
for n in ('Faceplate','Helmet'):s.objects[n].visible_camera=False
for o in s.objects:
    if o.type=='LIGHT':
        o.data.energy*=.46
        o.data.color=(.42,.77,1.)
s.render.film_transparent=True
s.render.image_settings.color_mode='RGBA'
s.render.resolution_x=1600;s.render.resolution_y=900
s.render.filepath=str(root/'Glass/Grip.png')
b.ops.render.render(write_still=True)
