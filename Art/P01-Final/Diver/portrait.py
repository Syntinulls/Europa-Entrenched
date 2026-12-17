"""Render gallery 03A from the approved rig, without saving pose edits."""
from pathlib import Path
import bpy as b
from mathutils import Vector, Matrix
from math import radians

def portrait(folder):
    scene = b.context.scene
    rig = scene.objects['Diver']
    camera = scene.camera
    assert 'P01_Lamp_Grip' not in scene.objects
    rig.animation_data.action = b.data.actions['Cabin_Crouch']
    scene.frame_set(0)
    # The standing cabin pose stows the fins and lifts the visor.
    # Restore the fitted equipment for this still only.
    rig.animation_data.action = None
    for side, sign in [('L',-1), ('R',1)]:
        for part in ('Fin_', 'Boot_', 'Shin_', 'Thigh_'):
            rig.pose.bones[part+side].matrix_basis = Matrix.Identity(4)
        rig.pose.bones['Thigh_'+side].matrix_basis = Matrix.Rotation(radians(-sign*3.5),4,'Y')
        rig.pose.bones['Boot_'+side].matrix_basis = Matrix.Rotation(radians(sign*3.5),4,'Y')
    rig.pose.bones['Faceplate'].matrix_basis = Matrix.Identity(4)
    camera.location = (-2.1, 4, 1.15)
    camera.rotation_euler = (Vector((0,0,-.79))-camera.location).to_track_quat('-Z','Y').to_euler()
    b.context.view_layer.update()
    scene.render.filepath = str(folder/'Suit.png')
    b.ops.render.render(write_still=True)

if __name__ == '__main__':
    assert b.app.background and not b.data.filepath
    folder = Path(__file__).resolve().parent
    b.ops.wm.open_mainfile(filepath=str(folder/'CabinEmpty.blend'))
    portrait(folder)
