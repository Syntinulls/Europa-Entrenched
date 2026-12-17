import bpy as b
from pathlib import Path
from mathutils import Vector
base=Path(__file__).parent
assert b.app.background
b.ops.wm.read_factory_settings(use_empty=True)
for file in ('Barrens','Inclusion'):
    b.ops.import_scene.gltf(filepath=str(base/(file+'.glb')))
s=b.context.scene.objects
for name,v in dict(start=(0,-2.58,0),hatch_stand=(0,-.96,0),hatch_below=(0,0,-2.225),water_surface=(0,0,-.925),strobe=(.66,.73,-.795),mineral=(-1.6,54,.12),call=(27,105,-30)).items():
    assert (s[name].matrix_world.translation-Vector(v)).length<.00001
assert (s['Loose_Silicate'].matrix_world.translation-s['mineral'].matrix_world.translation).length<.00001
for k in range(9):
    a=s['IceNear_skin' if k==0 else 'Route_%02d_skin'%(k-1)]
    c=s['Route_%02d_skin'%k]
    def edge(obj):return {tuple(round(x,4) for x in (obj.matrix_world@v.co)) for v in obj.data.vertices if abs((obj.matrix_world@v.co).y-27*k)<.0001}
    assert len(edge(a))==57 and edge(a)==edge(c)
for o in s:
    if o.type=='MESH':assert len(o.data.uv_layers)>0
print('7 anchors / 9 roof joins / prop pivot / UVs OK,',sum(len(o.data.loop_triangles) for o in s if o.type=='MESH'),'triangles')
print('Maps:',[(i.name,tuple(i.size)) for i in b.data.images])
