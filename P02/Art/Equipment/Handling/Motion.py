"""Blender 5.2.5. Derive equipment-only animation channels from the P02 diver."""
from pathlib import Path
import bpy as b, math,sys
from mathutils import Vector as V, Matrix as M, Quaternion as Q
d=Path(__file__).resolve().parent
assert b.app.background and not b.data.filepath
b.ops.wm.open_mainfile(filepath=str(d.parents[1]/'Carryover/P01-Step3/Wrist/Diver.blend'))
b.context.preferences.filepaths.save_version=0
s=b.context.scene
r=s.objects['Diver']
r.animation_data.action=b.data.actions['Lamp_Grip']
s.frame_set(0)
rest={p.name:p.matrix_basis.copy() for p in r.pose.bones}
poses={p.name:p.matrix.copy() for p in r.pose.bones}
r.animation_data_clear()
for a in list(b.data.actions):b.data.actions.remove(a)
r.animation_data_create()
def turn(x,y,z):
    return M.Rotation(math.radians(z),4,'Z')@M.Rotation(math.radians(y),4,'Y')@M.Rotation(math.radians(x),4,'X')
def ease(t):
    t=min(1,max(0,t))
    return t*t*(3-2*t)
def offset(f,down):
    phase=f/(16 if down else 22)
    a=ease(phase*1.2)
    c=ease((phase-.13)*1.16)
    u=ease((phase-.08)*1.13)
    if not down:a,c,u=1-a,1-c,1-u
    arc=math.sin(u*math.pi)
    recoil=math.sin(math.pi*min(1,max(0,(phase-.73)/.27)))**2 if not down else 0
    return turn(-48*a+1.3*recoil,-8*a-11*arc,-9*arc),turn(-55*u+2*recoil,4*arc,-6*arc),turn(-40*c+3*recoil,-22*c+5*arc,6*c)
clips={'Tool_Take':22,'Tool_Stow':18,'Tool_Swap':36}
def around(name,R):
    v=poses[name].translation
    return M.Translation(v)@R@M.Translation(-v)
for name,last in clips.items():
    act=b.data.actions.new(name)
    act.use_fake_user=True
    r.animation_data.action=act
    prev={}
    for f in range(last+1):
        if name=='Tool_Take':A,F,H=offset(f,False)
        elif name=='Tool_Swap' and f>=18:A,F,H=offset((f-18)*22/18,False)
        else:A,F,H=offset(f,True)
        upper=around('Bicep_R',A)
        fore=upper@around('Forearm_R',A.inverted()@F)
        palm=fore@around('Hand_R',F.inverted()@H)
        for p in r.pose.bones:
            p.matrix_basis=rest[p.name]
        for k,mat in [('Bicep_R',upper),('Forearm_R',fore),('Hand_R',palm)]:
            p=r.pose.bones[k]
            b.context.view_layer.update()
            p.matrix=mat@poses[k]
            if f and p.rotation_quaternion.dot(prev[k])<0:p.rotation_quaternion.negate()
            prev[k]=p.rotation_quaternion.copy()
            for key in ('location','rotation_quaternion','scale'):p.keyframe_insert(data_path=key,frame=f)
        b.context.view_layer.update()
        if f in [0,6,12,16,17,18,last]:print(name,f,r.pose.bones['Lamp'].matrix.translation,flush=True)
s.frame_start=0
s.frame_end=36
s.frame_set(0)
b.ops.object.select_all(action='DESELECT')
r.select_set(True)
b.context.view_layer.objects.active=r
b.ops.export_scene.gltf(filepath=str(d/'Handling.glb'),export_format='GLB',use_selection=True,export_animation_mode='ACTIONS',export_force_sampling=True,export_yup=True)
b.ops.wm.save_as_mainfile(filepath=str(d/'Handling.blend'),compress=True)
for key in ('Faceplate','Helmet'):s.objects[key].visible_camera=False
cam=s.camera
cam.location=(0,0,0)
cam.rotation_euler=V((0,1,0)).to_track_quat('-Z','Y').to_euler()
cam.data.type='PERSP'
cam.data.angle=math.radians(78)
s.cycles.samples=3
s.render.resolution_x=640
s.render.resolution_y=360
for f in range(0,37,2) if 'all' in sys.argv else [0,4,8,16,30]:
    s.frame_set(f)
    s.render.filepath=str(d/'Frames'/f'{f:02}.png')
    b.ops.render.render(write_still=True)
