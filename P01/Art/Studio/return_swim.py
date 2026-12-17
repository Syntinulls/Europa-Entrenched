"""Original P01 art. Run in an isolated Blender background process:
blender -b --factory-startup --python-exit-code 1 -P Art/Studio/return_swim.py -- Lamp
Targets Lamp, Forearm, Blockout. Saves only the named P01 art and preview."""
import bpy as b, sys, math, random
from mathutils import Vector,Quaternion
from math import sin,cos,pi,radians as rad
from pathlib import Path
assert b.app.background and not b.data.filepath
kind=sys.argv[sys.argv.index('--')+1]
assert kind in ['Lamp','Forearm','Blockout']
root=Path(__file__).resolve().parents[1]
wear='--wear' in sys.argv
base=(root/'Wear-v02' if wear else root)/('P01-'+kind)
b.ops.wm.read_factory_settings(use_empty=True)
b.context.preferences.filepaths.save_version=0
S=b.context.scene
S.unit_settings.system='METRIC'
S.render.fps=30
def group(n):
    global col
    col=b.data.collections.new(n)
    S.collection.children.link(col)
group(kind)
def rgb(h):
    return tuple((c/255)**2.2 for c in bytes.fromhex(h))+(1.,)
def mat(n,h,metal=0,rough=.46,emit=0):
    m=b.data.materials.new(n)
    m.use_nodes=True
    m.diffuse_color=rgb(h)
    p=m.node_tree.nodes.get('Principled BSDF')
    for k,v in [('Base Color',rgb(h)),('Metallic',metal),('Roughness',rough),('Emission Color',rgb(h)),('Emission Strength',emit)]:
        p.inputs[k].default_value=v
    return m
ink=mat('ink','26323a',.6)
rub=mat('rubber','161f26',0,.71)
steel=mat('titanium','7b8990',.79,.32)
alloy=mat('dark_alloy','43505b',.78,.37)
ivory=mat('ceramic','d8d5bc',.2)
och=mat('ochre','c48425',.18,.42)
amber=mat('amber','ffac48',0,.3,2.8)
mint=mat('strip','8fffe1',0,.28,2.5)
glass=mat('screen','13282d',.27,.2,.22)
if kind!='Blockout' and not wear:
    nt=och.node_tree
    tx=nt.nodes.new('ShaderNodeTexImage')
    tx.image=b.data.images.load(str(root/'Textures/P01-Ochre-Enamel-BaseColor-v01.png'))
    tx.image.pack()
    tx.location=(-430,250)
    nt.links.new(tx.outputs['Color'],nt.nodes.get('Principled BSDF').inputs['Base Color'])
def pick(o):
    b.ops.object.select_all(action='DESELECT')
    o.select_set(True)
    b.context.view_layer.objects.active=o
def finish(n,m,bev=0,rot=None):
    o=b.context.object
    o.name=n
    for c in list(o.users_collection):c.objects.unlink(o)
    col.objects.link(o)
    o.data.materials.append(m)
    if wear and m.name in worn:worn_uv(o,n)
    if rot:o.rotation_euler=rot
    if bev:
        mod=o.modifiers.new('Machined edge','BEVEL')
        mod.width=bev
        mod.segments=3 if kind!='Blockout' else 2
        mod.harden_normals=True
    return o
def box(n,p,d,m,bev=0,rot=None):
    b.ops.mesh.primitive_cube_add(size=1,location=p)
    o=b.context.object
    for v in o.data.vertices:
        for i in range(3):v.co[i]*=d[i]
    return finish(n,m,bev,rot)
def cyl(n,p,r,h,m,axis='Y',bev=0,N=40):
    b.ops.mesh.primitive_cylinder_add(vertices=N,radius=r,depth=h,location=p)
    return finish(n,m,bev,{'X':(0,pi/2,0),'Y':(pi/2,0,0),'Z':(0,0,0)}[axis])
def mesh(n,verts,faces,m):
    data=b.data.meshes.new(n)
    data.from_pydata(verts,[],faces)
    data.update()
    o=b.data.objects.new(n,data)
    col.objects.link(o)
    data.materials.append(m)
    return o
def anchor(n,p):
    o=b.data.objects.new(n,None)
    col.objects.link(o)
    o.empty_display_size=.12 if kind=='Blockout' else .025
    o.location=p
    return o
def bake(objs):
    b.ops.object.select_all(action='DESELECT')
    for o in objs:
        if o.type=='MESH':o.select_set(True)
    b.context.view_layer.objects.active=next(o for o in objs if o.type=='MESH')
    b.ops.object.convert(target='MESH')
    b.ops.object.transform_apply(location=True,rotation=True,scale=True)
def join(objs,n):
    bake(objs)
    b.ops.object.join()
    o=b.context.object
    o.name=n
    return o
def preview(eye,target,ortho,lights):
    b.ops.object.camera_add(location=eye)
    cam=b.context.object
    cam.rotation_euler=(Vector(target)-Vector(eye)).to_track_quat('-Z','Y').to_euler()
    if ortho:
        cam.data.type='ORTHO'
        cam.data.ortho_scale=ortho
    else:cam.data.lens=19
    cam.data.clip_start=.008
    S.camera=cam
    for pos,watts,size,color in lights:
        b.ops.object.light_add(type='AREA',location=pos)
        l=b.context.object
        l.rotation_euler=(Vector(target)-Vector(pos)).to_track_quat('-Z','Y').to_euler()
        l.data.energy=watts
        l.data.size=size
        l.data.color=color
    S.world=b.data.worlds.new('Studio')
    S.world.color=(.017,.026,.039)
    S.render.engine='CYCLES'
    S.cycles.samples=16 if wear else 6
    S.cycles.use_denoising=True
    S.render.resolution_percentage=100
    S.render.resolution_x=1440 if wear else 1000
    S.render.resolution_y=920 if wear else 640
    if wear:
        S.world.color=(.007,.011,.016)
        S.view_settings.look='AgX - Medium High Contrast'
    S.render.filepath=str(base)+'.png'
    b.ops.render.render(write_still=True)
studio=[((-.35,-.22,.44),6,.42,(1,.87,.71)),((.3,.25,.22),9,.28,(.56,.8,1)),((-.28,.28,-.11),2,.28,(.62,.82,1))]
if wear:exec((Path(__file__).parent/'wear.py').read_text())
exec((Path(__file__).parent/(kind+'.py')).read_text())
b.ops.wm.save_as_mainfile(filepath=str(base)+'.blend')
if kind!='Blockout':
    b.ops.export_scene.gltf(filepath=str(base)+'.glb',export_format='GLB',export_animations=True,export_force_sampling=True,export_yup=True)
preview(*view)
