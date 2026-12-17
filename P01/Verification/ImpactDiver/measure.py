"""Measure art transforms after GLB round trip in a clean Blender session."""
import bpy as b, json,struct
from mathutils import Vector as V
from pathlib import Path
root=Path(__file__).resolve().parents[2]
for asset in ['Diver','CabinEmpty']:
    b.ops.wm.read_factory_settings(use_empty=True)
    scene=b.context.scene
    scene.render.fps=60
    file=root/'Art/P01-Final/Diver'/(asset+'.glb')
    with open(file,'rb') as stream:
        stream.seek(12)
        size,kind=struct.unpack('<II',stream.read(8))
        data=json.loads(stream.read(size))
        print(asset,len(data['skins'][0]['joints']),len(data['meshes']),len(data['animations']),sum(data['accessors'][p['indices']]['count']//3 for m in data['meshes'] for p in m['primitives']))
    b.ops.import_scene.gltf(filepath=str(file),bone_heuristic='BLENDER')
    rig=next(o for o in scene.objects if o.type=='ARMATURE')
    bones=rig.pose.bones
    def world(name):
        p=bones[name]
        return p.matrix@p.bone.matrix_local.inverted()
    for action in b.data.actions:
        rig.animation_data.action=action
        name=action.name.split('_Diver')[0]
        err=drift=spin=0
        hold=None
        for f in range(int(action.frame_range[1])+1):
            scene.frame_set(f)
            socket=V((0,-.075,-.028))
            err=max(err,((world('Harness')@socket)-(world('Helmet')@socket)).length)
            if ('Hatch_Dive' in name and f<=18) or ('Hatch_Return' in name and f>=94) or name.startswith('Helmet_'):
                lamp=world('Lamp')
                if hold is None:hold=lamp.copy()
                drift=max(drift,(lamp.translation-hold.translation).length)
                spin=max(spin,(lamp.to_quaternion().rotation_difference(hold.to_quaternion())).angle)
        print(name, f, 'socket mm',round(err*1000,5),'lamp mm',round(drift*1000,5),'lamp rad',round(spin,6))
