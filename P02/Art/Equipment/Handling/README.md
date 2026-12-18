# P02 · Hand tools

[Sequence](Sequence.webp) · [Lamp and scanner grip](Proof.jpg) · [Asset checksum](Import.csv)

The preview draws the flashlight, exchanges it for the scanner and stows the scanner. The two tools share the Lamp bone on the [approved wrist rig](../../Carryover/P01-Step3/Wrist/Diver.blend). Orient the tool along Blender +Y, up +Z, at the local origin. The [scanner](../Stores/Scanner.glb) already has this alignment. Its top strip is a status light seen at a grazing angle. Keep the beam and scanner ray on the aim target.

## Delivery to Fable

Use Handling.glb as an animation supplement. The file retains the same 20 joint names and order. Each clip animates local translation, quaternion and scale on Bicep_R, Forearm_R and Hand_R only. Keep the remaining body motion, left-hand interactions, wrist and camera independent. Layer on the right arm. Never show two tools or use clip length to determine item ownership.

| Clip | Frames at 60 Hz | Time | Visible hand event |
| --- | --- | --- | --- |
| Tool_Take | 0–22 | 367 ms | Attach at 0 below the view, then raise and settle into Lamp_Grip. |
| Tool_Swap | 0–36 | 600 ms | Lower through 16. At 17 (283 ms) replace the held mesh. Draw from 18. |
| Tool_Stow | 0–18 | 300 ms | Detach at 17 while concealed. Release to free-arm movement by the end. |

These are proposed timings for accepted belt and hand transfers. Keep the existing left-hand pickup animation for world objects. Refused actions and cancelled previews leave the pose and equipment unchanged. Check underwater drift, walking, an occupied belt return, attempted sprint swaps, rapid changes and interrupts on both sides of frame 17. Verify the change is invisible at supported view angles. The preview uses a 78° horizontal camera with no visor, and pauses between actions for review.

## Free hand

Use [Free.glb](Free.glb) on the 20-joint rig with the open CabinEmpty right glove. Replace the corresponding full pose while empty. Keep the left wrist available and hide both tools. The socket follows the empty hand. Preserve kick phase during equipment changes.

| Action | Last frame at 60 Hz |
| --- | --- |
| Free_Fin_Cruise | 72 |
| Free_Fin_Sprint | 40 |
| Free_Hatch_Dive | 107 |
| Free_Hatch_Return | 121 |

Run Free.py in Blender 5.2.5 background factory mode and CheckFree.py with Python and Pillow. The latter checks unchanged tracks outside the right arm and socket against the wrist diver, checks the parked lamp, builds four preview loops and refreshes the equipment manifest. Confirm the right glove clears the hatch and changes pose under cover during draw and stow in the package.

## Reproduce

Run Blender 5.2.5 in background factory mode with Motion.py. Run Python Check.py to strip constant whole-body channels, check the rig and durations, and write the hash. Run Blender in background factory mode with Render.py and finish with Python Assemble.py. Render frames are local intermediates. Blender reimport of the channel-filtered file confirmed all three actions. Engine blending and occlusion checks remain with Fable.
