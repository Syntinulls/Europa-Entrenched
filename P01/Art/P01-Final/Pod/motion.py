"""Small review frames using the actual sliding leaves and baked motion."""
import bpy as b
from mathutils.bvhtree import BVHTree
from mathutils import Vector
from pathlib import Path
import json,struct
out=Path(__file__).resolve().parent
with (out/'Pod.glb').open('rb') as fh:
    fh.seek(12)
    length,tag=struct.unpack('<I4s',fh.read(8))
    doc=json.loads(fh.read(length))
    print('GLB clips',[(a['name'],len(a['channels'])) for a in doc['animations']])
    assert {'Hatch_Port','Hatch_Starboard','mineral','strobe','water_surface','call','start','hatch_stand','hatch_below'} <= {n.get('name') for n in doc['nodes']}
    assert all('bufferView' in n for n in doc['images'])
    print('Animated',set(doc['nodes'][c['target']['node']]['name'] for a in doc['animations'] for c in a['channels']))
assert b.app.background
b.ops.wm.open_mainfile(filepath=str(out/'Pod.blend'))
s=b.context.scene
leaves=[s.objects['Hatch_'+name] for name in ('Port','Starboard')]
def surface(o):
    return BVHTree.FromPolygons([o.matrix_world@p.co for p in o.data.vertices],
                                [tuple(f.vertices) for f in o.data.polygons])
fixed={}
for o in s.objects:
    if o in leaves or o.type!='MESH':continue
    bounds=[o.matrix_world@Vector(p) for p in o.bound_box]
    if min(v.z for v in bounds)>.005 or max(v.z for v in bounds)<-.093:continue
    fixed[o.name]=surface(o)
for t in range(97):
    s.frame_set(t//8,subframe=(t%8)/8)
    a,c=[surface(o) for o in leaves]
    assert not a.overlap(c),t
    for sign,leaf,tree in zip((-1,1),leaves,(a,c)):
        x,y,z=leaf.location
        assert abs(y)<1e-6 and (abs(x)<1e-6 if t<=24 else abs(z+.014)<1e-6),t
        assert -.014001<=z<=.000001 and -.000001<=sign*x<=.516001,t
        for n,other in fixed.items():
            assert not tree.overlap(other),(t,leaf.name,n)
        if t==96:assert abs(sign*x-.516)<1e-6
print('97 positions clear per leaf, tested every 1/240 second against',len(fixed),'fixed meshes')
s.frame_set(12)
for o in s.objects:
    if o.type!='MESH' or o.name=='TrunkSurface':continue
    bounds=list(zip(*(o.matrix_world@__import__('mathutils').Vector(c) for c in o.bound_box)))
    if min(bounds[2])>.04 or max(bounds[2])< -1.166:continue
    # The outer frame has been joined. Test its individual faces.
    if any(min(a)>.499 or max(a)<-.499 for a in bounds[:2]):continue
    for f in o.data.polygons:
        coords=list(zip(*(o.matrix_world@o.data.vertices[i].co for i in f.vertices)))
        if min(coords[2])>.04 or max(coords[2])< -1.166:continue
        assert any(min(a)>.499 or max(a)<-.499 for a in coords[:2]),o.name
print('One metre opening clear to tolerance')
frames=out.parents[2]/'Verification/PodFrames'
frames.mkdir(exist_ok=True)
s.cycles.samples=3
s.render.resolution_percentage=55
for f in range(13):
    s.frame_set(f)
    s.render.filepath=str(frames/('%02d.png'%f))
    b.ops.render.render(write_still=True)
