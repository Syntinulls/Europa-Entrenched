"""Blender background export and side-view proof on the open glove."""
from pathlib import Path
import bpy as b
from math import radians, sin, tau, pi
from mathutils import Matrix as M, Vector as V
d=Path(__file__).resolve().parent
base=d.parents[1]/'Carryover'
b.ops.wm.open_mainfile(filepath=str(base/'P01-Final/Diver/CabinEmpty.blend'))
scene=b.context.scene
rig=scene.objects['Diver']
bones=rig.pose.bones
rig.animation_data_clear()
for a in list(b.data.actions): b.data.actions.remove(a)
clips={'Fin_Cruise':72,'Fin_Sprint':40,'Hatch_Dive':107,'Hatch_Return':121}
with b.data.libraries.load(str(base/'P01-Step3/Wrist/Diver.blend')) as (src,dst):
    dst.actions=list(clips)
rig.animation_data_create()
def rotate(axis,degrees):
    return M.Rotation(radians(degrees),4,axis)
for a in dst.actions:
    name=a.name
    end=clips[name]
    a.name='Free_'+name
    a.use_fake_user=True
    rig.animation_data.action=a
    prev={}
    for f in range(end+1):
        scene.frame_set(f)
        u=f/end
        # Let the elbow trail each kick. Fold toward the chest inside the hatch.
        wet=name.startswith('Fin')
        stroke=sin(tau*u)*(1.6 if name=='Fin_Sprint' else 1) if wet else 0
        tuck=0 if wet else sin(pi*u)**2
        dry=0 if wet else (1-u if name=='Hatch_Dive' else u)
        T=bones['Harness'].matrix.copy()
        shoulder=T@V((.194,.036,.003))
        elbow=shoulder+T.to_3x3()@rotate('X',-6*dry+3*stroke+13*tuck).to_3x3()@V((.073,0,-.29))
        delta=elbow-shoulder
        upper=M.Translation(shoulder)@delta.to_track_quat('Z','Y').to_matrix().to_4x4()@M.Diagonal((1,1,delta.length/.3,1))
        palm=M.Translation(elbow)@T.to_quaternion().to_matrix().to_4x4()@rotate('X',6+4*dry+4*stroke+55*tuck)@rotate('Z',-90)@rotate('Y',90)@rotate('X',180)
        for joint,mat in [('Bicep_R',upper),('Forearm_R',palm@rotate('Y',90)),('Hand_R',palm@M.Translation((.32,0,0)))]:
            p=bones[joint]
            p.matrix=mat
            if f and prev[joint].dot(p.rotation_quaternion)<0:p.rotation_quaternion.negate()
            prev[joint]=p.rotation_quaternion.copy()
            for path in ('location','rotation_quaternion','scale'):
                p.keyframe_insert(data_path=path,frame=f)
            b.context.view_layer.update()
            assert (p.matrix.translation-mat.translation).length<.0001
b.ops.object.select_all(action='DESELECT')
rig.select_set(True)
b.context.view_layer.objects.active=rig
scene.frame_set(0)
b.ops.export_scene.gltf(filepath=str(d/'Free.glb'),export_format='GLB',use_selection=True,export_animation_mode='ACTIONS',export_force_sampling=True,export_yup=True)
cam=scene.camera
cam.data.type='ORTHO'
cam.data.ortho_scale=1.55
scene.cycles.samples=3
scene.render.resolution_percentage=100
scene.render.resolution_x=400
scene.render.resolution_y=320
scene.render.image_settings.file_format='PNG'
for a in dst.actions:
    rig.animation_data.action=a
    end=clips[a.name[5:]]
    for i in range(13):
        scene.frame_set(round(i*end/12))
        focus=rig.matrix_world@bones['Harness'].matrix@V((0,0,-.23))
        cam.location=focus+V((2,1,.35))
        cam.rotation_euler=(focus-cam.location).to_track_quat('-Z','Y').to_euler()
        scene.render.filepath=str(d/'Frames'/f'{a.name}{i:02}.png')
        b.ops.render.render(write_still=True)
