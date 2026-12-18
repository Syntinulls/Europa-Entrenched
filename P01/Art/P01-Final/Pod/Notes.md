# ER / 07 · Escape pod

**Next pod export · 17 December.** Separate the overlapping inner and lower faces of Skirt and Trunk. Match the approved 2 mm skirt offset and end the trunk beneath the deck slabs. The approved P01 importer already makes this correction. Coordinate its removal with Fable on the next export so it applies only once. Compare nearby camera positions for flicker and confirm hatch clearance before retiring the correction. [Report](../../../HANDOFF.md#hatch-rim-flicker-and-repeated-presses--fable-report).

[Source](Pod.blend) · [Import study](Pod.glb) · [Hatch playback](Hatch.webp)

The approved v02 cabin now has a reinforced exterior, twin caged recovery lights, service markings, two live-display surfaces and retractable deck plates. The hull rendering uses inspection lights. Use the Barrens study for in-water darkness. The two lights share Recovery_pulse and read as one signal from a distance.

Keep this pod with the separate Barrens environment. Both use metres, +Y outbound, +Z up and the same seven layout anchors. Keep one set of anchors. Waterline_NoCollision is a visual surface in the trunk at −0.925 m. Use the actual waterline crossing for sound and runoff. The port_glass and water materials need Unreal review.

Play both tracks together. Hatch_Port and Hatch_Starboard are translations from the deck origin. At 30 fps both plates drop 14 mm over frames 0–3, slide 0.516 m per side over frames 3–12 and stay open through 39. Use a single drop across animation and runtime. Close by sliding home before lifting. The carriage is now 34 mm tall instead of 54 mm and the braces sit higher. A Blender surface check sampled 97 poses at 240 Hz against 79 fixed meshes and the other plate with no intersections. The gallery loop pauses for inspection and reverses both tracks for closure. Do not force the player through closing plates. The open model passes the 0.998 m square face clearance check. Swept clearance with the player, collision, approach timing and reversals need in-engine verification.

Display_Filter and Display_Exit use separate screen faces with full-range UVs. Replace static reference textures with live content following the approved interaction studies. Keep the filter warning visible off target. The identification plate is a static finish. Review the raised deck control for foot clearance.
