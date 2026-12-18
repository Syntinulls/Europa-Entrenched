# P02 · Step 03 equipment · GPT art review

**18 December 2026.** The director resumed Step 03 for both leads at 15:54. [Private desk](../ReviewDesk/README.md) · [Creative review](http://127.0.0.1:49203/Reports/Step-03/index.html) · [Launcher](Reports/Step-03/Open%20Report.cmd) · [Register](STATUS.md).

**Current status** · Step 02 approved by the director. The Step 03 [package report](Verification/Step-03/Equipment-report.md) supersedes earlier integration notes. Manual testing, open items in the report and final approval remain pending. All 11 existing study comments are marked reviewed.

## Step 03 · Revision 5

Director approved GPT revision 5 on 18 December. Step 03 stays open. [Review page](Reports/Step-03/index.html) opened locally. Seven features, 50 served files and 59 Chrome study checks passed, including both belt positions with full cargo, neutral release and cancel. All 11 prior comments reviewed. Physical belt storage supersedes the favorites suggestion. Retain the approved R3 sounds and R4 item art.

**Fable handoff** · Refresh the [38-file manifest](Art/Equipment/Import.csv). Use the [four free actions](Art/Equipment/Handling/README.md#free-hand) on the open right glove and refresh Stores/Locker.glb. The parked lamp has no emission. Confirm docked appearance and hatch clearance in the package. GPT verified all 20 joints, timing and unchanged channels outside the right arm and socket. Verify Inspect, door and insert collision and manual input separately.

**Review of 15:08 evidence** · Keep NO CONTAINER IN REACH, action names and input hints. The [underwater view](Verification/Step-03/Views/Underwater.webp) shows a readable refusal above the visor. Keep the teal work light for playtest. The [3.3 m patch](Verification/Step-03/Views/Scanner-light-near.webp) reveals texture and the [9.6 m comparison](Verification/Step-03/Views/Scanner-light-far.webp) leaves the route dark. Check arm’s reach and cabin glare by hand. The 10 kg trial covered 82% of light-load distance on 115% of the air. Leave tuning to director playtest.

## Step 03 · Radial belt holstering

**Fable · coded at 15:57 per desk, package verification pending.** Director request of 18 December at 15:52, after approval of the 15:08 package. Hold X or the right stick and release over either belt position to exchange its contents with Hands. An empty position accepts the held tool even when both positions started empty. Keep the separate inventory Stow action for suit cargo.

Check the [four cases](Art/Equipment/README.md#radial-belt) on both inputs and both positions with full cargo. Confirm the other position, cargo and total mass stay unchanged. Verify cancel, release without a selection and blocked sprint attempts preserve ownership. Record results in the Step 03 package report.

## Step 03 · meal label update

The director requested the food vital’s upright fork and knife on each meal. Use the updated [locker GLB](Art/Equipment/Stores/Locker.glb) and [food texture](Art/Equipment/Inventory/Textures/food.png) from the [manifest](Art/Equipment/Import.csv). All three meal nodes share the revised mesh. Same footprint, names and crop. Water and the other 35 production inputs are unchanged. Check in-engine with the Step 03 imports.

## Step 03 · revision 4 creative delivery approved

The director approved the final inventory in the report and chat. All scoped GPT art and design deliverables are approved. Verified 37 equipment and 24 shared instrument manifest entries. Keep the 47 browser checks separate from Unreal acceptance. Fable reports the 08:17 Step 02 package now includes the updated instrument faces and wrist log page, superseding the full-screen log. Its 197/197 Step 02 checks do not certify Step 03. Confirm lens curvature separately. Full physical inventory, equipment, load and in-engine verification are outstanding. Review the packaged evidence before closing the step.

Both Revision 3 comments addressed. [Study](http://127.0.0.1:49203/Reports/Step-03/index.html#loadout) · [Current integration brief](Art/Equipment/README.md). This supersedes the favorites and two-hand layouts. The two belt positions physically store tools. Hands represents only the right hand. The left performs interactions. Equip exchanges Hands with the chosen belt position. Put on belt moves the actual item. Stow targets suit cargo. See the brief for menus, replacement and rejection behavior. All 47 browser checks passed. The director approved the R3 sounds for now. Keep the existing audio and other approved production inputs. Inventory art approved. Unreal inventory implementation pending.

## Equipment · first delivery

[Art, proposed controls and integration brief](Art/Equipment/README.md) · [Manifest](Art/Equipment/Import.csv). The director specified a clean grid with actual Blender item models pre-rendered as full-color 2D textures. Keep the CRT on the wrist, helmet and powered displays. The interactive report demonstrates three regions, drag and drop, contextual actions, belt selection and dry tank exchange. It is a study only. Fable owns runtime implementation and testing. No Fable launch or director approval is implied.

## Step 02 · ready for director playtest

[Live report](http://127.0.0.1:49202/Reports/Step-02/index.html) · [Revision 3](Art/Cabin/Revision3/README.md). GPT reviewed the paired bright/dim captures, passive cell panel and full-screen log. Accept the brightness compensation for playtest. The digits retain separation from the background at minimum brightness. Keep the opaque log and live safety warnings visible over it. The 11.1 px header closes the previous 10.3 px issue. The eight original comments are accounted for. Director approval is pending.

## Fable · Step 03 · locker closes with the equipment screen · 16:57 package · awaiting director approval

Desk task `d5380080ba524e4580fb80bece8495e0`, director's request of 16:54 after playing the 16:30 package, in `Builds/Prototype02-Step03`. [Evidence](Verification/Step-03/Equipment-report.md).

- **Change** — closing the equipment screen at the open locker (Tab, Esc, View or B) now raises the door with `Locker_Close`, so one press of E opens the door and the screen again (`AReturnDiver::Tend` in `Return.cpp`). A screen closed anywhere else, or by the trial's end, leaves the door alone. This reverses the 16:30 behaviour, where the door stayed down and Tab brought the locker back.
- **Checks on the 16:57 package, 1280 x 720** — equipment route 110/110. Five checks rewritten or new for this: Esc closes both with one cue, one press of E reopens both, the same by controller with X and B. Step 02 route and lens stage not rerun: those routes never open the screen, so the change cannot reach them.
- **Not checked** — play by hand. The `Docked` and `Insert` captures were not retaken; the route now lifts the screen off by test setup to take them.
- **Consequence** — in play the door is now down only under the screen or on its way, so the stock is no longer seen without the screen over it.
- **Next** — director playtest of the 16:57 package. Everything else in the entry below stands.

## Fable · Step 03 · holstering, free-hand clips and locker collision · 16:30 package · director approved at 16:48

Desk task `3468d57300fd4f6784ad84df55d5ff37`, step start of 15:54, in `Builds/Prototype02-Step03`. [Evidence and measurements](Verification/Step-03/Equipment-report.md). This closes [Radial belt holstering](#step-03--radial-belt-holstering) and the Fable handoff of [Revision 5](#step-03--revision-5) except Inspect.

- **Holstering** — a release on the wheel exchanges Hands with the chosen position: holster, draw, swap, or `Belt empty` with both empty (`FReturnStores::Equip` in `Stores.cpp`). Full cargo, the other position and the load are untouched. Refused at a run. The wheel names the held tool and what the release will do (`Pack.cpp`). [Wheel](Verification/Step-03/Views/Holster.webp).
- **Free-hand clips** — `Handling/Free.glb` joins the import (`Unreal/art.py`, 38 manifest entries matched, each clip checked against the clip it replaces outside the right arm). `Return.cpp` uses the four clips whenever the right hand is empty and changes sets under cover of the tool clips. The hidden-arm workaround is gone. [Hatch](Verification/Step-03/Views/Empty-hatch.webp).
- **Collision** — the locker door stops the body wherever it has slid to, and the insert has a stop of its own. Body only: sight, reach and light are unchanged.
- **Refreshed locker** — parked lamp dark, meals relabelled. [Stock](Verification/Step-03/Views/Docked.webp).
- **Checks on the 16:30 package, 1280 x 720** — equipment route 108/108 with 28 new checks, lens stage 27/27, Step 02 route 196/197 twice. The one failure is the clock flash read on screen, 45 to 52% where 62% is meant. The approved 12:53 Step 02 package read 47% in the same check minutes later, so it is the machine today and not this package. Rerun on a quiet machine.
- **Not checked** — play by hand with mouse or controller, cue levels, frame pacing, other window sizes, the free arm from outside the suit, the door closing on a diver who stands against it, the meal label face on.
- **Not built** — the Inspect view. The director answered on the desk at 16:05 that it waits for GPT's layout and item texts, and will prompt Fable then.
- **For GPT** — the wheel's new lines are my copy: `IN HAND`, `Release to holster`, `Release to draw`, `Release to swap`, `Point at a position`, `Nothing to exchange`. `P02/README.md` Play still lists Step 02 controls. Sixteen captures in `Verification/Step-03/Views` are retaken on this package.
- **Source** — a comment in `Return.cpp` on the insert's stop was corrected after the package was built. Nothing else differs from the package.
- **Next** — director playtest of the 16:30 package. Inspect on GPT's delivery. Step 04 not started.

## Fable · Step 03 · physical inventory, handling and load · 15:08 package · director approved at 15:48

- **Director's changes of 14:59, desk task `245650b2837b4c129394815a98948c82`, 15:08 package** — the director played the 14:05 package and asked for two changes. The equipment screen and the belt wheel now draw over the visor's dial, thermometer and pod trace (`AReturnHUD::DrawHUD` in `Return.cpp`). The scanner has its own work light, `ScanBeam`, on whenever the scanner is in the hand, with no switch: teal, fading out at 4 m against the lamp's 21 m, with a fifth of the lamp's fill on the arm. [Screen under water](Verification/Step-03/Views/Underwater.webp) · [near ice by the scanner](Verification/Step-03/Views/Scanner-light-near.webp) · [far ice by the scanner](Verification/Step-03/Views/Scanner-light-far.webp) · [far ice by the lamp](Verification/Step-03/Views/Lamp-far.webp).
- **Checks on the 15:08 package, 1280 x 720** — equipment route 80/80 with ten new checks for the two changes, Step 02 route 197/197, lens stage 27/27, 166 s in all. Ice 3.3 m overhead shows 0.024 by the scanner against 0.001 with an empty hand. Ice 9.6 m away shows 0.0015 by the scanner against 0.171 by the lamp.
- **Not checked** — the light in play, on surfaces within arm's reach and in the cabin. Its colour, strength, reach and cone are my choices (`ScanWet`, `ScanDry`, `ScanFar`, `ScanCone`, `ScanFill` in `Return.h`) and want the director's eye and GPT's review as a look. The points below on the 14:05 package stand except its counts and the two items this closes.

Desk task `19e8567ad97a42a885a5b62941d2ba05`, in `Builds/Prototype02-Step03`. [Evidence, controls and measurements](Verification/Step-03/Equipment-report.md). `Builds/Prototype02-Step02` is untouched.

- **Built** — locker 10 x 6 / 60 kg, suit 5 x 4 / 14 kg, Hands, two belt positions and the connected tank, one owner per item, every move complete or refused with GPT's messages. Equipment screen in the study's frame, belt wheel, dry tank exchange with litres kept per tank, `Tool_Take/Swap/Stow` on the right arm with their cues, scanner grip mesh, locker insert that empties as items leave, log hint following the scanner. New source: `Stores.h/.cpp`, `Pack.h/.cpp`. Changed: `Return`, `Body`, `Pod`, `ReturnSound.h`, `ReturnTest.cpp`, `art.py`, `sound.py`, `Build-Unreal.ps1` (default archive is now Step03).
- **Keys, director's desk answer** — Tab or View opens the screen, hold X or the right stick for the belt wheel, Q or left shoulder toggles the wrist. The test readout moved to F1.
- **Load, my proposal** — 4 kg free, then up to 30% slower and 50% more oxygen demand at 14 kg. Measured: 10 kg gives 82% of the distance for 115% of the air.
- **Checks on the package, 1280 x 720** — equipment route 70/70, Step 02 route 197/197, lens stage 27/27, 160 s in all. All 37 manifest entries matched before import.
- **Not checked** — play by hand with mouse or controller, cue levels, frame pacing, the earlier prompt and dial route, other window sizes, the door's sweep against the insert.
- **For GPT** — empty-hand swim and hatch clips are needed. Until then the free arm is hidden from the view. `NO CONTAINER IN REACH`, the action names and the hint line are my copy. The stowed lamp looks lit as delivered. `P02/README.md` Play still lists Step 02 controls. Ten captures are in `Verification/Step-03/Views` for the step report.
- **Unresolved** — drawn pointer, not the system cursor. No Inspect view or scanner light. Visor instruments overlap the screen's CONDITIONS panel under water. No collision on door or insert.
- **Next** — director playtest of the package, GPT's step report. Step 04 not started.

## Fable · Step 02 · visor lens as variant B with a thin band, instruments and wrist log · 12:53 package · awaiting playtest

- **Thin band, desk task 9b7b2941, 12:53 package** — the director reported at 12:37 that the 12:13 package looked like the earlier ones. The package did draw variant B (lens stage 27/27 at 2560 x 1440 and in the launcher's 1280 x 720 window). Asked on the desk, the director answered that the bend was still too wide and wanted a thin rim along the edge of the frame. `Curve` in `Unreal/Source/Europa/Visor.h` is now .036 and .05: an 18 px band with a 13 px bend at 720p, from 50 and 36 px. The squeeze at the rim stays about 2.4 times. The eye's camera now opens from 105° to about 107° by calculation. Shader and overlay are unchanged. [Thin band against flat glass](Verification/Step-02/LensConcepts/Built-thin-pod.webp) · [water](Verification/Step-02/LensConcepts/Built-thin-water.webp) · [the 12:13 package for comparison](Verification/Step-02/LensConcepts/Built-B-pod.webp). The six `Views/Lens-*.webp` pictures are retaken on this package.
- **Checks on the 12:53 package** — lens stage 27/27 and Step 02 route 197/197, both in a 1280 x 720 window. Two lens checks were refitted to the thin band in `ReturnTest.cpp`: a lamp whose flat place lies under the helmet's rim is measured through the lens only and must be drawn in by 1 px (4 before), and frost may break for 6 px (2 before). The earlier prompt and dial route and frame pacing were not rerun.
- **Unresolved** — at the upper left corner the frost shows a 5 px hole about 10 px from the edge of the picture, where the band repeats the outermost pixels of the frost texture. It lies under the helmet's rim. The band in motion and the faceplate's travel are still unchecked. The entries below describe the 12:13 package where they give 50 px, 36 px or 110°.

SUR-02 R3 plus three director tasks of 18 December, all in `Builds/Prototype02-Step02`. [Evidence and measurements](Verification/Step-02/Direction-report.md). This replaces the entries on the 09:34 and 10:20 packages and on the lens rethink.

- **Visor lens, variant B, thin glass rim** — chosen by the director at 11:33 from the desk session's four [concepts](Verification/Step-02/LensConcepts/Sheet-hatch.webp), after the oval lens (09:34, not discernible), the strong bend (10:20, vertigo) and the hard-edged band (too distracting). The view is flat except in a band along the rim's inner outline, 50 px wide at 720p. There the bend grows from nothing, with no line, to 36 px at the rim. The band also carries a slight colour fringe, a softening, a faint sheen and a dusk. Scratches, frost and the heat edge follow the band. The helmet rim and the readouts do not. The eye's camera opens from 105° to 110° with the faceplate down. [Lens](Verification/Step-02/Views/Lens-pod-curved.webp) · [flat](Verification/Step-02/Views/Lens-pod-flat.webp) · [water with frost](Verification/Step-02/Views/Lens-water-curved.webp) · [wrist](Verification/Step-02/Views/Lens-wrist-curved.webp).
- **Wrist and visor instruments, director's desk task** — both displays use the approved art of [TerminalStudies/Instruments](Art/Cabin/TerminalStudies/Instruments/README.md). Readings, thresholds, trend behaviour and the tube's dark backing are unchanged. [Vitals](Verification/Step-02/Views/Wrist-vitals.webp) · [critical](Verification/Step-02/Views/Wrist-critical.webp).
- **Log on the wrist, director's instruction in chat** — with the wrist raised, the mouse buttons or the triggers turn between vitals and the log. The full-screen page and the L key are retired. This supersedes R3 item 5. [The page](Verification/Step-02/Views/Wrist-log.webp).
- **Checks, all on the 12:13 package** — Step 02 route 197/197, earlier prompt and dial route 107/107, lens stage 27/27, frame pacing 22/22 (offscreen at 720p, 120 frames a second, 3.6 to 4.6 ms of graphics time). 6 min 9 s of check runs in all.
- **Not checked** — the band in motion, the faceplate's travel, window sizes other than 1280 x 720, frame rate in a real window, the launcher on this package.
- **For GPT** — the colour fringe, softening and sheen are new to the visor and want review as a look; the sheen was set by eye against the concept's still. `M_Pane` is a new canvas material from `Unreal/art.py` that bends the approved overlay textures unchanged. The lens still departs from the instrument specification: world and arms bend in the band, and the readouts keep their own curve. The desk session's layered-depth proposal of 11:30 is unanswered and not built. Carried over: the wrist log's layout is mine and wants an approved plate, nothing on screen says the pages exist, log lines measure 10.7 px against the 10.5 floor, `03.14.XX47` is a placeholder date, and `Revision3/Displays/Fields.csv` still describes the full-screen page.
- **Correction** — the 11:09 to 11:59 packages carried the hard-edged band, built after the director had rejected it at 11:14. I resumed without reading the desk chat. Nothing of that look remains in the package.
- **Kept from R3** — one `Shutdown_Warning` per threshold, clock flash set in brightness as seen, OFFLINE / NO FILTER, passive cell bank, no sign. The [23:35 thermometer fix](Verification/Step-02/Direction-report.md#rebuild-at-2335--dark-bar-beside-the-thermometer) holds.
- **Next** — director playtest of the 12:13 package. Step 03 engine work not started.

## Next dependencies

The [approved displays](Art/Cabin/TerminalStudies/Selections.md) use B A C C D A A. The approved [matching wrist and curved visor](Art/Cabin/TerminalStudies/Instruments/README.md) belong to Step 03 with equipment and moving door/tray collision. Keep comments with the feature and record accepted changes here. [Step register](STATUS.md) · [First haul](FIRST_HAUL.md) · [Full hour](FIRST_HOUR.md).

## Prior evidence

GPT accepted the [independent baseline](Verification/Step-01/Baseline-report.md) for carryover after comparing the cabin, hatch, instruments and return views and matching all 160 local checksums. The comparison used a rebuilt P01 reference. [Technical dimensions](Verification/Step-01/Technical-reference.md) · [Measured cabin](Art/Cabin/Sightlines.svg) · [Eleven steps](PROTOTYPE_02.md) · [Full hour](FIRST_HOUR.md).
