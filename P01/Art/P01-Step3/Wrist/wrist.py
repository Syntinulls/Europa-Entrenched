"""Background Blender 5.2. Use -- preview for still only, -- deliver for rig and sequence."""
from pathlib import Path
from math import radians, sin, pi
import sys, bpy as b
from mathutils import Vector as V, Matrix as M
from bpy_extras.object_utils import world_to_camera_view
dest=Path(__file__).resolve().parent
src=dest.parents[1]/'P01-Final'/'Diver'
assert b.app.background and not b.data.filepath
b.ops.wm.open_mainfile(filepath=str(src/'Diver.blend'))
s=b.context.scene
r=s.objects['Diver']
b.context.preferences.filepaths.save_version=0
act=b.data.actions['Wrist_Check']
r.animation_data.action=act
def smooth(x):
    x=max(0,min(1,x))
    return x*x*(3-2*x)
def rot(k,t):
    return M.Rotation(radians(t),4,k)
def tr(*p):return M.Translation(V(p))
def frame(f):
    s.frame_set(int(f),subframe=f-int(f))
bones=r.pose.bones
old=[]
for f in range(27):
    frame(12*smooth((f-1)/22))
    old.append({p.name:p.matrix_basis.copy() for p in bones})
shoulder=bones['Bicep_L'].matrix.translation.copy()
print('shoulder',shoulder)
act.name='WristOrig'
new=b.data.actions.new('Wrist_Check')
new.use_fake_user=True
r.animation_data.action=new
prev={}
for f,sample in enumerate(old):
    u=smooth(f/24)
    arc=sin(pi*u)
    swing=smooth((f-2)/22)
    roll=smooth((f-7)/17)
    settle=sin(pi*max(0,(f-18)/8))
    e=V((-.271,.116,-.416)).lerp(V((-.275,.350,-.043)),u)
    e+=V((-.060*arc,.065*arc,.009*settle))
    F=M.Translation(e)@rot('Z',80-73*swing)@rot('Y',-6*swing-8*arc)@rot('X',-36*sin(pi*roll))
    H=F@tr(.327,0,0)@rot('Z',26*smooth((f-6)/19))@rot('Y',7*roll)
    d=e-shoulder
    A=M.Translation(shoulder)@d.to_track_quat('Z','Y').to_matrix().to_4x4()@M.Diagonal((1,1,d.length/.30,1))
    for n,parent,T in [('Bicep_L',bones['Harness'].matrix.copy(),A),('Forearm_L',A,F),('Hand_L',F,H),('WatchLED',F,F)]:
        p=bones[n]
        if n=='Bicep_L':
            parent=p.parent.bone.matrix_local@sample[p.parent.name] if not p.parent.parent else parent
        sample[n]=M.Translation(p.parent.bone.head_local-p.bone.head_local)@parent.inverted()@T
    for p in bones:
        p.matrix_basis=sample[p.name]
        if f and p.rotation_quaternion.dot(prev[p.name])<0:p.rotation_quaternion.negate()
        prev[p.name]=p.rotation_quaternion.copy()
        for key in ('rotation_quaternion','location','scale'):p.keyframe_insert(data_path=key,frame=f)
b.data.actions.remove(act)
if 'deliver' in sys.argv:
    r.animation_data.action=b.data.actions['Lamp_Grip']
    frame(0)
    b.ops.export_scene.gltf(filepath=str(dest/'Diver.glb'),export_format='GLB',export_animations=True,export_animation_mode='ACTIONS',export_force_sampling=True,export_yup=True)
    r.animation_data.action=new
    frame(26)
    b.ops.wm.save_as_mainfile(filepath=str(dest/'Diver.blend'))
for key in ('Faceplate','Helmet'):s.objects[key].visible_camera=False
scr=s.objects['P01_Screen']
scr.active_material=scr.active_material.copy()
nt=scr.active_material.node_tree
tx=nt.nodes.new('ShaderNodeTexImage')
tx.image=b.data.images.load(str(src/'Screen.png'))
import numpy as np
w,h=tx.image.size
px=np.array(tx.image.pixels[:],dtype=np.float32).reshape(h,w,4)
px[h-466:h-367]=px[h-466:h-367,0:1]
tx.image.pixels.foreach_set(px.ravel())
tx.image.update()
em=nt.nodes.new('ShaderNodeEmission')
em.inputs[1].default_value=1.55
nt.links.new(tx.outputs[0],em.inputs[0])
nt.links.new(em.outputs[0],nt.nodes.get('Material Output').inputs[0])
cam=s.camera
cam.location=(0,0,0)
cam.rotation_euler=V((0,1,0)).to_track_quat('-Z','Y').to_euler()
cam.data.type='PERSP'
cam.data.angle=radians(70)
def render(f,path,w=1280):
    s.render.resolution_x=w
    s.render.resolution_y=w*9//16
    frame(f)
    if w==1280:
        for n in ('P01_Screen','Hand_L'):
            o=s.objects[n].evaluated_get(b.context.evaluated_depsgraph_get())
            x=[world_to_camera_view(s,cam,o.matrix_world@v.co).x*w for v in o.data.vertices]
            print(n,min(x),max(x),max(x)-min(x),flush=True)
    s.render.filepath=str(dest/path)
    b.ops.render.render(write_still=True)
s.cycles.samples=6 if 'deliver' in sys.argv else 2
render(26,'Wrist.png')
if 'deliver' in sys.argv:
    s.cycles.samples=2
    for f in range(27):render(f,'frames/%02d.png'%f,768)
