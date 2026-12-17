# P01-B/C · Pressure suit and movement

[Blender source](Diver.blend) · [GLB](Diver.glb) · [Full suit](Suit.png) · [Cruise loop](Motion.gif) · [Grip](Lamp.png) · [Wrist](Wrist.png) · [Inspection](Inspect.png)

The eye is the origin, +Y forward and +Z up in Blender, with dimensions in metres. The right hand encloses the approved work light. The left carries the v02 wrist housing, a separate amber status strip and an open inspection glove. The pack has paired cylinders and a restrained envelope to clear the trunk. The fit in the actual hatch still requires an Unreal test.

## Diving helmet

[Closed](Helmet-Closed.png) · [Opening](Helmet-Opening.png) · [Open](Helmet-Open.png) · [Blender art source](helmet.py)

Helmet is parented to Harness. Its socket lies 216 mm along the torso axis from the harness origin. The helmet pitches about this socket as posture changes. Faceplate is the sole tinted HUD panel, moving within the fixed shell on a 201 mm radius. The recessed liner is dark and contains no face. Keep the exterior glass hidden from the eye camera and use the [composite](../Glass/Composite.png) as the first-person reference.

## Motion study

The Blender file opens on the lamp hold. Select Diver and choose an action in the Action Editor. The authored rate is 60 fps. The GIF samples the 1.2 second cruise every four frames.

| Clip | Seconds | Review focus |
| --- | ---: | --- |
| Lamp_Grip | 1.00 | Grip target 22 cm right, 40 cm ahead and 14 cm down. The 6 cm outward adjustment eases out as the arm tucks into the hatch. |
| Wrist_Check | 0.20 | Screen 29 cm ahead. Right hand yields 6 cm right and 9 cm down for clearance. Reverse to lower. |
| Inspect | 0.93 | Loose item pickup. Reach from below with the fingertips angled up and the wrist display below the temperature dial. Keep the back of the glove visible through the sweep. Contact at frame 24 of the 60 fps clip. The preview removes the sample at frame 28. |
| Look_Lag | 0.63 | Reversal and settling. Use as a reference if procedural sway is active. |
| Fin_Cruise / Fin_Sprint | 1.20 / 0.67 | Alternating kicks with the left arm trailing beside the thigh. Blend Wrist_Check onto the arm for a reading and return to the swim pose on release. |
| Hatch_Dive / Hatch_Return | 1.78 / 2.02 | [Hatch impact](../../P01-Impact/Diver/Timing.md) with the brace, pull and landing. Hold equipment steady through frames 0�18 on entry and 94�121 on return. Fable supplies actual traversal. |
| Helmet_Seal / Helmet_Release | 0.30 / 0.45 | The tinted HUD visor travels 62° under the crown. The frame and held equipment stay steady. |
| Cabin_Walk / Cabin_Sprint | 0.93 / 0.67 | In-place movement with visor raised |
| Cabin_Crouch | 0.50 | Lower eye height from 168 cm to 108 cm. Reverse to stand |
| Cabin_CrouchWalk | 1.20 | Shorter steps and bent knees |

The pickup preview uses a loose fragment staged at 34% of the original inclusion size. It is separate from the diver export. The sweep uses a fixed finger pose. If the interaction only identifies the material, leave the mineral in place. A successful pickup can use the contact timing for the inventory transfer.

[Cabin motion](Cabin.gif) shows the walk, sprint, crouch, crouched walk and rise. The camera stays fixed while the eye root follows the height change in the preview. The action data uses eye-relative coordinates. Fin meshes scale down inside boots in these four clips. Treat this as a visibility study. How fins stow when leaving the water remains open.

[Both hands free](CabinEmpty.gif) · [Alternate Blender study](CabinEmpty.blend) · [Alternate GLB](CabinEmpty.glb). The four cabin clips use the same 20 joints with an open right glove. Each free arm swings opposite its leg and bends as the diver crouches. The wrist monitor leaves the hand free. Render this variant with `--empty-cabin` in the Blender script arguments for diver.py and cabin.py.

## Import review

The GLB directory was checked for one skin, 20 joints, 21 meshes, 14 actions, embedded textures and the listed durations. At 192,578 triangles this is a detailed first pass. Joint sections use rigid weights and some stretch. Each glove has a fixed grasp or reach. Foot planting, finger articulation, final deformation, material consolidation and optimization remain open. In Unreal verify joint continuity, helmet clearance, equipment interference, crouch and hatch reversals before production use.

For the 70° first-person views, hide Helmet and Faceplate from the eye camera. Keep the helmet edge treatment separate. P01_Screen has its own material. The sample readout in the wrist still and motion loop uses [Screen.png](Screen.png), rasterized from the approved [tank face](../../Instruments/Wrist-TANK.svg) for the preview alone. The GLB screen stays blank for live data. Keep Wrist_Status and Charge_1 through Charge_4 independently addressable. Use v02 materials with matching names where Blender assigned numeric suffixes.

The isolated art sources [diver.py](diver.py) and [preview.py](preview.py) depend on the existing Studio art utilities and Wear-v02 originals. Render the model first, then the wrist and motion preview. Both require an empty background session.
