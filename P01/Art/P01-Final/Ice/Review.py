import bpy as b,random,math,sys
from pathlib import Path
from mathutils import Vector
base=Path(__file__).parent
assert b.app.background
b.ops.wm.open_mainfile(filepath=str(base/'Barrens.blend'))
S=b.context.scene
b.context.preferences.filepaths.save_version=0
S.world=b.data.worlds.new('Abyss')
S.world.use_nodes=True
S.world.node_tree.nodes.get('Background').inputs[0].default_value=(.00004,.0001,.00015,1)
S.render.engine='CYCLES'; S.cycles.samples=8; S.cycles.max_bounces=3
S.cycles.use_denoising=True
S.render.resolution_percentage=100
S.render.resolution_x=1280; S.render.resolution_y=720
S.view_settings.look='AgX - Medium High Contrast'
S.render.image_settings.file_format='PNG'
S.render.image_settings.color_depth='8'
S.use_nodes=True
g=b.data.node_groups.new('Reflected bloom','CompositorNodeTree')
S.compositing_node_group=g
g.interface.new_socket(name='Image',in_out='OUTPUT',socket_type='NodeSocketColor')
img=g.nodes.new('CompositorNodeRLayers')
glow=g.nodes.new('CompositorNodeGlare');glow.inputs['Type'].default_value='Fog Glow'
glow.inputs['Threshold'].default_value=1.5
glow.inputs['Size'].default_value=.5
out=g.nodes.new('NodeGroupOutput')
g.links.new(img.outputs['Image'],glow.inputs[0]);g.links.new(glow.outputs[0],out.inputs[0])
c=b.data.collections.new('Preview only');S.collection.children.link(c)
def obj(name,data,pos):
    o=b.data.objects.new(name,data);c.objects.link(o);o.location=pos
    return o
def aim(o,target):
    o.rotation_euler=(Vector(target)-o.location).to_track_quat('-Z','Y').to_euler()
def light(n,p,w,color,rad=.03,target=None):
    l=b.data.lights.new(n,'SPOT' if target else 'POINT')
    l.color=color;l.energy=w;l.shadow_soft_size=rad
    o=obj(n,l,p)
    if target:
        l.spot_size=math.radians(54);l.spot_blend=.89
        aim(o,target)
    return o
mist=b.data.materials.new('Under ice')
mist.use_nodes=True
nt=mist.node_tree;nt.nodes.clear()
a=nt.nodes.new('ShaderNodeVolumePrincipled')
a.inputs['Density'].default_value=.066
a.inputs['Color'].default_value=(.037,.073,.105,1)
a.inputs['Anisotropy'].default_value=.48
a.inputs['Absorption Color'].default_value=(.08,.32,.42,1)
nt.links.new(a.outputs[0],nt.nodes.new('ShaderNodeOutputMaterial').inputs['Volume'])
b.ops.mesh.primitive_cube_add(location=(0,30,-8),scale=(24,50,18))
b.context.object.data.materials.append(mist)
loc=(.66,.73,-.795)
b.ops.mesh.primitive_ico_sphere_add(radius=.036,location=loc,subdivisions=2)
strobe=b.context.object
m=b.data.materials.new('Strobe proxy');m.use_nodes=True
p=m.node_tree.nodes['Principled BSDF'];p.inputs['Emission Color'].default_value=(1,.34,.06,1);p.inputs['Emission Strength'].default_value=62
strobe.data.materials.append(m)
light('Pool',(.66,.81,-.84),1.5,(1,.38,.099),.08)
light('Cabin spill',(0,0,-1.3),1.8,(1,.41,.15),.3)
cam=obj('Diver',b.data.cameras.new('Dive mask'),(0,14,-2.5));cam.data.lens=22;cam.data.clip_start=.015;S.camera=cam
lamp=light('Inspection',(0,14,-2.5),680,(.76,.88,1),.045,(3,8,0))
rim=light('Ice return',(0,14,-2.5),7,(.28,.58,.92),1.7)
grit=b.data.materials.new('Marine snow');grit.use_nodes=True
grit.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=(.075,.13,.18,1)
verts=[];faces=[]
r=random.Random(793)
for i in range(4500):
    v=Vector((r.uniform(-6,6),r.uniform(-9,1),r.uniform(-3.5,6)))
    d=r.uniform(.00055,.0038)
    h=len(verts)
    verts.extend([v+Vector(j)*d for j in [(1,0,.2),(-.5,0,.9),(-.4,.3,-1),(0,.6,0)]])
    faces.extend([(h,h+1,h+2),(h,h+2,h+3),(h+3,h+1,h),(h+3,h+2,h+1)])
mesh=b.data.meshes.new('Grains');mesh.from_pydata(verts,[],faces);mesh.materials.append(grit)
specks=obj('Suspended particles',mesh,(0,0,0))
def shot(name,eye,view,hit,power,focal,rad,spill,width):
    cam.data.lens=focal;cam.location=eye;aim(cam,view)
    lamp.location=Vector(eye)+cam.rotation_euler.to_matrix()@Vector((rad,-rad*.4,-rad*.4))
    aim(lamp,hit);lamp.data.energy=power;lamp.data.spot_size=math.radians(width)
    rim.location=Vector(hit)+(Vector(eye)-Vector(hit))*.47;rim.data.energy=spill
    specks.location=eye;specks.rotation_euler=cam.rotation_euler.to_matrix().to_euler()
    specks.rotation_euler.rotate_axis('X',-math.pi/2)
    if name=='Mineral':specks.hide_render=True
    S.render.filepath=str(base/(name+'.png'))
    if name=='Return':b.ops.wm.save_as_mainfile(filepath=str(base/'Review.blend'))
    b.ops.render.render(write_still=True)
shots={
'Return':((.08,13,-2.63),(2.53,4,-2.14),(3.37,8,.21),2700,25,.4,100,46),
'Dark':((.08,13,-2.63),(2.53,4,-2.14),(3.37,8,.21),0,25,.4,3.8,46),
'Shelf':((-3.54,12,-4.55),(1,13,-8.12),(.12,10.6,-8.75),1650,22,.38,118,65),
'Mineral':((-.91,53.38,-.27),(-1.6,54,.11),(-1.58,54,.1),27,34,.22,3.4,84)}
for name in sys.argv[sys.argv.index('--')+1:]:shot(name,*shots[name])
