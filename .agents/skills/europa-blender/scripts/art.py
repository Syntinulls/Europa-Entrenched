"""Run a local art recipe in a fresh Blender process and verify its deliverables."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess

root = Path(__file__).resolve().parents[4]
parser = argparse.ArgumentParser()
parser.add_argument("recipe", type=Path)
parser.add_argument("revision")
args = parser.parse_args()
recipe = args.recipe.resolve(strict=True)
relative = recipe.relative_to(root)
if not re.fullmatch(r"P\d+/Art/.+\.py", relative.as_posix()) or not re.fullmatch(r"[A-Za-z0-9_-]+", args.revision):
    parser.error("Use Pnn/Art/.../Name.py and a new alphanumeric revision")
art = root / relative.parts[0] / "Art"
out = (art / "Studies" / "Review" / recipe.stem / args.revision).resolve()
out.relative_to(art)
out.mkdir(parents=True, exist_ok=False)
source = recipe.with_suffix(".sculta")
if source.exists():
    cli = os.getenv("SCULTA_EXE", Path.home() / "src/sculta/target/release/sculta.exe")
    subprocess.run([cli, "eval", "--scene", "--out", out / "source.glb"],
                   input=source.read_bytes(), check=True, cwd=out)
blender = os.getenv("BLENDER_EXE", "C:/Workspaces/Blender/blender-5.2.5-windows-x64/blender.exe")
subprocess.run([blender, "--background", "--factory-startup", "--disable-autoexec",
                "--python-exit-code", "1", "--python", Path(__file__).with_name("process_art.py"),
                "--", recipe, out, art], cwd=out, check=True)

def require(ok, message):
    if not ok:
        raise ValueError(message)

data = (out / "asset.glb").read_bytes()
magic, version, length, size, kind = struct.unpack_from("<4sIII4s", data)
require((magic, version, length, kind) == (b"glTF", 2, len(data), b"JSON"), "Invalid GLB")
doc = json.loads(data[20:20+size])
counts = {"vertices": 0, "triangles": 0}
for node in doc["nodes"]:
    if "mesh" not in node:
        continue
    for p in doc["meshes"][node["mesh"]]["primitives"]:
        a = p["attributes"]
        require(p.get("mode", 4) == 4 and "NORMAL" in a and "TEXCOORD_0" in a, "Missing triangle attributes")
        counts["vertices"] += doc["accessors"][a["POSITION"]]["count"]
        counts["triangles"] += doc["accessors"][p["indices"]]["count"] // 3
stats = json.loads((out / "checks.json").read_text())
require(0 < counts["triangles"] <= stats["budget"], "Triangle budget")
images = doc.get("images", [])
require(all("bufferView" in image for image in images), "External image")
require(len(images) >= stats["minimum_maps"], "Missing textures")
require((out / "preview.png").read_bytes().startswith(b"\x89PNG"), "Missing preview")
require((out / "asset.blend").stat().st_size > 0, "Missing source")
def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
report = dict(counts, **stats, images=len(images), materials=len(doc["materials"]),
              review="Pending director approval. No game use.", recipe=str(relative),
              sha256={p.name: digest(p) for p in [recipe, source, *out.iterdir()] if p.is_file()})
(out / "review.json").write_text(json.dumps(report, indent=2))
print(out, counts, len(images), "maps. Pending director review.")
