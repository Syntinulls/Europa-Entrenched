"""Run with Blender 5 in a factory background session."""
import bpy as b, math, random
from mathutils import Vector
from pathlib import Path
root=Path(__file__).resolve().parent
out=root/'Route'
out.mkdir(exist_ok=True)
r=random.Random(404)
u=r.uniform
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene
s.world=b.data.worlds.new('ocean')
s.world.color=(.002,.013,.024)
s.world.use_nodes=True
s.world.node_tree.nodes.get('Background').inputs['Color'].default_value=(.006,.027,.039,1)
s.render.engine='CYCLES'
s.cycles.samples=5
s.cycles.use_denoising=True
s.render.resolution_x=1440
s.render.resolution_y=810
s.render.resolution_percentage=100
s.render.image_settings.file_format='PNG'
def material(name,c):
    m=b.data.materials.new('Drift_'+name)
    m.diffuse_color=(*c,1)
    m.roughness=.43
    m.use_nodes=True
    m.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=m.diffuse_color
    return m
palette=[material(n,c) for n,c in [
    ('Deep',(.043,.138,.176)),('Blue',(.135,.325,.39)),('Milk',(.40,.605,.635)),
    ('Rime',(.68,.84,.83)),('Vein',(.05,.085,.092)),('Shale',(.019,.032,.038)),
    ('Sediment',(.23,.184,.128))]]
def aim(o,at):
    o.rotation_euler=(Vector(at)-o.location).to_track_quat('-Z','Y').to_euler()
b.ops.object.camera_add()
cam=s.camera=b.context.object
def area(pos,color):
    b.ops.object.light_add(type='AREA',location=pos)
    lamp=b.context.object
    lamp.data.color=color
    aim(lamp,(0,0,0))
    return lamp
key=area((-4,-5,-4),(.78,.94,1))
rim=area((2,4,-.6),(.3,.82,1))
def render(name,span,eye,target):
    cam.location=Vector(eye)*span
    cam.data.lens=29 if name!='Emitter' else 42
    aim(cam,Vector(target)*span)
    for l,p,w in [(key,(-.38,-.6,-.52),13),(rim,(.34,.5,-.1),24)]:
        l.location=Vector(p)*span
        l.data.energy=w*span**2*(.42 if name!='Emitter' else 1)
        l.data.size=.37*span
        aim(l,Vector(target)*span)
    s.render.filepath=str(out/(name+'.png'))
    b.ops.render.render(write_still=True)
def slab(x,y,w,h,d,shear,stone=False):
    # Fracture planes follow the same shear across each group.
    base=len(v)
    poly=[(-.82,-1),(.6,-1),(1,-.57),(1,.73),(.44,1),(-.85,1),(-1,.44),(-1,-.62)]
    profile=[(a*u(.85,1.12),b*u(.88,1.13),u(-.12,.09)) for a,b in poly]
    rings=[(-.25,1),(.29,1),(.31,.99),(.66,.91),(.71,.9),(.91,.82),(1,.61)]
    for t,k in rings:
        for a,b,z in profile:
            v.append((x+w*a*k+shear*t,y+h*b*k+.08*d*t,-d*(t+z+t*.09*b)))
    def face(ids,i):
        faces.append(tuple(base+j for j in ids))
        colors.append(i)
    face(range(8),5 if stone else 1)
    for j in range(6):
        for i in range(8):
            a=j*8+i
            q=j*8+(i+1)%8
            c=([5,4,5,6,5,4] if stone else [0,2,1,3,1,2])[j]
            face((a,a+8,q+8,q),c)
    face(reversed(range(48,56)),5 if stone else 2)
import sys
from mathutils import noise
import bmesh
glacier=material('PressureIce',(.21,.37,.46))
tree=glacier.node_tree
shader=tree.nodes.get('Principled BSDF')
def texture(label):
    node=tree.nodes.new('ShaderNodeTexImage')
    node.image=b.data.images.load(str(out/(label+'.png')))
    if label!='BlueIce':node.image.colorspace_settings.name='Non-Color'
    return node.outputs[0]
tree.links.new(texture('BlueIce'),shader.inputs['Base Color'])
normal=tree.nodes.new('ShaderNodeNormalMap')
tree.links.new(texture('Relief'),normal.inputs['Color'])
tree.links.new(normal.outputs[0],shader.inputs['Normal'])
split=tree.nodes.new('ShaderNodeSeparateColor')
tree.links.new(texture('Surface'),split.inputs[0])
tree.links.new(split.outputs[1],shader.inputs['Roughness'])
tree.links.new(split.outputs[2],shader.inputs['Metallic'])
def erode(mesh,name):
    bm=bmesh.new()
    bm.from_mesh(mesh)
    # Round exposed changes of plane. Leave the narrow strata intact.
    edges=[e for e in bm.edges if e.is_manifold and e.calc_face_angle()>.45]
    bmesh.ops.bevel(bm,geom=edges,offset_type='PERCENT',offset=13,segments=3 if name=='Practice' else 2,affect='EDGES',clamp_overlap=True)
    bm.normal_update()
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    if name=='Practice':
        bmesh.ops.subdivide_edges(bm,edges=list(bm.edges),cuts=1,use_grid_fill=True)
    bm.normal_update()
    amp=.009 if name=='Practice' else .025
    for vert in bm.verts:
        co=vert.co
        orig=co.x
        co+=vert.normal*amp*noise.fractal(co*(.14/amp),.65,2.1,4)
        gap={'Practice':.48,'Ridge':1.51,'Band':1.06,'Spur':.74}[name]
        co.x=math.copysign(max(abs(co.x),gap),orig)
    bm.normal_update()
    uv=bm.loops.layers.uv.new()
    pending=[f for f in bm.faces if f.material_index]
    while pending:
        f=pending.pop()
        for e in f.edges:
            for neighbor in e.link_faces:
                if neighbor.material_index==0:
                    neighbor.material_index=7 if f.material_index==7 else 4
                    pending.append(neighbor)
    for face in bm.faces:
        face.smooth=True
        axis=max(range(3),key=lambda i:abs(face.normal[i]))
        a,c=[i for i in range(3) if i!=axis]
        for loop in face.loops:
            p=loop.vert.co
            loop[uv].uv=(p[a]/1.4,p[c]/1.4)
    for e in bm.edges:
        e.smooth=e.is_manifold and e.calc_face_angle(0)<1.12
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
for name,count,span in [] if '--small' in sys.argv else [('Practice',7,3),('Ridge',23,11),('Band',18,9),('Spur',12,7)]:
    v,faces,colors=[],[],[]
    for side in (-1,1):
        for i in range(count):
            f=i/count
            if name=='Ridge':
                x=side*(2.12+1.7*f+u(-.22,.22))
                y=(f-.5)*7+side*.8
                d=(.47+math.sin(math.pi*(f**1.8))*2.15)*(1 if side<0 else .66)
                w,h=.55,1.3
            elif name=='Band':
                x=side*(1.4+.65*f+u(0,.55))
                y=(f-.5)*6
                w,h,d=.48,1.25,u(.68,1.6)
            elif name=='Spur':
                x=side*(1.08+1.6*f)
                y=f*3.1
                w,h,d=.33,.72,.5+1.1*f
            else:
                x=side*(.65+.25*f)
                y=f*1.6-.8
                w,h,d=.16,.35,u(.13,.42)
            slab(x,y,w*u(.52,1),h*u(.42,1),d,side*d*.24,name=='Band' and i%4!=0 or name=='Ridge' and i%7==2)
            for j in range(3):
                slab(x+side*w*u(.55,1.6),y+u(-h,h),w*u(.06,.25),h*u(.18,.6),d*u(.45,1.14),side*d*.31,name=='Band' and j!=0)
    mesh=b.data.meshes.new(name)
    mesh.from_pydata(v,[],faces)
    assert not mesh.validate()
    for m in palette:mesh.materials.append(m)
    mesh.materials.append(glacier)
    for f,c in zip(mesh.polygons,colors):f.material_index=7 if c<4 else c
    erode(mesh,name)
    obj=b.data.objects.new(name,mesh)
    s.collection.objects.link(obj)
    b.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    b.context.view_layer.objects.active=obj
    b.ops.object.modifier_add(type='TRIANGULATE')
    b.ops.object.modifier_apply(modifier=obj.modifiers[0].name)
    b.ops.export_scene.gltf(filepath=str(out/(name+'.glb')),use_selection=True,export_format='GLB')
    print(name,tuple(round(c,3) for c in obj.dimensions),min(p[2] for p in v),flush=True)
    render(name,span,(.36,-1.12,-.73),(0,.13 if name=='Spur' else 0,-.076))
    if name=='Practice':
        cam.location=(.05,-1.14,-.83)
        aim(cam,(.78,-.46,-.17))
        cam.data.lens=42
        key.location=(.2,-1.1,-.55)
        key.data.energy=8
        key.data.size=.39
        aim(key,(.78,-.46,-.17))
        s.cycles.samples=16
        s.render.filepath=str(out/'Detail.png')
        b.ops.render.render(write_still=True)
        s.cycles.samples=5
        if '--trial' in sys.argv:sys.exit()
    if name=='Ridge':render('Return',10,(-.14,1.12,-.5),(0,0,-.12))
    b.data.objects.remove(obj,do_unlink=True)
if '--route' in sys.argv:sys.exit()
b.ops.import_scene.gltf(filepath=str(root.parent/'Equipment/Stores/Scanner.glb'))
s.render.film_transparent=True
render('Emitter',.29,(-.78,-.92,.48),(0,.11,-.05))
for ob in list(s.objects):
    if ob.type=='MESH':b.data.objects.remove(ob,do_unlink=True)
out=root/'Ice'
out.mkdir(exist_ok=True)
v,faces,colors=[],[],[]
outline=[(-.08,-.023),(-.044,-.053),(.051,-.047),(.08,.007),(.038,.053),(-.06,.038)]
for i,(z,k,dx,c) in enumerate([(-.035,.68,-.007,0),(-.018,1,0,1),(-.014,1,0,3),(.009,.93,.002,1),(.012,.93,.002,2),(.039,.61,.005,3)]):
    for j,(x,y) in enumerate(outline):
        v.append((x*k+dx,y*k,z+x*.1-y*.12))
        if i:
            a=(i-1)*6+j
            q=(i-1)*6+(j+1)%6
            faces.append((a,q,q+6,a+6))
            colors.append(c if j!=2 else 2)
faces.extend([tuple(reversed(range(6))),tuple(range(30,36))])
colors.extend([1,2])
mesh=b.data.meshes.new('IceLoose')
mesh.from_pydata(v,[],faces)
for mat in palette[:4]:mesh.materials.append(mat)
for f,c in zip(mesh.polygons,colors):f.material_index=c
obj=b.data.objects.new('IceLoose',mesh)
s.collection.objects.link(obj)
obj.select_set(True)
b.context.view_layer.objects.active=obj
b.ops.export_scene.gltf(filepath=str(out/'IceLoose.glb'),use_selection=True,export_format='GLB')
s.render.resolution_x=s.render.resolution_y=768
render('IceLoose',.206,(.62,-.94,.67),(0,0,0))
s.render.resolution_x=s.render.resolution_y=128
render('ice',.18,(.62,-.94,.67),(0,0,0))

