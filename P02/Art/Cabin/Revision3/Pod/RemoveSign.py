"""Remove the wayfinding sign only. Preview camera and materials are transient."""
import bpy as b,math
from pathlib import Path
from mathutils import Vector
out=Path(__file__).resolve().parent
cabin=out.parents[1]
b.ops.wm.open_mainfile(filepath=str(cabin/'Pod/Pod.blend'))
b.context.preferences.filepaths.save_version=0
s=b.context.scene
s.frame_set(0)
for name in ('Guide_Supplies','Guide mount','Guide mount.001','Kit bracket'):
    obj=s.objects[name]
    mesh=obj.data
    b.data.objects.remove(obj,do_unlink=True)
    if not mesh.users:b.data.meshes.remove(mesh)
b.data.materials.remove(b.data.materials['Enamel_Kit'])
b.ops.object.select_all(action='DESELECT')
for o in s.objects:
    if o.type in ('MESH','EMPTY'):o.select_set(True)
b.ops.wm.save_as_mainfile(filepath=str(out/'Pod-R3.blend'))
b.ops.export_scene.gltf(filepath=str(out/'Pod-R3.glb'),export_format='GLB',use_selection=True,export_animations=True,export_animation_mode='SCENE',export_force_sampling=True)
# Camera and light match the R2 waking view.
for name in ('Clock','Filter'):
    mat=s.objects['Display_'+name].data.materials[0]
    texture=next(n for n in mat.node_tree.nodes if n.type=='TEX_IMAGE')
    texture.image=b.data.images.load(str(out.parent/'Displays/Preview'/(name+'.png')))
b.ops.object.light_add(type='AREA',location=(0,-2.32,2.03))
lamp=b.context.object
lamp.data.energy=46;lamp.data.size=.86;lamp.data.color=(1,.74,.48)
lamp.rotation_euler=Vector((0,-1,-1)).to_track_quat('-Z','Y').to_euler()
s.render.resolution_y=720
s.render.image_settings.file_format='JPEG'
s.render.image_settings.quality=96
s.cycles.samples=12
b.ops.object.camera_add(location=(0,-2.58,1.68))
cam=s.camera=b.context.object
cam.data.clip_start=.015
cam.rotation_euler=Vector((0,1,0)).to_track_quat('-Z','Y').to_euler()
cam.data.lens=18/math.tan(math.radians(105/2))
s.render.filepath=str(out/'Wake.jpg')
b.ops.render.render(write_still=True)
