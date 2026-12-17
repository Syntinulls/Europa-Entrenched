# P01-A · The Barrens

**First art pass · 16 December 2026** · [Return](Return.png) · [Lamp off](Dark.png) · [Shelf](Shelf.png) · [Loose inclusion](Mineral.png)

The fractured ceiling is the swimmer's only continuous landmark. A fractured overhang catches the first sweep on the return leg. Switching the lamp off leaves a small warm point at the pilot light. The basalt shelf falls toward open water. At the mineral the blue ice gives way to a single iron-stained inclusion. Keep the material unidentified until the player inspects it.

## Handoff to Fable

- [Barrens.blend](Barrens.blend) contains the fixed layout, prop and seven anchors. [Barrens.glb](Barrens.glb) contains only the environment and anchors. Replace the provisional v02 ice, shelf and floor while retaining the pod. The light in [Review.blend](Review.blend) is a proxy at the existing strobe position. The camera, lighting, suspended particles and water volume belong to the review scene only.
- Blender coordinates below are metres, +Y outbound, +Z up. Deck origin is the hatch centre. The footprint at Z 2.44 fits the v02 ice shoes. Keep one copy of each named empty when combining scenes.
- IceNear covers Y −27 to 0. Route_00 to Route_08 cover Y 0 to 243 at 27 m each. Each skin shares 57 vertices along each adjacent boundary by position. Keep overlapping laminae visible across section boundaries. Associate ReturnScarp with section 00, Chisel with 01 and Find with the join between 01 and 02.
- Use the downward-facing skins and upward-facing shelf for initial collision studies. Test protrusions with simplified collision before adding any loose detail to collision. Keep fine debris visual. The shelf near Z −8.8 rolls off around Y 11. A distant seabed at Z −98.4 sets scale. The outer edges of this trial are unfinished.
- [Inclusion.glb](Inclusion.glb) is the separate sample. Its object transform already places it at the mineral anchor (−1.6, 54, 0.12). If importing local vertices alone, place the pivot there once. Approach from the +X side. Check that the reticle can select the near face before touching ice.
- The three 1024² material sets have sRGB Color, linear OpenGL Normal and linear ORM. R is neutral, G roughness and B metallic. The preview adds a slight subsurface contribution to the ice. Preserve that softness in thin edges. Use the fracture and granular relief maps to break up the beam at arm's length.
- The two return frames use the same eye (0.08, 13, −2.63), view and exposure. The lamp uses a 46° soft cone and a blue-grey scattered return. Keep the dark frame near black. The amber point is approximately 12 m away. Check the amount of backscatter and the effect of the wider gameplay field of view in Unreal.

## Asset verification

In Blender 5.2.5, clean reimport of both GLBs reproduced all seven anchor positions, matching boundaries at all nine joins, the mineral pivot, UVs and nine embedded images. The two files total 195,812 triangles including 2,208 on the mineral. These checks cover art export. Runtime streaming, performance, reach, collision and final material appearance remain open.

The art sources are Maps.py, Barrens.py and Review.py. The layout is fixed in the exported assets. Check.py verifies an independent Blender import. The four render arguments are Return, Dark, Shelf and Mineral.
