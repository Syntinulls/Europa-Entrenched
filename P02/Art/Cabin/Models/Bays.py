"""Generate standalone, pod-aligned meshes with packed carryover finishes."""
from pathlib import Path
import bpy as b, bmesh, math, sys
from mathutils import Vector, Matrix
root=Path(__file__).resolve().parent
assert b.app.background
b.ops.wm.read_factory_settings(use_empty=True)
b.context.preferences.filepaths.save_version=0
scene=b.context.scene
with b.data.libraries.load(str(root/'../../Carryover/P01-Final/Pod/Pod.blend')) as (src,dst):
    dst.materials=['titanium','dark_alloy','ink','rubber','ochre','tread']
steel,dark,ink,seal,gold,tread=dst.materials
def paint(name,img=None):
    m=b.data.materials.new(name)
    m.use_nodes=True
    t=m.node_tree
    p=t.nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value=(.003,.004,.004,1)
    p.inputs['Roughness'].default_value=.62
    if img:
        n=t.nodes.new('ShaderNodeTexImage')
        n.image=b.data.images.load(str(img))
        n.image.pack()
        t.links.new(n.outputs['Color'],p.inputs['Base Color'])
    return m
label=paint('Service_Stencils',root/'Stencils.png')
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
def screw(x,f,z):
    block(x,f,z,.026,.006,.026,seal,.001,12)
    block(x,f+.005,z,.018,.008,.018,steel,.001,6)
    block(x,f+.01,z,.008,.003,.008,ink,0,6)
def plate(n,x,f,z,w,h,row=None):
    start(n,x,f,z)
    mats.append(label if row!=None else paint(n.replace('Display','Panel')))
    vs=[bm.verts.new(base.to_3x3()@Vector((a*w/2,0,c*h/2))) for a,c in [(-1,-1),(1,-1),(1,1),(-1,1)]]
    bm.faces.new([vs[0],vs[1],vs[2]])
    bm.faces.new([vs[0],vs[2],vs[3]])
    me=finish().data
    for k,l in enumerate(me.loops):
        u,v=[(0,0),(1,0),(1,1),(0,1)][l.vertex_index]
        if row!=None:
            u=.5+(u-.5)*(.122 if row in (2,3) else .995)
            v=1-(row+.98-v*.96)/8
        me.uv_layers.active.data[k].uv=u,v
def louvre(x,f,z,w,count):
    for i in range(count):
        block(x,f,z-i*.028,w,.012,.016,ink)
        block(x,f+.007,z-i*.028+.007,w+.005,.015,.007,steel)
def frame(z,w,h,f):
    block(0,f-.036,z,w+.069,.063,h+.07,seal,.018)
    for sign in (-1,1):
        block(sign*(w/2+.011),f,z,.018,.022,h+.04,dark)
        block(0,f,z+sign*(h/2+.011),w+.001,.022,.018,dark)
        for s in (-1,1):screw(s*(w/2+.024),f-.003,z+sign*(h/2+.021))
def shell(n):
    start(n,0,-.18,.87)
    block(0,-.346,.87,.842,.092,1.7,dark,.025)
    for s in (-1,1):
        block(.392*s,-.165,.88,.064,.33,1.71,steel,.012)
        block(.39*s,.002,.89,.048,.031,1.64,dark,.009)
        for z in (.11,.66,1.25,1.66):screw(.39*s,.021,z)
        for z in (.21,1.49):block(.39*s,.02,z,.046,.012,.114,gold)
    block(0,-.158,1.719,.803,.324,.048,steel,.012)
    block(0,-.158,.065,.803,.324,.09,dark,.009)
    # Facing the hatch. Flush service recess with pressed strengthening ribs.
    sign=1 if n=='Emergency_Locker' else -1
    block(sign*.427,-.158,.865,.012,.237,1.42,dark,.005)
    for z in (.208,.849,1.51):
        block(sign*.435,-.158,z,.007,.225,.035,gold,.002)
        for f in (-.07,-.246):
            block(sign*.44,f,z,.005,.014,.014,steel,.001)
    for f in (-.068,-.248):
        for z in (.52,1.214):
            block(sign*.433,f,z,.011,.018,.525,steel,.004)
    for z in (.52,1.214):
        block(sign*.433,-.158,z,.011,.134,.456,seal)
        for i in range(11):
            block(sign*.439,-.158,z+.034*(i-5),.009,.116,.016,dark,.004)
# Port
bay(-.8,-3.25,90)
shell('Emergency_Locker')
for z in (.15,.849,1.654):block(0,-.183,z,.72,.307,.06,steel,.008)
block(0,-.084,.505,.695,.068,.638,tread,.012)
for s in (-1,1):
    block(s*.325,-.046,.5,.03,.035,.61,seal)
    for z in (.29,.69):screw(s*.325,-.026,z)
    block(s*.29,-.282,1.25,.05,.046,.705,dark)
for i in range(5):block((i-2)*.105,-.065,.5,.038,.063,.538,dark,.01)
finish()
start('Locker_Door',0,.005,1.25)
block(0,.005,1.25,.717,.037,.711,steel,.011)
block(0,.026,1.279,.636,.017,.53,dark,.007)
block(0,.035,1.33,.594,.02,.151,ink,.008)
for s in (-1,1):
    block(.303*s,.046,1.278,.024,.016,.509,gold)
    for z in (1.573,.952):screw(.325*s,.024,z)
    block(.132*s,.041,1.134,.047,.054,.073,gold,.008)
block(0,.062,1.135,.285,.031,.034,seal,.012)
louvre(0,.034,1.498,.342,3)
finish()
plate('Locker_Title',0,.048,1.33,.553,.101,0)
plate('Locker_Action',0,.037,1.046,.314,.048,4)
# Starboard
bay(.8,-3.25,-90)
shell('Fabricator_Housing')
block(0,-.152,1.45,.722,.278,.493,steel,.015)
frame(1.38,.576,.324,.022)
block(0,-.009,1.624,.619,.033,.087,ink)
block(0,-.137,.432,.724,.266,.596,dark,.012)
louvre(0,.003,.337,.426,6)
for s in (-1,1):
    block(.287*s,.003,.449,.078,.042,.415,steel,.009)
    for z in (.299,.595):screw(s*.287,.025,z)
    block(.328*s,-.138,.947,.057,.273,.445,seal)
    block(.326*s,-.003,.964,.041,.024,.324,gold)
    block(.242*s,-.152,.96,.027,.265,.03,dark)
    block(.19*s,-.231,1.032,.06,.091,.232,steel)
block(0,-.195,1.056,.553,.058,.048,steel)
block(.057,-.15,1.034,.112,.061,.115,dark)
block(.057,-.105,1.015,.032,.047,.068,gold)
block(0,-.125,1.154,.65,.267,.043,steel)
block(0,-.144,.79,.69,.272,.08,ink)
block(0,.001,.55,.418,.032,.133,seal)
for i in range(6):
    block(-.164+i*.066,.02,.55,.05,.042,.098,dark)
    block(-.164+i*.066,.043,.55+(-.018 if i==3 else .018),.037,.025,.033,gold if i==3 else steel)
finish()
start('Fabricator_Tray',0,0,.87)
block(0,-.111,.87,.566,.253,.059,steel,.008)
block(0,-.11,.905,.528,.215,.019,tread)
block(0,.025,.873,.582,.035,.078,gold,.01)
for i in range(14):block(-.247+.038*i,.043,.873,.02,.003,.061,ink,.0005,angle=.39)
finish()
plate('Display_Fabricator',0,.022,1.38,.576,.324)
plate('Fabricator_Title',0,.011,1.624,.594,.078,1)
# Aft
bay(0,-3.67,180)
start('Power_Bank',0,-.099,1.1)
block(0,-.16,1.05,1.083,.107,1.439,dark,.021)
block(0,-.068,1.6,.95,.107,.32,steel,.019)
frame(1.62,.64,.16,.015)
for s in (-1,1):
    block(s*.515,-.039,1.051,.064,.163,1.39,steel,.013)
    for z in (.46,.947,1.314,1.686):screw(.513*s,.043,z)
    block(.244*s,-.064,1.085,.458,.134,.686,seal,.018)
    block(.244*s,-.06,.55,.442,.129,.303,steel,.01)
    louvre(.244*s,.009,.625,.308,6)
    for z in (.824,1.34):block(.441*s,.011,z,.033,.045,.11,gold)
block(0,.001,.729,.941,.043,.04,dark)
finish()
plate('Display_Cells',0,.015,1.62,.64,.16)
for i,s in enumerate((-1,1)):
    k='AB'[i]
    x=.245*s
    start('Cell_'+k,x,.005,1.085)
    block(x,-.002,1.085,.352,.056,.593,dark,.017)
    block(x,.028,1.085,.286,.023,.516,steel,.009)
    for t in (-1,1):
        block(x+t*.12,.047,1.085,.035,.039,.46,gold,.009)
        for z in (.914,1.249):screw(x+t*.121,.07,z)
        block(x,.059,1.035+t*.115,.085,.061,.048,seal)
    block(x,.086,1.035,.042,.035,.255,gold,.012)
    block(x,.044,1.254,.133,.019,.107,ink)
    finish()
    plate('Cell_ID_'+k,x,.057,1.254,.114,.099,2+i)
b.context.view_layer.update()
def merge(name,*others):
    b.ops.object.select_all(action='DESELECT')
    b.context.view_layer.objects.active=b.data.objects[name]
    for n in (name,*others):b.data.objects[n].select_set(True)
    b.ops.object.join()
merge('Locker_Door','Locker_Title','Locker_Action')
merge('Cell_A','Cell_ID_A')
merge('Cell_B','Cell_ID_B')
merge('Fabricator_Housing','Fabricator_Title')
b.ops.object.select_all(action='DESELECT')
b.ops.file.pack_all()
b.ops.wm.save_as_mainfile(filepath=str(root/'Bays.blend'))
b.ops.export_scene.gltf(filepath=str(root/'Bays-R2.glb'),export_format='GLB',export_yup=True,export_cameras=False,export_animations=False,export_attributes=False)



