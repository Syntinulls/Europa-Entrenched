"""Background Blender entry point for trusted project artwork."""
import json
import math
from pathlib import Path
import runpy
import sys
import bpy
from mathutils import Vector

recipe, out, art = map(Path, sys.argv[-3:])
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
bpy.context.preferences.filepaths.save_version = 0
raw = out / "source.glb"
if raw.exists():
    bpy.ops.import_scene.gltf(filepath=str(raw), merge_vertices=True)

def equipment(mapping):
    """Join static parts and use Stores.py's repeating texture coordinates."""
    bpy.ops.object.select_all(action="DESELECT")
    parts = [o for o in scene.objects if o.type == "MESH"]
    for obj in parts:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.make_single_user(type="SELECTED_OBJECTS", object=True, obdata=True)
    if len(parts) > 1:
        bpy.ops.object.join()
    obj = bpy.context.object
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    mesh = obj.data
    names = list(dict.fromkeys(mapping.values()))
    with bpy.data.libraries.load(str(art / "Carryover/P01-Final/Pod/Pod.blend")) as (_, dst):
        dst.materials = names.copy()
    library = dict(zip(names, dst.materials))
    for slot in obj.material_slots:
        if slot.name in mapping:
            slot.material = library[mapping[slot.name]]
    uv = mesh.uv_layers.active or mesh.uv_layers.new(name="UVMap")
    for face in mesh.polygons:
        axis = max(range(3), key=lambda i: abs(face.normal[i]))
        for k in face.loop_indices:
            v = mesh.vertices[mesh.loops[k].vertex_index].co
            uv.data[k].uv = (v[(axis+1)%3]*1.9+.53, v[(axis+2)%3]*1.9+.48)
    return obj

sys.path.insert(0, str(recipe.parent))
job = runpy.run_path(str(recipe), init_globals=dict(art=art, out=out, equipment=equipment, scene=scene))
bpy.context.view_layer.update()
objects = list(scene.objects)
points = []
for obj in objects:
    if obj.type != "MESH":
        continue
    mesh = obj.data
    if mesh.validate() or not mesh.uv_layers.active or any(p.area <= 0 for p in mesh.polygons):
        raise ValueError("Invalid mesh or missing UVs on " + obj.name)
    points.extend(obj.matrix_world @ Vector(v) for v in obj.bound_box)
lo, hi = [Vector(map(fn, zip(*points))) for fn in (min, max)]
center = (lo + hi) / 2
span = (hi - lo).length
stats = dict(budget=job["budget"], minimum_maps=job["minimum_maps"],
             dimensions_m=list(hi-lo), blender=bpy.app.version_string)
(out / "checks.json").write_text(json.dumps(stats, indent=2))
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=str(out / "asset.blend"))
bpy.ops.export_scene.gltf(filepath=str(out / "asset.glb"), export_format="GLB", export_tangents=True)

# Keep the studio and optional reference out of both deliverables.
if "studio" in job:
    center, span = job["studio"](center, span)
def place(obj, offset):
    scene.collection.objects.link(obj)
    obj.location = center + Vector(offset)*span
    obj.rotation_euler = (center-obj.location).to_track_quat("-Z", "Y").to_euler()
camera = bpy.data.cameras.new("Review")
camera.type = "ORTHO"
camera.ortho_scale = span
scene.camera = bpy.data.objects.new("Review", camera)
place(scene.camera, job.get("view", (1,-3,1)))
for pos, power in [((-1,-2,2),90), ((2,-1,1),40), ((0,2,2),130)]:
    light = bpy.data.lights.new("Softbox", "AREA")
    light.energy = power*span**2
    light.size = span*1.5
    place(bpy.data.objects.new("Light", light), pos)
scene.world = bpy.data.worlds.new("Slate")
scene.world.color = (.085,.11,.14)
scene.render.engine = "CYCLES"
scene.cycles.samples = 12
scene.cycles.use_denoising = True
scene.render.resolution_x, scene.render.resolution_y = job.get("resolution", (900,900))
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = "PNG"
scene.render.filepath = str(out / "preview.png")
bpy.ops.render.render(write_still=True)
