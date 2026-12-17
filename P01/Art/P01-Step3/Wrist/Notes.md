# P01-B/C · Wrist check

[Motion](Wrist.webp) · [Held pose](Wrist.png) · [Editable rig](Diver.blend) · [Import candidate](Diver.glb)

The elbow leads outward, the forearm rolls to present the glass, and a small vertical settle absorbs the stop. The rigid glove angles away from the eye. Finger shape, reach and grip geometry remain unchanged. At 70° horizontal and 1280 × 720 the glove spans 296 px and the screen spans 343 px. The preview has sample values. The export keeps the live screen blank.

**Playback proposal for Fable.** Wrist_Check runs frames 0–26 at 60 fps (0.433 s). Hold the last pose and reverse from the current time for release, about 0.33 s from full extension. Avoid applying a second ease. Verify both loadouts, swimming, lamp clearance, reversals and hatch interruptions. Confirm dial and DRAW readability with the existing water treatment. Keep CabinEmpty unchanged.

The export contains 20 joints, 21 meshes and 14 actions. Sample inputs and outputs match the previous export byte for byte on the other 13 actions. The director approved the gallery conditional on reducing the held tilt. The authored angle now settles at 6° instead of 9°. Unreal verification remains open.

Rebuild with background Blender 5.2 using `-P wrist.py -- deliver` and then Python 3 with Pillow using `proof.py`. These use the original P01-Final diver and screen references. The loop includes holds for visual review.
