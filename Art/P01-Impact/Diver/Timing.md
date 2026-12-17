# Hatch impact · Diver timing

Use [Diver.glb](../../P01-Final/Diver/Diver.glb) for both crossings. [CabinEmpty.glb](../../P01-Final/Diver/CabinEmpty.glb) contains only the four free-hand cabin actions. Refresh both for the revised chest plate, fabric caps and dark crown ends. Both retain the 20-joint rig. The external helmet has a single sliding visor and a dark cavity.

## Crossing cues

Time starts at the key press. The animation uses the nearest frame at 60 fps. Keep the authored durations and align world movement and effects with the event times. The review loops hold their endpoints for viewing.

| [Dive](../../P01-Final/Diver/Hatch_Dive.webp) | Frame | Seconds |
| --- | ---: | ---: |
| Seal with steady grip | 0–18 | 0–0.30 |
| Bring legs together and brace | 45 | 0.75 |
| Boot slap | 53 | 0.88 |
| Glass impact | 70 | 1.17 |
| Air pocket closure, release the brace | 75 | 1.25 |
| Cruise pose | 107 | 1.78 |

| [Return](../../P01-Final/Diver/Hatch_Return.webp) | Frame | Seconds |
| --- | ---: | ---: |
| Reach as glass clears the water | 28 | 0.47 |
| Pull through as boots clear | 43 | 0.72 |
| Land on bent knees | 78 | 1.30 |
| Deepest compression | 82 | 1.37 |
| Upright with extended lamp | 93 | 1.55 |
| Release visor with steady grip | 94–121 | 1.57–2.02 |

## Checks for Fable

- Eye-relative actions leave travel to the crossing system. Match the deck height to the ankle during compression. The left hand gestures through the pull without a fixed handhold. Check clearance inside the trunk and fin visibility at both dry endpoints.
- Preserve the pose on reversal. Check the visor, grip, air source and cue cancellation on either side of each impact. Avoid doubling the visor movement with standalone helmet actions.
- [Inspect](../../P01-Final/Diver/Inspect.png) keeps the display low during contact at frame 24. Compare the temperature dial with the mineral playtest view at 720p. Leave identification targets in place.
- Check both loadouts from behind while crouching and swimming where applicable. The Blender [round trip](../../../Verification/ImpactDiver/measure.py) measured less than 0.001 mm of socket separation across all 14 full and four free-hand clips, and no measurable lamp motion during visor travel. Check material appearance, loaded rig and camera alignment separately in Unreal.

[Pose comparison](../../../Verification/ImpactDiver/Poses.jpg) · [Crouch](../../../Verification/ImpactDiver/Cabin_Crouch-030.png) · [Cruise](../../../Verification/ImpactDiver/Fin_Cruise-000.png) · [Socket measurements](../../../Verification/ImpactDiver/Socket.txt)
