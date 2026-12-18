# Step 01 · Creative baseline

**GPT delivery · 17 December 2026.** [Asset inventory](Inventory.csv) · [Cabin plan](Cabin.svg) · [View comparison](Review.html). P02 capture and runtime verification are pending. The behavior reference is the approved P01 10:22 package. The original source revision is `a0e929a`.

## What to carry forward

The inventory covers 169 files. Paths are relative to the original Art folder and identify provenance. Fable should map runtime inputs to the self-contained P02 project. Never load a sibling prototype at runtime. Keep these references out of the importer.

| Group | Files | Use |
| --- | ---: | --- |
| Base | 7 | Pod, diver with lamp, empty hands, Barrens, mineral, visor seal and scratches |
| Revision | 2 | Take only Wrist_Check from the revised diver and the worn plate color from the later pod work. Keep the base rig and hull. |
| Water | 79 | Plunge bubbles, draining glass, trunk rings, plume and wet deck. Preserve the original timing and order. |
| Exposure | 6 | Two stages each of breath loss, heat and frost |
| Audio | 53 | 15 original cues and beds, 11 additional cues, 24 hatch cues and three helmet lines |
| Type and license | 2 | IBM Plex Mono Medium and its SIL OFL 1.1 notice. Include the notice with the build. |
| Manifest | 3 | Preserve source hashes and row coverage when mapping files |
| Editable | 8 | Blender sources for future art work, including lamp and wrist dependencies. Preserve imported exports during baseline comparison. |
| Study only | 9 | Eight display studies and the alternate pod GLB. Keep these out of runtime selection. |

All 135 entries in the three original manifests matched SHA-256 before transfer. This verifies the source inventory only. The movement and visor animations, procedural instruments, underwater fog, lamp and cue timing also depend on Fable's runtime carryover. The approved diver holds the lamp at right and wears the monitor at left. Preserve the 26-frame raise at 60 fps, dry visor removal and single sliding tinted window.

## Matched views requested from Fable

Capture at 1280 × 720 with default settings and record the actual camera transform, field of view, lamp, action and build. Use the same heading and exposure for each comparison. Keep measurement overlays separate. The supplied plates mix Blender, editor and earlier packaged references. They cannot establish a pixel match to 10:22.

| Key | Frame to deliver | Check |
| --- | --- | --- |
| A | Standing at spawn facing forward, then a downward glance left | Upright windows and floor port stay readable. The amber rim and exit control remain distinct. No visor in breathable air. [Cabin](A-Cabin.png) and [filter](A-Filter.png) are Blender studies. No approved 10:22 spawn capture survived. |
| B | Look upward just beneath the hatch, then move slightly across the rim | Closed and open plates clear the body. No flicker at grazing angles. Compare [underside geometry](B-Underside.png) and the lower row of the [editor comparison](B-Rim.png). Keep the importer offset once until a corrected source replaces it. |
| C | Raise the wrist in water and air, including a changing temperature | Compare [instrument crops](C-Wrist.png). Three possible arrow counts, fixed left position, clear TEMP and a single DRAW line. A held lamp stays independent of the visor. |
| D | Look home with flashlight off at peak flash from 12, 24, 35 and 54 m, then turn with flashlight on | Match [return falloff](D-Return.png). No lights at 35 m or farther. No duplicate beam during a [30 fps sweep](D-Sweep.png). A muted return uses the visor trace. |

## Sound and rights

Preserve the three ocean layers at unity and the original gain settings. Overall level 1.4125, cabin 1.6, hull 1, breaths 0.59, seal 0.70, release 0.85, lamp and wrist 0.60, wrist alert 0.78, low air 0.82, speech 0.80, beacon 0.55 and distant events 0.90. Use the 4.4-second clock and 80 ms paired flash. Keep the entry rush free of a boot slap. The return has a muted double contact with a short metallic room tail.

Use only the three finished Helmet WAVs for speech. Microsoft Zira Desktop was accepted for prototype use by the director. Commercial rights remain unresolved. Keep the provenance note and replace or clear the voice before commercial release. Preserve project notices and the font license. No new music or extra threat cues during matching.

## Cabin sightlines for the next step

The [plan](Cabin.svg) uses authored Blender coordinates in metres, +Y forward and +Z up. The hatch is the origin. Confirm collision and reach in the package. The proposed positions are for a later layout pass only.

Keep the central route from spawn to the hatch free. Put the countdown on the forward service face where the player first looks. Keep filter status beneath it. Use the existing aft locker on the left for supplies and investigate the right bay for a recessed fabricator. Do not swing a cover across the floor port. On inspection, show the cell fault first, give the filter its own fault line, then reveal the manual repair materials at the machine. Confirm actual sightlines and arm reach before detailing.
