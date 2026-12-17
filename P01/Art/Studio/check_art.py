"""Reopen P01 art in a clean background Blender session and check export fidelity."""
from pathlib import Path
import bpy as b
import math,json,struct
from mathutils import Vector
assert b.app.background and not b.data.filepath
path=Path(__file__).resolve().parents[1]
b.ops.wm.open_mainfile(filepath=str(path/'P01-Blockout.blend'))
s=b.context.scene
assert all(s.objects[k].type=='EMPTY' for k in 'start hatch_stand hatch_below water_surface strobe mineral call'.split())
assert len([c for c in s.collection.children if c.name.startswith('Route_')])==9
for o in s.objects:
    if o.type=='MESH':
        assert o.location.length<1e-5 and (o.scale-Vector((1,1,1))).length<1e-5
        if o.name=='TrunkSurface':continue
        # Reject bounding boxes within 99.8 cm square of the trunk down through the hull.
        bounds=list(zip(*o.bound_box))
        if max(bounds[2])< -1.166 or min(bounds[2])>.04:continue
        assert any(min(a)>.499 or max(a)<-.499 for a in bounds[:2]),o.name
print('Blockout anchors, segments, transforms and aperture OK',len(s.objects))
for stem in ('Lamp','Forearm'):
    b.ops.wm.read_factory_settings(use_empty=True)
    b.context.scene.render.fps=30
    with (path/('P01-'+stem+'.glb')).open('rb') as fh:
        fh.seek(12)
        size,tag=struct.unpack('<I4s',fh.read(8))
        doc=json.loads(fh.read(size))
    print('Exported mesh names',[m['name'] for m in doc['meshes']])
    assert len(doc['meshes'])==(3 if stem=='Forearm' else 1)
    assert all('bufferView' in i for i in doc['images'])
    b.ops.import_scene.gltf(filepath=str(path/('P01-'+stem+'.glb')))
    s=b.context.scene
    assert b.data.materials['ochre'].use_nodes
    assert any(i.size[0]==1254 for i in b.data.images)
    print(stem,[(o.name,tuple(round(v,4) for v in o.dimensions)) for o in s.objects])
    print('Triangles',sum(len(o.data.loop_triangles) for o in s.objects if o.type=='MESH'))
    if stem=='Lamp':
        assert all('Charge_'+str(i) in b.data.materials for i in range(1,5))
        assert s.objects['P01_Lamp_Grip'].location.length<.0001
    else:
        rig=next(o for o in s.objects if o.type=='ARMATURE')
        assert len(rig.data.bones)==2
        obj=s.objects['P01_Screen']
        assert {tuple(d.uv) for d in obj.data.uv_layers.active.data}=={(0,0),(1,0),(1,1),(0,1)}
        points=[]
        s.render.fps=30
        print('Clip',[(a.name,tuple(a.frame_range)) for a in b.data.actions])
        for f in [0,6]:
            s.frame_set(f)
            ev=obj.evaluated_get(b.context.evaluated_depsgraph_get())
            points.append(sum([ev.matrix_world@v.co for v in ev.data.vertices],Vector())/len(ev.data.vertices))
        print('Display motion',points)
        assert points[1].z>points[0].z+.1
        focal=640/math.tan(math.radians(35))
        corners=[(round(640+focal*v.x/v.y),round(360-focal*v.z/v.y)) for v in [ev.matrix_world@pt.co for pt in ev.data.vertices]]
        print('Screen corners 1280 x 720',corners)
        assert all(0<x<1280 and 0<y<720 for x,y in corners)
print('ART CHECKS PASSED')
