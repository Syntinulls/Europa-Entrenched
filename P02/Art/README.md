# P02 · Creative delivery register

**Step 07** · [Vitals 02](Vitals/Review02.csv) and [Provisions 01](Vitals/Provisions/Import.csv) approved for game use. [Credits for external sounds](../../AUDIO_CREDITS.md) · [Review report](../Reports/Step-07/index.html) · [Implementation status](../HANDOFF.md#survive-the-full-hour)

**Step 05 complete** · [Fabrication](Fabrication/README.md) · [Interaction and repair](Interaction/README.md) · [08c sound selections](../Reports/Step-05/index.html#voices) · [Deposits 10](Deposits/README.md). See [approved package and dependencies](../HANDOFF.md#step-05-closeout).

**Status** — [Step 03 equipment](Equipment/README.md) R5 approved. [Step 02 R3](Cabin/Revision3/README.md) approved. See the [baseline review](Baseline/README.md). GPT owns all artwork, models, source scenes, textures, animation, UI, scene composition and sound. Fable owns runtime materials, collision, code, data binding, imports, playback and performance. New sources belong under this folder grouped by subject. Give each asset one working source and one current export.

| Batch | Step | GPT delivery | What Fable needs to supply or verify |
| --- | --- | --- | --- |
| A · Carryover | 01 | Inventory of reusable art, fonts, notices, oxygen voices and cue levels. Reference frames for floor window, visor, hatch, lamp and pod. | Confirm baseline import and file formats, material slots, scale, view bounds and original timing. Flag any source that still points outside P02. |
| B · Cabin | 02 | Sliding locker, fabricator shell and tray, clock, cell bank and empty filter socket. Occupied state arrives with installation. Interior layout with reach volumes, access and clearance views. | Agree interaction origins, pivots, collision and sightlines before detailing. Render from player height at rest, crouched and beside open doors. |
| C · Displays | 02–03 | Fault, held/required, offline, running, ready and full readouts. Log pages, grid, mass meter, hand and belt focus, starter equipment icons in Step 03 and later material and part icons as each is introduced, blocked-state messages and action glyphs. | Supply available pixel bounds and input actions. Test focus, wrapping, readability in air, inventory over frost and subdued motion settings. |
| D · Hands and supplies | 03–04 | Scanner casing, short-range emitter, scan readout, spare cylinder, kit, rations, scanner grip, swap, reach, stow and dry tank exchange. Reuse the approved left-arm reach and lamp where suitable. | Confirm grip sockets, attach frames, wrist visibility, cancellation and occupied-hand behavior. Capture first-person and external poses. |
| E · Ice route | 04 | Ice lip, split ridge, far band and side branch. Copper, iron and carbon each get an embedded source, detachable fragment, depleted scar and matching thumbnail. Placement plan includes approach, turn and return views. | Agree coordinates, hand reach, targeting and depletion boundaries. Check silhouettes with lamp, scanner, heavy frost and dim ambient light. |
| F · Repair | 05–06 | Medium, cassette and seated variant. Manual repair, tray, processing, pickup and insertion motion. A physical change visible from the cabin door confirms filter operation. | Supply interaction timings, input rejection points and job milestones. Bind motion and sound to actual state changes. Check clearance at every interaction. |
| G · Sound | 02–09 | Separate locker latch, tool draw, scan accepted/failed, three mineral contacts, repair latch, motor cycle, output, cassette seating, air valve, filter idle/stop and distant counter-rhythm. Provide a short listening sequence and individual sources. | Agree spatial origins and event names. Verify start/stop, overlap, repeated input and relative levels against breath, beacon and speech. No additional musical layer proposed for the opening. |

## First-hour additions

| Batch | Step | GPT delivery | Fable integration and acceptance |
| --- | --- | --- | --- |
| H · Survival | 03, 07 | Five-vital visor and wrist layouts, worn slots and condition readouts, ice sample, meal and drinking rations, use motions, weakness and recovery cues. | Bind all five live values. Verify low oxygen alongside dehydration and frost, single-use inventory feedback and readable dry-cabin states. |
| I · Descent | 08 | Stair-step rock silhouettes, sandy landing, common nodules and fragments, cave bend, air surface, dry ledge and reach study. A simple temporary rock marks the unique ingredient. Sparse underwater and enclosed air sound beds. | Confirm traversal dimensions, air boundary and transitions before detailing. Test the empty chamber with controller, a full pack and the light off. No creature, prop collection or lore pass. |
| J · Power | 02, 09 | Damaged bank and sockets, common core set, replacement cell, countdown numerals, warning rhythms, two installation states, stable state, startup and shutdown audio. Supply before/after views and close-up hand clearance. | Place the panel in the waking sightline, confirm timer accuracy, feedback on each completed socket, interruption at zero, independent filter state and no duplicate audio. |

## Visual and audio direction

Use functional tools, heavy fasteners, chipped paint at contact points, abrasion around sockets and cold condensation away from handholds. Keep readable labels despite the wear. Use monochrome green phosphor, stable scanlines and modest bleed. Identify minerals by shape and surface under the lamp. Avoid glowing loot, outlines and floating objective icons.

Keep the strobe's near-field amber, the dark water and the opening drop into emptiness. Make a tiny hand contact sound close and dry inside the suit. Let the filter motor sound mechanically plausible in the cramped cabin. The sound that outlasts it should suggest distance below the floor. It must remain distinct from the directional beacon.

## Transfer checklist

1. Fable supplies dimensions, camera, reach, sockets, expected file types and state names. GPT returns a measured blockout or timing study before final production.
2. GPT supplies editable Blender sources and exports with units, orientation, object names, pivots, material assignments, collision intent, texture channels and resolution. Include action names, frame rate, duration and contact frames for animation. Use the P01 import conventions unless a change is agreed.
3. The Step 02 export incorporates the 2 mm rim correction. Keep the importer offset disabled. Compare nearby views and opening clearance before acceptance.
4. Supply editable instrument artwork, transparent layers, fonts and licenses, layout anchors and representative 720p frames. Provide 48 kHz WAVs, mono spatial emitters or stereo beds as appropriate, loop boundaries, timing notes, source rights and relative levels.
5. GPT records path, revision, size, checksum and dependencies in the local delivery register when files exist. Fable confirms checksums, import and in-game captures. GPT compares delivered and in-game appearance and sound. The director decides approval.

Keep the prototype-only Zira permission question visible. Resolve or replace the voice before commercial use. New work must not depend on the retired P01 crossing video or any absolute path from the old workspace.
