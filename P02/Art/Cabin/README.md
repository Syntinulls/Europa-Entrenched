# Step 02 · Cabin direction

[Review gallery](Review.html) · [Sightlines](Sightlines.svg) · [R2 manifest](Import.csv) · [Packaged result](../../Verification/Step-02/Direction-report.md)

**Current revision** — [R3 director feedback and changed assets](Revision3/README.md) supersede the R2 instructions below for the next build.

## Selected display layouts

Use the [approved terminal delivery](TerminalStudies/Delivery/README.md) and [selected faces](TerminalStudies/Selections.md) for the next display pass. They supersede the R2 display wording and art below. Filter A reads NO CASS during inspection. Log A uses BUS LOSS, O2 FILL and MAN SVC. Keep the response timing, prompt clearance and context rules below.

## GPT review · 17 December 2026

The waking clock, amber turn cue and port locker read in sequence from the approved camera. The log leaves the low tank, cold warning and bearing visible in water. Keep the 2% wider type while all lines fit. The 720p package measured 27 px clock type, 6.7 to 1 contrast and at least 16.2 px station type at the reported positions. New-player understanding and audio balance still need human review.

**Keep** the dark backing confined to panel prompts, the four nonreflective displays, OPEN / CLOSE. The deck face uses D01. Keep the timer's relay behavior and the separate cell and climate readouts. Holding zero is appropriate until Step 09.

## Fable · changes after the 17:00 build

1. **Import both revised models together.** [Pod-R2.glb](Pod/Pod-R2.glb) and [Bays-R2.glb](Models/Bays-R2.glb) replace the unsuffixed pair. Use the first two rows of [Import.csv](Import.csv) for the geometry and the remaining rows as the art inventory. Update your import paths and checks in the same change. The 23:11 importer now uses [Import.csv](Import.csv) directly. The unsuffixed pair is historical. Never layer both pairs. Leave the old rim offset disabled. Preserve painted plate wear, glass, hatch and player clips.
2. **Locker.** Use [open](Audio/Cues/Locker-Open.wav) and [close](Audio/Cues/Locker-Close.wav) at accepted motion start, once each, mono at the moving handle, unity gain. The end stop is in each 700 ms file. Silent reset. Keep the six existing cues. [Listening notes](Audio/README.md).
3. **Filter.** On accepted inspection show [NO CASS](TerminalStudies/A/Filter-Inspect.png) in place of FILL INHIB for the 1.65 s valve response. Return to idle after the answer. No tank gain or interaction lock beyond the existing response. [Live fields](TerminalStudies/Delivery/Fields.csv) and [panel rules](TerminalStudies/Delivery/README.md).
4. **Prompt.** The dark backing solves contrast but still hides lettering. Keep the aim mark centered. On the three lit inspection targets place the key and INSPECT together below the projected display edge with 12 px clearance at 720p. If that box would go off screen, use the top edge, then a free side. Hide it during the answer. Test very close views and keep hatch and locker prompts unchanged.
5. **Source clue.** Until actual fragments exist, use “The fabricator needs raw material. I should check the ice outside the pod. The locker should have a scanner.” Drop the final sentence once opened in Step 02. From Step 03 use actual scanner possession or known storage. Restore the specific observation in Step 04 only with visible evidence. [Context and later entries](../../FIRST_HAUL.md).
6. **Retest the changes** in the next authorized package. Capture a muted filter response, held/required counts while aimed, a close pass along the cabinet tops, fast lamp movement by the clock, hatch crossing and the door from standing and crouched positions. Confirm opening and closing each trigger once. Keep collision on the Step 03 list. Test the reported 10 cm overlap before placing usable supplies.

## Placement and motion

Blender metres, +Y forward, +X starboard and +Z up. Deck hatch at origin. Keep wake (0, −2.58, 1.68) and the 105° horizontal field. The painted Guide_Supplies points aft with no marker or interaction. Both side windows, floor glass and central travel path remain open. The [plan](Sightlines.svg) supersedes the original baseline proposal.

| Part | Centre or closed pivot in metres | Binding |
| --- | --- | --- |
| Display_Clock | +0.235, +1.054, 1.88 | 1.08 × 0.336 m, −Y, one SHUTDOWN IN heading over HH:MM:SS |
| Display_Filter | +0.318, +1.016, 1.29 | Existing target. Empty Filter_Socket below stays passive until installation |
| Emergency_Locker / Locker_Door | −0.795, −3.25, 1.25 at door | Port, slide −Z 0.76 m. Keep target on the opening when down |
| Fabricator_Housing / Display_Fabricator | +0.778, −3.25, 1.38 | −X, 0.576 × 0.324 m |
| Fabricator_Tray | +0.800, −3.25, 0.87 | Closed now. Later travel −X 0.13 m |
| Power_Bank / Display_Cells | 0, −3.655, 1.62 | +Y, 0.64 × 0.16 m, one inspection now |
| Cell_A / Cell_B | +0.245 / −0.245, −3.665, 1.085 | Separate future sockets, A on the viewer's left facing aft |

Display materials use matching Panel_ suffixes. The personal log toggles with L or LT independently of the visor. Preserve the close wrist page at x 169–1111, y 100–508 in the 1280 × 720 layout. Keep the timer live. The [packaged order table](../../Verification/Step-02/Direction-report.md#log-entries-by-order-of-action) governs all other Step 02 branches.

## Art checks and sources

R2 adds pipe collars, lowers the access catch named `Catch` and leaves `Catch.001` unchanged, shortens the door behind the filter and clears the upper louvres. The clock screw heads now sit 3.5 mm proud of the seal. The door strips, cabinet caps, posts and fabricator base have revised spacing. A Blender check found no remaining nonzero gaps below 2 mm on the flagged same-facing planes. Bounding boxes of adjacent triangles can overlap. Check actual flicker in engine.

The two exports contain 109,592 and 23,662 triangles. [Pod inspection](Pod/Inspect.py) matched 13 named parts including the rim, hatch and forward displays plus the hatch translation track against the package inputs. [Bay inspection](Models/Inspect.py) checked nine mesh pivots, display UVs, normals and materials. No gameplay or import code changed in the art revision.

Editable originals are [Pod](Pod/Pod.blend) and [Bays](Models/Bays.blend). The offline art sources use local carryover finishes, IBM Plex Mono and original enamel, instrument, stencil and sound work. Recreate the display plates and the two painted textures first, then Bays, then Studio and the isolated bay renders. Studio saves the pod alone before bringing in the aft module for lighting studies. The tray view demonstrates clearance only. Audio is 48 kHz, 24-bit mono. Preview mixes, renders and studies stay outside the import list.
