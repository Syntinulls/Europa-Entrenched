"""Offline Blender art source for the forward station and review lighting."""
import bpy as b,sys,math
from mathutils import Vector
from pathlib import Path
out=Path(__file__).resolve().parent
art=out.parents[1]
b.ops.wm.open_mainfile(filepath=str(art/'Carryover/P01-Final/Pod/Pod.blend'))
s=b.context.scene
s.frame_set(0)
b.context.preferences.filepaths.save_version=0
if 'bounds' in sys.argv:
 for o in s.objects:
    if o.type!='MESH':continue
    bounds=[o.matrix_world@Vector(pt) for pt in o.bound_box]
    a,d=[[round(fn(x),4) for x in zip(*bounds)] for fn in (min,max)]
    if (a[1]<1.45 and d[1]>.75 and d[2]>.375 and a[2]<.80 and a[0]<.6 and d[0]>.04) or (a[1]<-2.75 and d[1]>-2.9 and a[2]<.9 and d[2]>.1 and a[0]>.8):
        print('BND',o.name,a,d)
 sys.exit(0)
sharp=out.parent/'Displays/Sharp'
for o in list(s.objects):
    kind=o.name.split('.')[0]
    if kind in ('Tank locker','Locker lid','Pull','Service plate'):
        b.data.objects.remove(o,do_unlink=True)
        continue
    if o.name=='Access door':
        o.scale.z*=.38
        o.location.z=.317-.468*.38
    if o.name in ('Louver.003','Louver.004','Louver.005'):
        b.data.objects.remove(o,do_unlink=True)
        continue
    if o.name=='Catch':o.location.z=-.14
    if kind not in ('Skirt','Trunk'):continue
    o.data=o.data.copy()
    mw=o.matrix_world
    pts=[mw@v.co for v in o.data.vertices]
    axis=min(range(2),key=lambda i:max(p[i] for p in pts)-min(p[i] for p in pts))
    low=min(p.z for p in pts)
    for v,p in zip(o.data.vertices,pts):
        if kind=='Trunk':p.z=min(p.z,-.1245)
        else:
            if abs(p[axis])<.51:p[axis]-=math.copysign(.002,p[axis])
            if p.z<low+.01:p.z-=.002
        v.co=mw.inverted()@p
    o.data.update()
def material(o,m):
    o.data.materials.append(b.data.materials[m])
    mod=o.modifiers.new('Edge','BEVEL')
    mod.width=.003 if min(o.dimensions)<.03 else .009
    mod.segments=3
    mod.harden_normals=True
def box(n,p,d,m):
    b.ops.mesh.primitive_cube_add(size=1,location=p)
    o=b.context.object
    o.name=n
    for v in o.data.vertices:
        for i in range(3):v.co[i]*=d[i]
    for f in o.data.polygons:
        axes=[i for i in range(3) if abs(f.normal[i])<.5]
        for l in f.loop_indices:
            co=o.data.vertices[o.data.loops[l].vertex_index].co
            o.data.uv_layers.active.data[l].uv=tuple(.5+.97*co[i]/d[i] for i in axes)
    o.data.update()
    material(o,m)
def face(n,m,p,w,h,f,glow):
    mesh=b.data.meshes.new(n)
    uv=[(0,0),(1,0),(1,1),(0,1)]
    mesh.from_pydata([(p[0]+(u-.5)*w,p[1],p[2]+(v-.5)*h) for u,v in uv],[],[(0,1,2,3)])
    layer=mesh.uv_layers.new()
    for i,v in enumerate(uv):layer.data[i].uv=v
    obj=b.data.objects.new(n,mesh)
    s.collection.objects.link(obj)
    mat=b.data.materials.new(m)
    mat.use_nodes=True
    mesh.materials.append(mat)
    nt=mat.node_tree
    tex=nt.nodes.new('ShaderNodeTexImage')
    tex.image=b.data.images.load(str(f))
    tex.image.pack()
    shader=nt.nodes.get('Principled BSDF')
    shader.inputs['Roughness'].default_value=.67
    nt.links.new(tex.outputs[0],shader.inputs['Base Color'])
    if glow:
        nt.links.new(tex.outputs[0],shader.inputs['Emission Color'])
        shader.inputs['Emission Strength'].default_value=glow
box('Countdown rig',(.235,1.239,1.88),(1.148,.34,.397),'dark_alloy')
box('Countdown seal',(.235,1.067,1.88),(1.109,.019,.362),'rubber')
face('Display_Clock','Panel_Clock',(.235,1.054,1.88),1.08,.336,sharp/'Clock.png',1.9)
box('Kit bracket',(-.575,.985,1.366),(.817,.042,.336),'dark_alloy')
face('Guide_Supplies','Enamel_Kit',(-.575,.961,1.366),.79,.309,out/'Supplies.png',.38)
for x in (-.79,-.36):box('Guide mount',(x,1.018,1.27),(.044,.036,.056),'titanium')
for z in (1.695,2.065):
    for x in (-.314,.235,.784):
        b.ops.mesh.primitive_cylinder_add(vertices=6,radius=.009,depth=.014,rotation=(math.pi/2,0,0),location=(x,1.061,z))
        o=b.context.object;o.name='Captive screw';material(o,'titanium')
for side in (-1,1):
    for z,r,x in [(.33,.046,1.055),(.46,.032,1.055),(.59,.045,1.055),(.76,.021,1.13),(.82,.021,1.13)]:
        for y,d,k,m in [(-2.796,.060,1.27,'rubber'),(-2.780,.024,1.37,'titanium')]:
            b.ops.mesh.primitive_cylinder_add(vertices=16,radius=r*k,depth=d,rotation=(math.pi/2,0,0),location=(side*x,y,z))
            o=b.context.object;o.name='Pipe ferrule';material(o,m)
# Cartridge guide underneath the existing forward controls.
box('Filter cradle',(.318,1.202,.616),(.54,.431,.351),'dark_alloy')
box('Filter well',(.318,.982,.621),(.44,.021,.25),'rubber')
for x in (.086,.55):box('Cassette guide',(x,.941,.62),(.028,.137,.303),'ochre')
box('Filter_Socket',(.318,.928,.482),(.422,.156,.028),'titanium')
for x in (.19,.318,.446):box('Contact',(x,.958,.622),(.034,.038,.126),'ochre')
filter_mat=s.objects['Display_Filter'].data.materials[0]
img=b.data.images.load(str(sharp/'Filter.png'))
img.pack()
for node in filter_mat.node_tree.nodes:
    if node.type=='TEX_IMAGE':node.image=img
b.ops.object.select_all(action='DESELECT')
for o in s.objects:
    if o.type in ('EMPTY','MESH'):o.select_set(True)
b.ops.wm.save_as_mainfile(filepath=str(out/'Pod.blend'))
b.ops.export_scene.gltf(filepath=str(out/'Pod-R2.glb'),export_format='GLB',use_selection=True,export_animations=True,export_animation_mode='SCENE',export_force_sampling=True)
with b.data.libraries.load(str(out.parent/'Models/Bays.blend')) as (src,dst):
    dst.objects=src.objects
for o in dst.objects:
    if o and o.type=='MESH':s.collection.objects.link(o)
for name in ('Fabricator','Cells'):
    o=s.objects['Display_'+name]
    o.data.materials.clear()
    m=b.data.materials['Panel_Clock'].copy()
    next(n for n in m.node_tree.nodes if n.type=='TEX_IMAGE').image=b.data.images.load(str(sharp/(name+'.png')))
    o.data.materials.append(m)
b.ops.object.light_add(type='AREA',location=(0,-2.32,2.03))
lamp=b.context.object
lamp.data.energy=46;lamp.data.size=.86;lamp.data.color=(1,.74,.48)
lamp.rotation_euler=Vector((0,-1,-1)).to_track_quat('-Z','Y').to_euler()
s.render.resolution_y=720
s.render.image_settings.file_format='JPEG'
s.render.image_settings.quality=94
s.cycles.samples=6
b.ops.object.camera_add()
cam=s.camera=b.context.object
cam.data.clip_start=.015
for name,p,t,fov in [('Wake',(0,-2.58,1.68),(0,1,1.68),105),('Aft',(0,-1.58,1.68),(0,-3.58,1.2),105),('Service',(.02,-.42,1.68),(.02,1,1.37),101),('Open',(.14,-2.39,1.08),(-.51,-3.28,1.04),105),('Tray',(-.19,-2.74,1.08),(.72,-3.26,1.15),98)]:
    if name=='Service':
        m=s.objects['Display_Filter'].data.materials[0]
        next(n for n in m.node_tree.nodes if n.type=='TEX_IMAGE').image=b.data.images.load(str(sharp/'Filter-Inspect.png'))
    if name=='Open':
        s.objects['Locker_Door'].location.z-=.76
        s.objects['Fabricator_Tray'].location.x-=.13
    cam.location=p
    cam.rotation_euler=(Vector(t)-Vector(p)).to_track_quat('-Z','Y').to_euler()
    cam.data.lens=18/math.tan(math.radians(fov/2))
    s.render.filepath=str(out.parent/'Review'/(name+'.jpg'))
    b.ops.render.render(write_still=True)
