"""Run in Blender after generating Deposits.blend."""
import bpy as b
from pathlib import Path
from mathutils import Vector
root=Path(__file__).resolve().parent
b.ops.wm.open_mainfile(filepath=str(root/'Deposits.blend'))
scene=b.context.scene
cam=scene.camera
for i,name in enumerate(['CopperA','IronB','CarbonC','IceA']):
    bed=scene.objects['Bed'+'ABC'[i%3]]
    piece=scene.objects[name]
    bed.location=(0,0,0)
    piece.location=(0,0,.378-min(v.co.z for v in piece.data.vertices))
    for obj in scene.objects:
        if obj.type=='MESH':obj.hide_render=obj not in (bed,piece)
    for view,width,z in [('Full',3.16,.11),('Seat',.82,.49)]:
        cam.location=(.51,-4,4.5+z)
        cam.rotation_euler=(Vector((0,0,z))-cam.location).to_track_quat('-Z','Y').to_euler()
        cam.data.ortho_scale=width
        scene.render.filepath=str(root/(name+view+'.png'))
        b.ops.render.render(write_still=True)
