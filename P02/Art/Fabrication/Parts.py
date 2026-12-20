"""Run in background Blender with factory settings. One unit = 0.5 mm."""
import bpy as b
from pathlib import Path
from mathutils import Vector

root = Path(__file__).resolve().parent
b.ops.wm.read_factory_settings(use_empty=True)
s = b.context.scene
s.unit_settings.scale_length = .0005
s.render.engine = 'CYCLES'
s.cycles.samples = 20
s.cycles.use_denoising = True
s.render.film_transparent = True
s.render.resolution_percentage = 100
s.render.resolution_y = 320
s.render.image_settings.color_mode = 'RGBA'
s.world = b.data.worlds.new('Soft fill')
s.world.color = (.35,.42,.50)

def finish(name, rgb, metal=.2, rough=.36):
    m = b.data.materials.new(name)
    m.use_nodes = True
    shader = m.node_tree.nodes.get('Principled BSDF').inputs
    shader['Base Color'].default_value = (*rgb,1)
    shader['Metallic'].default_value = metal
    shader['Roughness'].default_value = rough
    return m

alloy = finish('Ceramic white',(.67,.73,.69),.42)
carbon = finish('Carbon felt',(.085,.115,.13),0,.86)
seal = finish('Elastomer',(.013,.023,.028),0)
steel = finish('Brushed steel',(.32,.4,.42),.85)
mint = finish('Sea glass',(.12,.76,.57))
gold = finish('Contact',(.94,.45,.08),.75)
orange = finish('Rescue amber',(.98,.31,.025))
slate = finish('Petrol enamel',(.037,.095,.12))

def attach(obj,name,mat,r=0):
    obj.name = name
    obj.parent = part
    obj.data.materials.append(mat)
    if r:
        bevel = obj.modifiers.new('Edge radius','BEVEL')
        bevel.width, bevel.segments = r,4
        obj.modifiers.new('Normals','WEIGHTED_NORMAL')
    return obj

def plate(name,x,y,z,w,h,d,mat,r=2,clip=0):
    ring = [(-w/2,-h/2),(w/2,-h/2),(w/2,h/2-clip)]
    if clip:
        ring.append((w/2-clip,h/2))
    ring.append((-w/2,h/2))
    n = len(ring)
    mesh = b.data.meshes.new(name)
    mesh.from_pydata([(u,v,t) for t in (-d/2,d/2) for u,v in ring],[],
        [tuple(reversed(range(n))),tuple(range(n,2*n))]+
        [(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)])
    obj = b.data.objects.new(name,mesh)
    s.collection.objects.link(obj)
    obj.location = x,y,z
    return attach(obj,name,mat,r)

def mark(label,x,y,z,size,mat):
    b.ops.object.text_add(location=(x,y,z))
    t = attach(b.context.object,label,mat).data
    t.align_x = t.align_y = 'CENTER'
    t.body,t.size,t.extrude = label,size,.25

def insert(x):
    plate('Seal',x,0,13,266,182,26,seal,8)
    plate('Core',x,0,22,250,168,19,slate,5)
    for i in range(-9,10):
        plate('Fold',x+i*12,0,32,10,135,10,carbon,1).rotation_euler.y = .7854
    for sign in (-1,1):
        plate('Bond',x,sign*70,34,246,17,14,mint,4)
        plate('Guard',x+sign*119,0,34,10,130,14,steel)
    plate('Band',x,0,41,42,174,6,alloy)
    mark('M',x,0,44,32,slate)
    for y in (-62,62):
        plate('Index',x,y,44,26,6,2,slate,.5)

def aim(obj):
    obj.rotation_euler = (-obj.location).to_track_quat('-Z','Y').to_euler()

for pos,power,size in [((-300,400,500),570000,380),((440,80,220),210000,230),((0,-360,250),95000,300)]:
    b.ops.object.light_add(type='AREA',location=pos)
    lamp = b.context.object
    lamp.data.energy,lamp.data.size = power,size
    aim(lamp)

s.view_settings.exposure = 2.4
b.ops.object.camera_add(location=(0,-340,1500))
s.camera = b.context.object
s.camera.data.type = 'ORTHO'
s.camera.data.clip_end = 5000
aim(s.camera)
for name,width in [('Medium',320),('Cassette',640)]:
    part = b.data.objects.new(name,None)
    s.collection.objects.link(part)
    if name == 'Medium':
        insert(0)
    else:
        plate('Base',-22,0,-13,473,206,38,slate,8,48)
        plate('Gasket',-22,0,6,478,210,9,seal,3,48)
        plate('Lid',-22,0,19,475,208,24,alloy,6,48)
        plate('Well',-91,0,31,282,192,8,steel,4)
        insert(-91)
        for ob in part.children:
            if ob.name.split('.')[0] in ('Seal','Core','Fold','Bond','Guard','Band','M','Index'):
                ob.location.z += 33
        plate('Latch',-262,0,6,41,156,74,orange,7)
        for y in range(-50,51,10):
            plate('Grip',-262,y,43,27,5,4,seal,1)
        plate('Connector',235,0,0,64,80,42,seal,5)
        for y in (-26,0,26):
            plate('Terminal',243,y,18,55,12,12,gold)
        plate('Badge',116,0,32,106,160,8,slate,4)
        mark('O2',116,30,36,57,mint)
        mark('F-01',116,-14,36,32,alloy)
        for i in range(11):
            plate('Code',81+i*7,-49,36,2+i%3,20,1,alloy,.3)
        for y in (-81,50):
            for radius,z,mat in [(10,31,seal),(8,33,steel)]:
                b.ops.mesh.primitive_cylinder_add(vertices=32,radius=radius,depth=4,location=(189,y,z))
                attach(b.context.object,'Fastener',mat,1)
            plate('Slot',189,y,35,12,3,1,seal,.4)
    s.camera.data.ortho_scale = s.render.resolution_x = width
    s.render.filepath = str(root/(name+'.png'))
    b.ops.render.render(write_still=True)
    if name == 'Medium':
        part.location.x = -520
s.render.filepath = '//Cassette.png'
b.context.preferences.filepaths.save_version = 0
b.ops.wm.save_as_mainfile(filepath=str(root/'Parts.blend'))
