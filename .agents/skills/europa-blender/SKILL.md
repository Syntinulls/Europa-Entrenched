---
name: europa-blender
description: Create, texture, bake, rig, animate, render and check Europa 3D assets offline with Blender Python, with optional Sculta mechanical geometry. Use for new assets, variants and art revisions before director review.
---

# Offline art production

Use local tools from the project root. Keep Blender MCP off. No running viewport, server, network or elevated access is needed for the installed tools and workspace outputs. Use trusted local Python only. Review any supplied script before execution. Keep all writes in the numbered prototype's art study folder. Never run engine tools.

1. Check the assignment, handoffs and desk. Use the sculta skill for mechanical parts. Save the complete scene as Name.sculta next to Name.py in Pnn/Art/Studies. Prefix construction helpers with an underscore. The runner rebuilds the scene with the local CLI. For Blender-only work omit the Sculta file.
2. Write a Blender Python recipe. See P02/Art/Studies/Sculta/Canister.py. The runner supplies scene, art and out as the Blender scene and two absolute paths. It imports the optional source GLB before the recipe. Set budget to the asset triangle limit and minimum_maps to the required embedded image count. Work in metres and preserve the intended pivot. Give each mesh UVs and normals.
3. For static P02 gear call equipment with a dictionary of Sculta names to Pod finishes. It joins parts, applies transforms and uses the Stores repeating UV projection. Unmapped slots keep their original material. For unique bakes, rigs or moving parts skip equipment. Use bpy and bmesh directly, create nonoverlapping UVs for baking, save textures under out and connect image nodes to Principled BSDF. Use Non-Color for normal and data maps. Author actions on the intended objects or armature. Check animation clips and skinning separately. Use a dedicated background Blender script for non-mesh outputs.
4. Run one command with a fresh revision, for example

    python -B .agents/skills/europa-blender/scripts/art.py P02/Art/Studies/Sculta/Canister.py v04

5. Inspect Art/Studies/Review/Name/revision. Only runs with review.json passed automated checks. Verify dimensions, seams, material response and silhouette against the approved art at intended scale. The default preview is square. Override view, resolution or define studio(center, span) returning camera center and orthographic width to stage references after export. The preview renders the Blender scene. Check exported maps independently.
6. Show the preview and limitations on the desk and in the step report when applicable. A run never authorizes game use. Obtain explicit director approval for the exact asset revision before any implementation handoff. Record the decision, revision and GLB SHA-256 in the prototype handoff. Compare the file hash before delivery. Changed content requires fresh approval. Keep rejected and incomplete runs out of deliveries.

The installed paths default to Blender 5.2.5 and the user's local Sculta release. BLENDER_EXE and SCULTA_EXE can select other trusted installations.
