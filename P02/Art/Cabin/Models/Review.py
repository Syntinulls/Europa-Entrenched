import bpy as b
from pathlib import Path
from mathutils import Vector
root=Path(__file__).resolve().parent
b.ops.wm.open_mainfile(filepath=str(root/'Bays.blend'))
s=b.context.scene
s.render.engine='CYCLES'
s.cycles.samples=5
s.cycles.use_denoising=True
s.render.resolution_percentage=100
s.render.image_settings.file_format='PNG'
s.render.image_settings.color_mode='RGB'
s.world=b.data.worlds.new('Bay inspection')
s.world.color=(.06,.08,.105)
for k in ('Fabricator','Cells'):
    t=b.data.materials['Panel_'+k].node_tree
    tex=t.nodes.new('ShaderNodeTexImage')
    tex.image=b.data.images.load(str(root.parent/'Displays/Sharp'/f'{k}.png'))
    p=t.nodes.get('Principled BSDF')
    t.links.new(tex.outputs['Color'],p.inputs['Emission Color'])
    p.inputs['Emission Strength'].default_value=2.5
    p.inputs['Specular IOR Level'].default_value=.02
def position(o,src,dst):
    o.location=src
    o.rotation_euler=(Vector(dst)-Vector(src)).to_track_quat('-Z','Y').to_euler()
def softbox(src,dst,w,size,rgb):
    b.ops.object.light_add(type='AREA')
    o=b.context.object
    position(o,src,dst)
    o.data.energy=w
    o.data.size=size
    o.data.color=rgb
softbox((-.21,-2.14,2.45),(0,-3.5,1.23),48,1.4,(.74,.88,1))
softbox((.28,-3.43,2.13),(0,-3.36,.9),24,.72,(1,.79,.53))
softbox((.05,-2.86,.39),(0,-3.22,1.29),6,.9,(.49,.69,1))
b.ops.object.camera_add()
cam=s.camera=b.context.object
def render(name,src,dst,fov,w,h):
    position(cam,src,dst)
    cam.data.lens=fov
    s.render.resolution_x=w
    s.render.resolution_y=h
    s.render.filepath=str(root/(name+'.png'))
    b.ops.render.render(write_still=True)
render('Bays',(0,-1.34,1.47),(0,-3.5,.98),23,1200,824)
render('Fabricator',(-.62,-2.95,1.42),(.83,-3.25,1.02),32,750,935)
render('Cells',(.05,-2.07,1.52),(0,-3.67,1.07),34,750,935)
render('Locker',(.62,-2.88,1.42),(-.83,-3.25,1.02),32,750,935)

