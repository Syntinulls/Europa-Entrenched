"""Generate standalone, pod-aligned meshes with packed carryover finishes."""
from pathlib import Path
import bpy as b, bmesh, math, sys
from mathutils import Vector, Matrix
root=Path(__file__).resolve().parent
meal_only='--meal-only' in sys.argv
assert b.app.background
b.ops.wm.read_factory_settings(use_empty=True)
b.context.preferences.filepaths.save_version=0
scene=b.context.scene
with b.data.libraries.load(str(root/'../../Carryover/P01-Final/Pod/Pod.blend')) as (src,dst):
    dst.materials=['titanium','dark_alloy','ink','rubber','ochre','tread']
steel,dark,ink,seal,gold,tread=dst.materials

def bay(x,y,a):
    global base
    base=Matrix.Translation((x,y,0))@Matrix.Rotation(math.radians(a),4,'Z')
def start(n,x,f,z):
    global bm,name,pivot,mats
    name=n
    bm=bmesh.new()
    pivot=base@Vector((x,-f,z))
    mats=[]
def finish():
    bm.normal_update()
    me=b.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    for m in mats:me.materials.append(m)
    uv=me.uv_layers.new(name='UVMap')
    for p in me.polygons:
        axis=max(range(3),key=lambda i:abs(p.normal[i]))
        for k in p.loop_indices:
            a=me.vertices[me.loops[k].vertex_index].co
            uv.data[k].uv=(a[(axis+1)%3]*1.9+.53,a[(axis+2)%3]*1.9+.48)
    o=b.data.objects.new(name,me)
    scene.collection.objects.link(o)
    o.location=pivot
    return o
def block(x,f,z,w,d,h,m=dark,e=.004,bolt=0,angle=0):
    if m not in mats:mats.append(m)
    piece=bmesh.new()
    if bolt:
        bmesh.ops.create_cone(piece,cap_ends=True,segments=bolt,radius1=w/2,radius2=w/2,depth=d,matrix=Matrix.Rotation(math.pi/2,4,'X'))
    else:bmesh.ops.create_cube(piece,size=1,matrix=Matrix.Diagonal((w,d,h,1)))
    if e:bmesh.ops.bevel(piece,geom=list(piece.edges)+list(piece.verts),offset=min(e,min(w,h,d)*.4),segments=2 if e>.005 else 1,affect='EDGES')
    piece.transform(Matrix.Translation(-pivot)@base@Matrix.Translation((x,-f,z))@Matrix.Rotation(angle,4,'Y'))
    vs={v:bm.verts.new(v.co) for v in piece.verts}
    for face in piece.faces:bm.faces.new([vs[v] for v in face.verts]).material_index=mats.index(m)
    piece.free()

def tint(name,c):
    m=b.data.materials.new(name)
    m.use_nodes=True; m.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value=(*c,1)
    return m
white=tint('Enamel',(.78,.74,.59))
blue=tint('Water blue',(.035,.31,.53))
mint=tint('Optic',(.12,.84,.66))
orange=tint('Rescue',(.8,.16,.02))
bay(0,0,0)
def cyl(z,w,h,m,e=.003,x=0):
    q=len(bm.verts)
    block(x,0,0,w,h,w,m,min(e,.003),32)
    bm.verts.ensure_lookup_table()
    bmesh.ops.transform(bm,matrix=Matrix.Translation((0,0,z))@Matrix.Rotation(math.pi/2,4,'X')@Matrix.Translation((-x,0,0)),verts=list(bm.verts)[q:])
    for v in list(bm.verts)[q:]:v.co.x+=x
with b.data.libraries.load(str(root/'../../Carryover/Wear-v02/P01-Lamp.blend')) as (src,dst):dst.objects=['P01_Lamp_Grip']
lamp=dst.objects[0]
lamp.name='Lamp'
scene.collection.objects.link(lamp)
lamp.data.transform(Matrix.Rotation(math.pi/2,4,'X'))
start('Scanner',0,0,0)
for z,d,h,m in [(-.081,.057,.034,gold),(-.004,.046,.122,seal),(.063,.063,.022,steel),(.079,.076,.011,seal)]:cyl(z,d,h,m)
for i in range(10):cyl(-.056+i*.011,.049,.006,dark,.001)
block(0,0,.131,.119,.085,.099,gold,.014)
block(0,0,.1,.125,.09,.013,seal)
block(0,.042,.139,.09,.018,.062,dark)
block(0,.052,.139,.075,.008,.048,ink)
for i in range(7):block((i-3)*.009,.057,.139,.005,.003,[.011,.015,.026,.034,.02,.014,.009][i],mint,.001)
for s in (-1,1):
    block(s*.057,0,.154,.016,.094,.068,steel,.006)
    block(s*.057,.044,.154,.017,.008,.03,seal)
    for i in range(4):block(s*.065,0,.132+i*.011,.002,.05,.004,ink)
block(0,0,.182,.099,.085,.012,seal)
for x in (-.025,.025):cyl(.188,.038,.009,ink,x=x);cyl(.193,.026,.002,mint,x=x)
scanner=finish()
start('Tank',0,0,0)
for z,w,h,m,e in [(-.011,.164,.476,steel,.003),(.228,.154,.019,steel,.003),(.242,.13,.014,steel,.003),(.252,.104,.012,steel,.003),(-.225,.18,.062,seal,.009),(.114,.167,.065,gold,.002),(.25,.068,.057,dark,.006),(.281,.086,.025,steel,.004),(.309,.058,.034,gold,.004),(.329,.071,.014,seal,.004)]:cyl(z,w,h,m,e)
for z in (.171,-.14):
    cyl(z,.174,.038,seal)
    cyl(z,.176,.009,dark)
    block(0,.086,z,.048,.013,.043,steel)
    block(0,.094,z,.029,.009,.024,dark)
block(0,.081,.011,.067,.008,.099,ink)
for i in range(3):block(0,.087,.042-i*.024,.048,.005,.011,white)
block(0,.035,.277,.054,.023,.054,seal,.002,20)
block(0,.05,.277,.041,.008,.041,white,.002,20)
block(.005,.056,.281,.003,.003,.021,ink,.001,angle=.58)
tank=finish()
start('Kit',0,0,0)
block(0,0,0,.269,.104,.134,orange,.018)
block(0,0,0,.275,.024,.14,seal,.01)
for s in (-1,1):
    block(s*.103,0,0,.03,.115,.141,dark,.009)
    block(s*.103,.06,.014,.025,.01,.053,steel)
    block(s*.103,.066,.02,.017,.004,.025,ink)
    block(s*.033,0,.075,.012,.022,.029,seal)
block(0,0,.089,.079,.025,.012,seal)
for w,h in [(.09,.022),(.022,.09)]:block(0,.053+.01*w,0,w,.004,h,white,.001)
kit=finish()
for name,accent in [('Water',blue),('Food',gold)]:
    start(name,0,0,0)
    block(0,0,0,.143,.065,.146,steel,.026)
    block(0,0,0,.151,.006,.157,dark)
    for s in [-1,1]:
        for i in range(3):block(0,0,s*(.075+i*.004),.151,.012,.003,steel,.001)
    block(0,.032,0,.117,.006,.103,accent)
    block(0,.036,-.033,.116,.004,.02,ink)
    for i in range(8):block(-.043+i*.007,.039,-.033,.002+(i%3)*.001,.002,.012,white,.0005)
    if name=='Water':
        block(.04,0,.078,.037,.036,.015,ink)
        block(.04,0,.090,.045,.04,.018,accent)
        block(0,.036,.004,.04,.004,.04,white,.001,22)
        for i in range(10):block(0,.0365,.005+i*.004,.04-i*.004,.004,.005,white,.0005)
    else:
        # Food vital's 24-unit linework, slightly heavier for the one-cell render.
        def mark(path):
            # Flat enamel ribbons with continuous joins and rounded ends.
            scale=.00312
            depth=.0362 if path[0] in ((8,2),(20,22)) else .036
            points=[Vector(p) for p in path]
            tangents=[(q-p).normalized() for p,q in zip(points,points[1:])]
            def vertex(p):
                return bm.verts.new(((p.x-12)*scale,-depth,.014+(12-p.y)*scale))
            def face(vs):
                poly=bm.faces.new(vs)
                poly.material_index=mats.index(white)
                poly.normal_update()
                if poly.normal.y>0:poly.normal_flip()
            edges=[]
            for j,p in enumerate(points):
                a=tangents[max(0,j-1)]
                c=tangents[min(j,len(tangents)-1)]
                d=(a+c)/(1+a.dot(c))
                offset=Vector((-d.y,d.x))*1.07
                edges.append((vertex(p+offset),vertex(p-offset)))
            for (u,v),(w,z) in zip(edges,edges[1:]):face([u,v,z,w])
            for j,sign in [(0,1),(-1,-1)]:
                direction=tangents[j]
                normal=Vector((-direction.y,direction.x))
                cap=[vertex(points[j]+1.07*(normal*math.cos(i*math.pi/8)-direction*sign*math.sin(i*math.pi/8))) for i in range(1,8)]
                face([edges[j][0],*cap,edges[j][1]])
        mark([(4,2),(4,8),(4.25,9.75),(5,11),(6.25,11.75),(8,12),
              (9.75,11.75),(11,11),(11.75,9.75),(12,8),(12,2)])
        mark([(8,2),(8,22)])
        mark([(20,22),(20,2)])
        mark([(20,2),(18.2,3.12),(16.8,4.88),(15.8,7.28),
              (15.2,10.32),(15,14),(20,14)])
    finish()

scene.render.engine='CYCLES'
scene.cycles.samples=6
scene.cycles.use_denoising=True
scene.render.film_transparent=True
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_mode='RGBA'
scene.world=b.data.worlds.new('Soft')
scene.world.color=(.45,.5,.58)
def aim(o,pos,target):
    o.location=pos
    o.rotation_euler=(Vector(target)-Vector(pos)).to_track_quat('-Z','Y').to_euler()
b.ops.object.camera_add()
cam=scene.camera=b.context.object
cam.data.type='ORTHO'
for pos,power,color in [((-.7,-.7,1),34,(1,.9,.8)),((.9,.4,.5),50,(.67,.85,1)),((.1,-1,-.2),7,(.93,.96,1))]:
    b.ops.object.light_add(type='AREA')
    l=b.context.object
    aim(l,pos,(0,0,0))
    l.data.energy=power
    l.data.size=.85
    l.data.color=color
def render(path,w,h):
    scene.render.resolution_x=w
    scene.render.resolution_y=h
    scene.render.filepath=str(root/path)
    b.ops.render.render(write_still=True)
items={o.name:o for o in scene.objects if o.type=='MESH'}
items['Water'].data.transform(Matrix.Diagonal((1,1,.965,1)))
for name,o in items.items():
    if meal_only and name!='Food':continue
    for a in items.values():a.hide_render=a!=o
    b.context.view_layer.update()
    target=sum([Vector(v) for v in o.bound_box],Vector())/8
    aim(cam,target+Vector((.28,-1,.27)),target)
    cam.data.ortho_scale=max(o.dimensions)*1.23
    render('Icons/'+name.lower()+'.png',400,400)
for a in items.values():a.hide_render=False


def export(name,objects):
    b.ops.object.select_all(action='DESELECT')
    for o in objects:o.select_set(True)
    b.ops.export_scene.gltf(filepath=str(root/(name+'.glb')),export_format='GLB',use_selection=True,export_animations=False)
scanner.data.transform(Matrix.Rotation(-math.pi/2,4,'X'))
if not meal_only:export('Scanner',[scanner])
scanner.data.transform(Matrix.Rotation(math.pi/2,4,'X'))
bay(-.8,-3.25,90)
start('Cradle',0,-.14,1.25)
block(-.106,-.148,1.251,.015,.214,.739,steel)

block(-.217,-.15,.907,.206,.195,.055,dark,.01)
for s in (-1,1):
    block(-.217+s*.1,-.153,1.19,.013,.076,.506,seal)
    for z in (1.05,1.36):
        block(-.217+s*.1,-.098,z,.017,.05,.05,gold)
for z in (1.069,1.269):
    block(.125,-.151,z,.443,.214,.012,steel)
    block(.125,-.046,z,.446,.014,.022,dark)
    for i in (-1,1):
        block(.125+i*.172,-.038,z,.056,.005,.01,gold)
block(.192,-.155,.972,.011,.186,.181,dark)
for x in (-.045,.055,.155,.255):
    block(x,-.148,1.165,.007,.16,.18,dark)
for x in (.002,.228):
    block(x,-.235,1.44,.139,.029,.32,tread,.011)
    block(x,-.20,1.367,.045,.041,.036,seal)
    block(x,-.145,1.28,.09,.106,.008,seal)
    for s in (-1,1):
        block(x+s*.042,-.159,1.367,.014,.105,.046,steel,.005)
        block(x+s*.042,-.105,1.367,.014,.012,.046,gold)
    for i in range(4):block(x,-.217,1.558+i*.01,.091,.01,.004,seal)
rack=finish()
items['Food'].name='Meal_1'
for i in (2,3):
    o=items['Food'].copy()
    o.name='Meal_'+str(i)
    scene.collection.objects.link(o)
    items[o.name]=o
def dock(name,x,f,z,side=0):
    o=items[name]
    o.matrix_world=base@Matrix.Translation((x,-f,z))@Matrix.Rotation(side,4,'Z')
dock('Lamp',.002,-.14,1.384)
# Isolate the parked tool from the powered grip and inventory portrait.
for slot in lamp.material_slots:
    if slot.material.name.startswith(('Charge_', 'strip', 'screen')):
        parked=slot.material.copy()
        parked.name='Parked_'+slot.material.name
        slot.material=parked
        shader=parked.node_tree.nodes.get('Principled BSDF')
        for key,value in [('Emission Strength',0),('Base Color',(.024,.052,.056,1))]:
            socket=shader.inputs[key]
            for link in list(socket.links):parked.node_tree.links.remove(link)
            socket.default_value=value
dock('Scanner',.228,-.142,1.3835)
dock('Tank',-.217,-.145,1.1915)

dock('Water',.2755,-.144,.962)
dock('Kit',.046,-.142,.95)
for i,k in enumerate(('Food','Meal_2','Meal_3')):
    dock(k,.005+i*.1,-.145,1.161,math.pi/2)
b.context.view_layer.update()
objects=[rack,*items.values()]
export('Locker',objects)
b.ops.file.pack_all()
b.ops.wm.save_as_mainfile(filepath=str(root/'Locker.blend'))
with b.data.libraries.load(str(root/'../../Cabin/Models/Bays.blend')) as (src,dst):
    dst.objects=['Emergency_Locker','Locker_Door']
for o in dst.objects:scene.collection.objects.link(o)
dst.objects[1].location.z-=.76
b.context.view_layer.update()
from mathutils.bvhtree import BVHTree
trees=[BVHTree.FromPolygons([o.matrix_world@v.co for v in o.data.vertices],[p.vertices[:] for p in o.data.polygons]) for o in objects+list(dst.objects)]
for i,o in enumerate(objects):
    for j in range(i+1,len(trees)):
        if trees[i].overlap(trees[j]):print('Overlap',o.name,(objects+list(dst.objects))[j].name, [tuple(round(n,4) for n in (o.matrix_world @ o.data.polygons[q].center)) for q,r in trees[i].overlap(trees[j])[:5]])
focus=Vector((-.93,-3.25,1.24))
aim(cam,focus+Vector((2,-.22,.26)),focus)
cam.data.ortho_scale=1.01
for i,o in enumerate([o for o in scene.objects if o.type=='LIGHT']):
    aim(o,focus+Vector([(1,.1,.4),(1,-.8,.3),(.5,0,0)][i]),focus)
    o.data.energy=[8,10,1][i]
scene.world.color=(.11,.13,.16)
scene.cycles.samples=12
render('Interior.png',880,880)

