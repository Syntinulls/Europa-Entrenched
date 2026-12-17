"""Blender background art session. Extend the approved cabin without changing its source."""
import bpy as b, math,sys
from pathlib import Path
from mathutils import Vector
from math import pi,sin,cos
out=Path(__file__).resolve().parent
art=out.parents[1]
assert b.app.background
b.ops.wm.open_mainfile(filepath=str(art/'Wear-v02/P01-Blockout.blend'))
b.context.preferences.filepaths.save_version=0
s=b.context.scene
for c in list(b.data.collections):
    if c.name not in ['Pod','Waterline_NoCollision','Anchors']:
        for o in list(c.objects):b.data.objects.remove(o,do_unlink=True)
        b.data.collections.remove(c)
for o in list(s.objects):
    if o.name.startswith(('Strobe cage','Approach pilot','Filter line')):b.data.objects.remove(o,do_unlink=True)
steel,dark,ink,seal,och,amb,tread=[b.data.materials[n] for n in ('titanium','dark_alloy','ink','rubber','ochre','amber','tread')]
def collection(n):
    c=b.data.collections.new(n)
    s.collection.children.link(c)
    return c
def place(n,m,bev):
    o=b.context.object
    for c in list(o.users_collection):c.objects.unlink(o)
    group.objects.link(o)
    o.name=n
    o.data.materials.append(m)
    if bev:
        edge=o.modifiers.new('Radiused edges','BEVEL')
        edge.width=bev;edge.segments=2;edge.harden_normals=True
    return o
def box(n,p,d,m,bev=.006,angle=(0,0,0)):
    b.ops.mesh.primitive_cube_add(size=2,location=p,rotation=angle)
    o=place(n,m,bev)
    uv=o.data.uv_layers.active
    for face in o.data.polygons:
        i,j=[i for i in range(3) if abs(face.normal[i])<.5]
        for index in face.loop_indices:
            co=o.data.vertices[o.data.loops[index].vertex_index].co
            uv.data[index].uv=(.5+.495*co[i],.5+.495*co[j])
    for v in o.data.vertices:
        for i in range(3):v.co[i]*=d[i]/2
    return o
def pin(n,p,r,h,m,axis='Y',count=16):
    b.ops.mesh.primitive_cylinder_add(vertices=count,radius=r,depth=h,location=p,rotation={'X':(0,pi/2,0),'Y':(pi/2,0,0),'Z':(0,0,0)}[axis])
    return place(n,m,min(r*.12,.004))
def face(name,p,w,h,normal,up,power=0):
    m=b.data.materials.get('Panel_'+name)
    if not m:
        m=b.data.materials.new('Panel_'+name);m.use_nodes=True
        nt=m.node_tree
        tex=nt.nodes.new('ShaderNodeTexImage')
        tex.image=b.data.images.load(str(out/(name+'.png')));tex.image.pack()
        shader=nt.nodes.get('Principled BSDF')
        nt.links.new(tex.outputs[0],shader.inputs['Base Color'])
        if power:
            nt.links.new(tex.outputs[0],shader.inputs['Emission Color'])
            shader.inputs['Emission Strength'].default_value=power
    x=Vector(up).cross(Vector(normal))
    coords=[(0,0),(1,0),(1,1),(0,1)]
    data=b.data.meshes.new(name)
    data.from_pydata([Vector(p)+(u-.5)*w*x+(v-.5)*h*Vector(up) for u,v in coords],[],[(0,1,2,3)])
    uv=data.uv_layers.new()
    for i,pt in enumerate(coords):uv.data[i].uv=pt
    o=b.data.objects.new('Display_'+name,data);group.objects.link(o);data.materials.append(m)
def merge(c,n):
    b.ops.object.select_all(action='DESELECT')
    for o in c.objects:o.select_set(True)
    b.context.view_layer.objects.active=c.objects[0]
    b.ops.object.convert(target='MESH')
    b.ops.object.join()
    o=b.context.object;o.name=n
    b.ops.object.transform_apply(location=True,rotation=True,scale=True)
    return o
# Retract the deck plates into pockets between the tread and lower hull.
for o in s.objects:
    if o.name.startswith(('Starboard deck','Fwd side','Trunk.','Trunk')):
        if o.name=='TrunkSurface':continue
        if o.name.startswith('Trunk') and abs(sum(v.co.x for v in o.data.vertices)/len(o.data.vertices))<.4:continue
        for v in o.data.vertices:
            if v.co.z>-.01:v.co.z=-.084
group=collection('Hatch cheeks')
for side in (-1,1):
    box('Pocket roof',(side*.865,0,-.005),(.73,1.03,.01),tread,.002)
    for ya,yb in ([(-4,-.515),(.515,1.5)] if side==1 else [(-1.08,-.515),(.515,1.5)]):
        box('Restored tread',(side*.865,(ya+yb)/2,-.042),(.73,yb-ya,.084),tread)
    box('Runner',(side*.538,0,-.105),(.071,1,.039),steel)
    for y in [-.472,.472]:box('Hatch rail',(side*.772,y,-.077),(.53,.04,.014),dark,.002)
merge(group,'Hatch pockets')
for side,label in [(-1,'Port'),(1,'Starboard')]:
    group=collection('Moving '+label)
    x=side*.25
    # Lower into the pocket before travelling. The carrier clears the
    # -70 mm rail and its ribs clear the -84 mm pocket floor.
    box('Carriage',(x,0,-.035),(.498,.988,.034),dark,.007)
    box('Seal',(x,0,-.021),(.494,.982,.018),seal,.005)
    box('Lid',(x,0,-.009),(.481,.96,.017),tread,.005)
    for y in (-.418,.418):
        box('Handling stripe',(x,y,-.001),(.435,.061,.005),och,.002)
        for i in range(6):box('Chevrons',(x-.166+.066*i,y,.002),(.032,.061,.002),ink,.0008,(0,0,-.46))
    for y in (-.31,0,.31):
        for u in [-.206,.206]:pin('Retainer',(x+u,y,-.001),.015,.004,steel,'Z',6)
        box('Brace',(x,y,-.057),(.455,.041,.012),steel,.003)
    box('Centre marking',(side*.025,0,0),(.013,.724,.002),och,.0005)
    leaf=merge(group,'Hatch_'+label)
    for f,x,z in [(0,0,0),(3,0,-.014),(12,.516,-.014),(39,.516,-.014)]:
        leaf.location=(side*x,0,z)
        leaf.keyframe_insert(data_path='location',frame=f)
    leaf.animation_data.action.name='Hatch_Open_'+label
group=collection('Console')
face('Filter',(.318,1.016,1.29),.677,.381,(0,-1,0),(0,0,1),1.9)
box('Deck station',(.823,-.68,.075),(.41,.248,.15),dark,.023)
box('Recess',(.823,-.68,.156),(.373,.208,.034),seal,.013)
face('Exit',(.823,-.655,.175),.32,.107,(0,0,1),(0,1,0),2)
for j in range(3):box('Press switch',(.753+j*.071,-.749,.178),(.052,.035,.018),och if j==1 else steel,.003)
for side in [-1,1]:
    box('Knuckle guard',(.823+side*.184,-.68,.164),(.022,.216,.06),och)
group=collection('Outer hull')
face('Plate',(0,1.594,1.17),1.46,.365,(0,1,0),(0,0,1))
for x in [-1.19,-.98,.98,1.19]:
    box('Crash post',(x,1.624,1.04),(.14,.16,2.28),steel,.04)
    for z in [.34,1.73]:box('Clamp',(x,1.639,z),(.185,.17,.14),och,.015)
for k in range(10):
    box('Radiator',(0,1.625,.062+.068*k),(1.69,.12,.047),dark,.009)
for side in (-1,1):
    x=side*1.392
    for y in [-3.925,-2.732,-1,.628,1.413]:
        box('Exoframe',(x,y,1.055),(.12,.142,2.39),dark,.03)
        box('Landing collar',(x,y,.309),(.167,.18,.228),och,.013)
        for z in [.25,.38,1.95]:pin('Bolt',(side*1.477,y,z),.041,.028,steel,'X',6)
    for z in [.06,.794,1.884,2.099]:
        box('Hull band',(x,-1.25,z),(.078,5.573,.091),steel if z<1 else dark,.016)
    for y in [-3.3,-1.865,-.146,1.014]:
        w=.98 if y==-3.3 else (1.472 if y==-1.865 else (1.221 if y<0 else .606))
        box('Plating',(x,y,.452),(.068,w,.547),och if y<0 else dark,.025)
        box('Kick rail',(side*1.445,y,.456),(.05,w*.89,.195),seal,.012)
        for sign in [-1,1]:pin('Tie',(side*1.482,y+w*.36*sign,.452),.037,.029,steel,'X',6)
    for y in [-2.99,-1.8,-.1]:
        box('Lifting shoe',(side*1.22,y,2.33),(.28,.15,.217),och,.04)
    box('Lower sill',(side*1.184,-1.24,-.197),(.124,5.36,.215),dark,.031)
    for z in [-.33,-.555,-.97]:
        box('Trunk rib',(side*.618,0,z),(.066,1.24,.078),dark,.014)
        box('Trunk rib',(0,side*.618,z),(1.235,.066,.078),dark,.014)
    for y in [-.77,.77]:
        box('Trunk brace',(side*.836,y,-.528),(.135,.121,1.19),steel,.018,(0,-side*.49,0))
    for y in [-.55,.55]:
        for k in range(5):
            pin('Flange nut',(side*(.066+k*.107),y,-1.174),.021,.023,steel,'Z',6)
    box('Guide strip',(side*.567,0,-1.172),(.038,.669,.019),och,.004)
merge(group,'External_frame')
group=collection('Recovery lights')
for side in (-1,1):
    x=side*.66
    box('Strobe base',(x,.617,-.795),(.22,.112,.34),ink,.023)
    box('Reflector',(x,.686,-.795),(.193,.053,.30),steel,.016)
    pin('Beacon barrel',(x,.736,-.795),.073,.232,amb,'Z',32)
    for z in [-.932,-.658]:
        pin('Guard end',(x,.731,z),.102,.052,och,'Z',24)
    for a in [-1.23,-.44,.44,1.23]:
        pin('Guard rod',(x+.091*sin(a),.73+.091*cos(a),-.795),.006,.267,steel,'Z',8)
    for z in [-.853,-.737]:pin('Lens band',(x,.736,z),.076,.008,steel,'Z',24)
beacons=merge(group,'Recovery_beacons')
flash=amb.copy();flash.name='Recovery_pulse'
flash.node_tree.nodes.get('Principled BSDF').inputs['Emission Strength'].default_value=6
for slot in beacons.material_slots:
    if slot.material==amb:slot.material=flash
s.frame_start=0;s.frame_end=39;s.render.fps=30;s.frame_set(0)
b.ops.object.select_all(action='DESELECT')
for o in s.objects:
    if o.type in ('EMPTY','MESH'):o.select_set(True)
b.ops.export_scene.gltf(filepath=str(out/'Pod.glb'),export_format='GLB',use_selection=True,export_animations=True,export_animation_mode='SCENE',export_force_sampling=True)
def light(p,target,power,size,c):
    b.ops.object.light_add(type='AREA',location=p)
    l=b.context.object;l.data.energy=power;l.data.size=size;l.data.color=c
    l.rotation_euler=(Vector(target)-Vector(p)).to_track_quat('-Z','Y').to_euler()
def camera(name,p,target,lens):
    b.ops.object.camera_add(location=p)
    cam=b.context.object;cam.name=name;cam.data.lens=lens;cam.data.clip_start=.005
    cam.rotation_euler=(Vector(target)-Vector(p)).to_track_quat('-Z','Y').to_euler()
    return cam
b.ops.object.select_all(action='DESELECT')
light((-.89,-.68,1.96),(0,0,.2),39,.69,(1,.65,.34))
light((.85,.24,1.84),(0,1.05,1.18),29,.55,(1,.71,.45))
light((.04,-.03,-.56),(0,0,0),4,.48,(.44,.74,1))
light((.46,-1.91,1.95),(0,-.32,.12),21,.75,(.52,.7,1))
light((2.2,2.7,-1.8),(0,0,-.6),80,2,(.28,.61,.8))
light((-3,1,3),(0,1,0),390,3.7,(.39,.68,.94))
light((3,-4,1.9),(0,0,1),180,2,(.32,.55,.72))
light((-.55,4,-.8),(0,1,1),140,2.2,(.83,.84,.71))
light((0,.96,-.76),(0,.6,-.7),5,.4,(1,.39,.11))
wide=camera('Hull',(-5.83,6.21,-3.14),(0,-1.02,.51),44)
deck=camera('Deck',(-.25,-1.95,1.64),(.08,.12,.45),21)
service=camera('Station',(.02,-.16,1.4),(.11,1.06,1.26),31)
approach=camera('Beacon',(-.91,2.43,-2.36),(0,.18,-.68),32)
s.world=b.data.worlds.new('Water preview');s.world.color=(.005,.012,.018)
s.render.engine='CYCLES';s.cycles.samples=8;s.cycles.use_denoising=True
s.render.resolution_x=1280;s.render.resolution_y=800;s.render.resolution_percentage=100
s.view_settings.look='AgX - Medium High Contrast'
s.camera=deck
b.ops.wm.save_as_mainfile(filepath=str(out/'Pod.blend'))
for cam,f in [(deck,0),(wide,18),(service,0),(approach,18),(deck,18)]:
    s.camera=cam;s.frame_set(f)
    s.render.filepath=str(out/(cam.name+str(f)+'.png'))
    b.ops.render.render(write_still=True)
