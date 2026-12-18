from pathlib import Path
import bpy as b, math,sys
from mathutils import Vector as V
d=Path(__file__).resolve().parent
assert b.app.background and not b.data.filepath
b.ops.wm.open_mainfile(filepath=str(d/'Handling.blend'))
s=b.context.scene
r=s.objects['Diver']
before=set(s.objects)
b.ops.import_scene.gltf(filepath=str(d.parent/'Stores/Scanner.glb'))
scan=[o for o in s.objects if o not in before and o.type=='MESH']
for o in scan:print(o.name, o.dimensions[:], o.location[:])
for key in ('Faceplate','Helmet'):s.objects[key].visible_camera=False
cam=s.camera
cam.location=(0,0,0)
cam.rotation_euler=V((0,1,0)).to_track_quat('-Z','Y').to_euler()
cam.data.type='PERSP'
cam.data.angle=math.radians(78)
s.cycles.samples=3
s.render.resolution_x=640
s.render.resolution_y=360
for action,last in [('Tool_Swap',36),('Tool_Take',22),('Tool_Stow',18)]:
    r.animation_data.action=b.data.actions[action]
    for f in range(last,-1,-2):
        s.frame_set(f)
        scanning=action=='Tool_Stow' or (action=='Tool_Swap' and f>=17)
        s.objects['P01_Lamp_Grip'].hide_render=scanning
        for o in scan:
            o.hide_render=not scanning
            o.matrix_world=r.matrix_world@r.pose.bones['Lamp'].matrix
        s.render.filepath=str(d/'Frames'/f'{action}{f:02}.png')
        b.ops.render.render(write_still=True)
        if 'single' in sys.argv:quit()
