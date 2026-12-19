"""Blender background check of exported arm continuity and contact."""
from pathlib import Path
import bpy as b
from mathutils import Vector
from math import degrees, acos

s = b.context.scene
s.render.fps = 60
b.ops.import_scene.gltf(filepath=str(Path(__file__).with_name('Gather.glb')))
rig = next(o for o in s.objects if o.type=='ARMATURE')
assert tuple(rig.animation_data.action.frame_range)==(0,56)
points, angles, previous = [], [], {}
for f in range(57):
    s.frame_set(f)
    for name in ('Bicep_L','Forearm_L','Hand_L','WatchLED'):
        m = rig.matrix_world @ rig.pose.bones[name].matrix
        q = m.to_quaternion()
        if f:
            angles.append(degrees(2*acos(min(1,abs(q.dot(previous[name]))))))
        previous[name] = q
        if name=='Hand_L':
            points.append(m @ Vector((.064,-.006,0)))
assert abs(points[24].x)+abs(points[24].z)<.001
assert (points[0]-points[-1]).length<.001
assert all(points[f].x<points[f+1].x for f in range(16,31))
delta = max((a-2*b+c).length for a,b,c in zip(points,points[1:],points[2:]))
print('Peak joint step in degrees',max(angles),'peak palm velocity change in mm/frame',1000*delta)
assert max(angles)<5 and delta<.009
