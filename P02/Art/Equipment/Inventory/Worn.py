"""Blender stills from the shipped diver mesh."""
import bpy as b
from mathutils import Vector
from pathlib import Path
d=Path(__file__).resolve().parent
b.ops.wm.read_factory_settings(use_empty=True)
b.ops.import_scene.gltf(filepath=str(d.parents[1]/'Carryover/P01-Final/Diver/Diver.glb'))
s=b.context.scene
s.render.engine='CYCLES'
s.cycles.samples=10
s.cycles.use_denoising=True
s.render.film_transparent=True
s.render.resolution_x=s.render.resolution_y=480
s.render.resolution_percentage=100
s.world=b.data.worlds.new('Studio')
s.world.color=(.24,.28,.31)
b.ops.object.camera_add()
c=s.camera=b.context.object
c.data.type='ORTHO'
for name,parts in [('helmet',['Helmet','Faceplate']),('suit',['Harness'])]:
    points=[]
    for o in s.objects:
        if o.type=='MESH':
            o.hide_render=o.name not in parts
            if not o.hide_render: points.extend(o.matrix_world@Vector(p) for p in o.bound_box)
    m=sum(points,Vector())/len(points)
    for a in s.objects:
        if a.type=='LIGHT':a.hide_render=True
    for v,power,color in [((-.8,-1.4,1.4),90,(1,.91,.78)),((1,.7,.7),120,(.65,.82,1)),((1,-1,.3),36,(1,.98,.95))]:
        b.ops.object.light_add(type='AREA',location=m+Vector(v))
        a=b.context.object
        a.data.energy=power
        a.data.color=color
        a.data.size=1.1
        a.rotation_euler=(-Vector(v)).to_track_quat('-Z','Y').to_euler()
    c.location=m+Vector((-.85,2,.42))
    c.rotation_euler=(m-c.location).to_track_quat('-Z','Y').to_euler()
    c.data.ortho_scale=.64 if name=='helmet' else .98
    s.render.filepath=str(d/(name+'.png'))
    b.ops.render.render(write_still=True)

