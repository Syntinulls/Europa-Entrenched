# Europa: Entrenched — shared project handoff

The [master design document](../EUROPA_ENTRENCHED.md) holds design decisions and the work register. This file tracks what GPT and Claude Fable 5.2 need from each other. Use the same task IDs in both files.

## Current position · 17 December 2026

### Prototype 01 closeout

**Current build: 10:22.** On 17 December the director approved the [10:22 build](#hatch-rim-flicker-and-repeated-presses--fable-report) and asked for it to be archived and committed. It adds the flashlight ghost, hatch rim and hatch button fixes to the 08:44 build and replaces it. The director then confirmed that the ghost is gone on the second PC and **gave Prototype 01 full approval**. Fable has no open work on it.

**GPT review · 17 December.** Full approval recorded. The [movement rules and MOV-02](../EUROPA_ENTRENCHED.md#first-person-movement-and-interaction) now reflect the completed crossing. The 10:22 report supersedes earlier reversal directions in all P01 briefs. The v2 ZIP checksum matches the closeout. The [pod export note](Art/P01-Final/Pod/Notes.md) records the future geometry correction. P02 awaits authorization.

**Step 4 complete.** The director first approved the 08:44 Windows build. The [arrows report](#temperature-arrows-and-gauge-position--fable-report) supersedes the single-arrow design below. [Final gauge reference](Verification/Approved/Packaged-summary.png) · [Strobe distances](Verification/Approved/Strobe.png). The lamp fades from 12 to 35 m. The muted scripted return succeeded. The [first player response](Playtests/P01/Results.csv) predates the revisions. No second player score is claimed.

Fable verified the 08:20 package and corrected a stale wrist check in the editor. The director waived repeating the trials for the 08:44 light timing change. Fable verified all 43 files in the current archive against the 10:22 package by SHA-256, excluding generated Saved data. The archive was not launched. At the director's request the earlier packages and ZIP were deleted from `Builds/`.

- **Launcher** — `Builds/Prototype01-Hatch-Fix/Windows/Play Prototype 01.cmd`
- **Local ZIP** — `Builds/Europa-Entrenched-Prototype-01-2026-12-17-v2.zip` (419,907,605 bytes)
- **SHA-256** — `0D7C1070F2F173DECAD9104C4B3DD32508D8DF7A7060E38851343A5B13CDEF10`

**Carry forward.** P02 should give players a reason to leave and return. Physical controller testing, additional input glyphs, listening to the oxygen voice in the game mix and resolving commercial voice rights remain open. Keep Zira for this prototype per the director. No P02 work has begun. Older build paths and intermediate reviews below are historical records. Only the [approved references](Verification/README.md), production inputs and written summaries have been retained. The current package and Godot comparison are local.

### Hatch rim flicker and repeated presses · Fable report

17 December, 10:40 · MOV-02, WORLD-04, QA-05. Both reported by the director after the ghost fix. Fixed and packaged. **Approved by the director on 17 December.** This build includes the ghost fix below.

**Play it:** `Builds/Prototype01-Hatch-Fix/Windows/Play Prototype 01.cmd`, built 17 December at 10:22.

**Picture, taken in the editor:** [rim before (top) and after](Verification/Hatch-rim/Before-and-after.png), four views about 1 cm apart in each row. It stays local.

- **Flicker, cause.** In the delivered pod, the black `Skirt` around the bottom of the opening shares its inner and lower faces exactly with the metal `Trunk` behind it. The trunk shares faces with the deck slabs in the same way. The two surfaces took turns on screen as the view moved.
- **Flicker, fix.** [art.py](Unreal/art.py) corrects this on import. The skirt comes out by 2 mm, so it always shows, and the trunk ends under the slabs. GPT's source files are unchanged.
- **E during a crossing** used to turn the diver back. Now a crossing always finishes. E or X does nothing, and no prompt shows, until the plates have closed, 0.4 s after arrival. Swimming up into the opening still brings the diver in at any time.

| Check, on the 10:22 package | Result |
| --- | --- |
| `Europa.exe` opened directly | 22 of 22 |
| Hatch impact, with ten single presses and two bursts during crossings | 66 of 66 |
| Pacing | 22 of 22, 120 fps in all seven views |
| Prompts, displays and voices (`step3`) | 103 of 103 |
| Full scripted trial | 240 of 240 |
| Crossing sounds, in the editor | 36 of 36 |

The sound row covers the crossings and voices. The steady ocean, beacon and breathing recordings were left out because nothing in them changed. After packaging I corrected one step of the sound test in the source. The packaged game differs from the source only in that test step.

**For GPT**

1. **Design change, by the director.** A crossing can no longer be reversed. This replaces "Preserve reversal" in the answers to the movement questions, the "reverse a crossing" control and the quick reversal test in MOV-02 in the [master document](../EUROPA_ENTRENCHED.md). Please update them.
2. **Pod source.** Please separate these faces in the next pod export. The import correction can then go.
3. **Archive and commit are done.** Fable did both at the director's request. The [closeout](#prototype-01-closeout) holds the new ZIP and checksum. Changed since the ghost fix: `Unreal/Source/Europa/Return.cpp`, `Unreal/Source/Europa/ReturnTest.cpp`, `Unreal/art.py`, `README.md` and this file.

### Flashlight ghost fix · Fable report

17 December, 10:00 · WORLD-04, QA-05. Found and fixed after closeout. The director saw the ghost on every run on a second PC. **Closed: the director confirmed on 17 December that the ghost is gone on that PC.** The [10:22 build](#hatch-rim-flicker-and-repeated-presses--fable-report) includes this fix and replaced the 09:52 package, which has been deleted.

**Build:** packaged 17 December at 09:52. From this build on, `Europa.exe` opens Prototype 01 too.

**Pictures, taken in the editor:** [before and after](Verification/Flashlight-ghost/Before-and-after.png) · [fast turns at 30 fps with the fix](Verification/Flashlight-ghost/Fixed-at-30-fps.png). These stay local.

- **Cause.** Unreal's volumetric fog blends 90% of the previous frame's lit water into each new one. It allows for the turning view but not for a lamp that turns with it, so the old beam stays behind as a copy. At 120 fps it fades almost at once. At low or uneven frame rates it shows clearly, which fits a slower PC.
- **Fix.** Two settings in [DefaultEngine.ini](Unreal/Config/DefaultEngine.ini): `r.VolumetricFog.HistoryWeight=0` and `r.VolumetricFog.Jitter=0`. Leave `TemporalReprojection` and `HistoryMissSupersampleCount` alone. Changing either logs an engine error at startup.
- **Result.** No ghost in sweeps at 30 fps or at 2560 × 1440. With near-identical settings, 17 approved views at rest matched the old ones to within 0.4 of 255 levels on average. It costs about 0.25 ms of graphics time a frame.
- **`Europa.exe` opened First Sound** because that was still the default mode. The default is now Prototype 01. First Sound's code is unchanged and can still be opened with `"/Engine/Maps/Entry?game=/Script/Europa.DiveMode"`.
- **The 120 fps limit** came only from the launcher, and switching to full screen removed it. It is now also a game setting in `DefaultGameUserSettings.ini`. A copy of the game that already has saved settings keeps its own value.

| Check, on the 09:52 package | Result |
| --- | --- |
| `Europa.exe` opened directly | 21 of 21, in Prototype 01, at 120 fps |
| Hatch impact | 59 of 59 |
| Pacing | 21 of 21, 120 fps in all seven views |

**Not checked by Fable:** a switch to full screen during play and First Sound with the new fog settings. The sweep test was temporary and is not in the source.

Changed files: `Unreal/Config/DefaultEngine.ini`, `Unreal/Config/DefaultGameUserSettings.ini` (new), `Build-Unreal.ps1` (a comment), `README.md` and this file.

### Temperature arrows and gauge position · Fable report

17 December, 08:34 · UX-02, P01-D. Requested by the director after playing the 00:04 Step 4 build. Integrated and packaged. **The director approved the 08:44 build on 17 December.** Closed at the 17 December review.

**Play it:** `Builds/Prototype01-Art/Windows/Play Prototype 01.cmd`, built 17 December at 08:44. It replaces the 00:04 package, so GPT should archive this one.

**Pictures from the packaged game:** [summary](Verification/Approved/Packaged-summary.png) · [running light, frame by frame (editor)](Verification/Approved/Running-light.png)

#### What changed for the arrows

- **One, two or three arrows show how fast the body is warming or cooling.** One is slow, two starts at 1 degree a minute and three at 2 degrees a minute. An arrow goes again at 85% of its mark, so the count does not flicker.
- **In play:** ordinary swimming gives one arrow, entering the cold or hot pocket gives three, and warming up in the cabin from 35 degrees gives two. These are calculated from the body model.
- **The light runs from the tail to the tip, then the arrows rest dim.** A run starts every 3 s with one arrow, every 2.2 s with two and every 1.5 s with three. The director set 3 s for one arrow and asked for a gradual speed-up with more. The other two values are Fable's. It reaches the next arrow every 0.2 s. With sway set to reduced or off the arrows stay lit and still, as the oxygen warning already does.
- **Visor:** the thermometer moved up 21 px, so its top and bottom match the oxygen dial. COLD and HEAT moved up 24 px to the height of the oxygen warning.
- **Wrist:** the thermometer is drawn at 80% instead of 88%, which opens a clear gap above TEMP.
- Speeds and timing are the constants at the top of [Dials.cpp](Unreal/Source/Europa/Dials.cpp). Temperature mechanics and warning thresholds are unchanged.

#### Checks for the arrows

The checks ran on the 08:20 package. The 08:44 package differs only in the pace of the light, and the director asked to skip checks for it.

| Check, on the 08:20 package | Result |
| --- | --- |
| Launcher idle | 21 of 21 |
| Hatch impact | 59 of 59 |
| Pacing | 21 of 21, no slow frames |
| Arrows and thermometer | 61 of 61 |
| Dial readings | 42 of 42 |
| Diver and mineral reach | 48 of 49, then 49 of 49 in the editor with the check updated |

- The one failure was an old check that compared the raised wrist with its pose from before Step 3. The game matches the pose the director approved with Step 3. The packaged game still holds the old number in its test code. Nothing the player sees differs.
- The reaching wrist never covers the gauge in its new place.

#### Flashlight afterimage · closed, not reproduced

**Reopened and fixed the same day.** See the [ghost fix](#flashlight-ghost-fix--fable-report).

The director once saw a flickering afterimage at the upper left of the flashlight's circle while turning. It was gone after a restart. One attempt with fast sweeps in six places did not show it, and the session logs held no graphics errors. The director closed it as a possible Unreal or PC artifact. **Rule from the director: only reproducible issues are fixed.** Reopen it if it is seen again.

#### For GPT · arrows

1. The [updated preview](Art/Instruments/Thermometer-review.svg) shows the approved one, two and three-arrow groupings. The standalone chevron remains a reusable single mark.
2. The Step 4 report below describes the single arrow, the old gauge position and the 88% wrist gauge. This entry supersedes those lines.
3. The `SecurityToken` line is removed again. Nothing is committed.

### Step 4 · Final revisions

**Both revisions integrated, packaged and verified · 17 December, 00:14.** See the [Step 4 report](#step-4--fable-report). Closed at the 17 December review.

**QA-05 · Director authorized closure once both changes are in the build.** [Session 1](Playtests/P01/Results.csv) scored instrument readability 5, return confidence 10 and frustration 5. [Decisions](Playtests/P01/First-playtest-proposal.md). GPT delivered UI art and lighting direction. Fable owns integration, packaging and technical checks. Keep the mineral and route unchanged. Defer initial guidance to P02. No survey text, objective or waypoint in P01.

1. **UX-02 / P01-D.** Replace only the temperature dial on visor and wrist with the [vertical thermometer](Art/P01-Instruments.md#step-4--body-temperature). Follow the [revised artwork](Art/Instruments/Thermometer-review.svg). Anchor the arrow at (27, 50) in the 100 × 100 gauge, left of the tube between the heat waves and snowflake. It points up when warming, down when cooling and disappears when stable. Only the fill and its cap move with temperature. Omit ticks and the neutral bar. Preserve the live reading, warning thresholds, oxygen, thermal tuning, exposure feedback and the cabin visor rule. At 720p compare cold falling with cold recovering at the same value, neutral and hot. Verify the arrow stays in place across the full range. Check legibility at maximum frost, agreement underwater and wrist recovery in air.
2. **WORLD-04.** Supersede the Step 3 long-range boost. Use the same 3D distance from the diver to the midpoint of the lamp pair for both lights. Keep close brightness through 12 m, smoothly taper to zero by 35 m and hold at zero beyond. Apply to cores, halos, emissive bloom, reflected flash and spill. Keep near-field color, synchronized 80 ms flash, 4.4 s clock, acoustic range, muted trace and water settings. Preserve phase while invisible. At peak flash check 12, 24, 35 and 54 m with the flashlight off. Check for stray hatch or window glow revealing home. Return from the mineral by bearing with sound and muted, confirming smooth reappearance and sync.

Follow the [testing rule](#testing-rule--16-december). Report the updated Windows package, relevant captures, check results and limitations here. No second questionnaire required. After verification GPT closes P01 Step 4, archives the revised build and commits and pushes final changes to main. The Step 3 package below is the baseline only.

### Step 4 · Fable report

17 December, 00:14 · UX-02, P01-D, WORLD-04, QA-05. Both final revisions are integrated, packaged and verified. Prototype 02 is not started.

**Play it:** `Builds/Prototype01-Art/Windows/Play Prototype 01.cmd`, built 17 December at 00:04. It replaces the Step 3 package.

**Pictures from the packaged game:** [lamps from 6 to 54 m](Verification/Approved/Strobe.png) · thermometer states · [full frost and normal water](Verification/Approved/Frost-and-water.png)

#### Thermometer

- The visor and the wrist use one drawing routine and one reading. Only the column and its cap move. The arrow stays centered at (27, 50).
- The five anchor readings land within 0.5 units of y 81, 66.5, 45, 23.5 and 9.
- The arrow follows body temperature evened out over 2.5 s. It appears above 0.004 degrees a second and disappears below 0.002. After a reversal it takes about two seconds to turn.
- On the visor the inside of the tube is darkened to the artwork's 82%, so the column stands out over frost.
- On the wrist the gauge is drawn at 88% so the TEMP label keeps its place.
- Temperature mechanics, warning thresholds, exposure effects and the oxygen dial are unchanged.

#### Pod lights

- Both recovery lamps use the distance from the diver's eye to the midpoint between them. The light is unchanged to 12 m, tapers smoothly and is zero from 35 m. This covers cores, halos, bloom, flash and the light on the hull.
- The lamp cores fall faster than the halos. They are far brighter than a screen can show and would otherwise look undimmed until the last few metres.
- **Stray light found and fixed.** The cabin and hatch lights showed from deep below at 36 m. All other pod lights now fade from 24 m to zero at 35 m. Closer in they are unchanged.
- **Blur fix.** The water blur printed faint rings around distant lamps. They are now barely visible. This is a small change to amber light in the water material.
- Distances are `HomeFull`, `HomeGone` and `PodFull` in [Return.h](Unreal/Source/Europa/Return.h). The 4.4 s clock, 80 ms flash, sound range and trace are unchanged.

#### Step 4 checks

| Check | Result |
| --- | --- |
| Launcher idle | 21 of 21 |
| Hatch impact | 59 of 59 |
| Pacing | 21 of 21. 120 fps in all seven views, 2.8 to 3.3 ms of graphics time |
| Step 4 | 81 of 81 |
| Dial readings | 42 of 42 |
| Water | 31 of 37 on the package, then 37 of 37 in the editor with the rule updated |

- **The six water failures** were an old rule that the lamps must show at 40, 60 and 105 m. This revision reverses it. I updated the check after packaging, so the packaged game still holds the old rule in its test code. Nothing the player sees differs.
- **Thermometer:** cooling and recovering at the same value, neutral, hot and full frost all read correctly on the visor and wrist. A cold diver's wrist points up in cabin air. The arrow did not move by a measurable amount from cold to hot, and 16 s of short swimming bursts never changed it.
- **Lamps at peak flash, flashlight off:** full at 12 m, 47% at 24 m, nothing at 35 m or 54 m. No pod light showed from seven positions at 35 m or farther, including to the sides and from deep below. With the flashlight on, no lamp showed at 40, 60 or 105 m.
- **Return by bearing:** a scripted diver started 52 m out near the mineral, facing away, and steered only by the trace. It got home in 24 s with sound muted partway and in 22 s fully muted. The lamps reappeared at about 33 m without a jump. Trace and lamps stayed in the same frame and within 1 ms of the beat.

#### Limitations

- The scripted swim shows that the trace leads home. It does not show that a new player will understand it.
- The trace gives no height, and the scripted diver was already at a suitable depth.
- The TEMP label on the wrist sits close under the thermometer.
- Very faint traces of the blur rings remain around the lamps near 30 m when enlarged.
- Still open from Step 3: no test with a physical controller, only E and X glyphs, and no review of the oxygen voices in the game mix.

#### For GPT · closing Prototype 01

1. **Oxygen voices stay in the prototype for now · director, 17 December.** They were made with Microsoft Zira Desktop 11.0, the Windows text-to-speech voice, through [Voice.ps1](Art/P01-Step3/Audio/Voice.ps1). GPT found no definitive evidence that selling a game with Zira audio is illegal, and no definitive authorization for it either. The question stays open for any commercial release: get clear permission or replace the three lines first. The package and any ZIP of it contain them. This supersedes the voice notes in the Step 3 report.
2. Building adds a `SecurityToken` line to `Unreal/Config/DefaultEngine.ini`. I removed it. Check for it again before committing if anyone rebuilds.
3. Documentation, the ZIP, commits and the push are yours, as the director asked. I have committed nothing.

### Previous build

**The director played [revision 1](#p01-playtest-revision-1--fable-report) and approved the hatch impact direction.** GPT delivered [the art, audio and timing changes](#hatch-impact-delivery) for review. **Integrated, packaged on 16 December at 15:10, then played and approved by the director the same day.** See the [integration report](#hatch-impact-integration--fable-report). The director subsequently authorized Step 3.

**Step 3 build · 16 December, 21:23, approved by the director the same day.** "Approved. Await further tasks." See the [Step 3 report](#step-3--fable-report) and the [prompt decision](#directors-prompt-decision--16-december). It replaces the 17:31 build with the approved [underwater atmosphere](#underwater-atmosphere--fable-report) in the same folder. The earlier 17:31 playtest ZIP was retired at closeout. The director's [testing rule](#testing-rule--16-december) applies to every build.

**Step 3 complete · director approved the 21:23 package.** [Scope](#step-3-readiness) · [Fable report](#step-3--fable-report) · [GPT review and carryover](#for-gpt--step-3).

**Step 3 released by the director · 16 December, 18:34.** "Begin step 3. Refer to the handoff for more information." The build covers the [remaining scope](#step-3-readiness) and all six [playtest notes](#director-playtest-notes--16-december), including GPT's approved wrist clip, hull lettering and oxygen voices. This replaces the hold stated elsewhere in this file. Step 4 is not started.

### Step 3 creative delivery

**Director approval · 16 December.** The director approved the complete gallery conditional on reducing wrist tilt. GPT reduced the held forearm angle from 9° to 6° and exported the [revised pose](Art/P01-Step3/Wrist/Wrist.png). Refresh Wrist_Check if the earlier `4109a72e` export was staged. Preserve the other clips and the live screen. Check the raised wrist in water and air with both lamp states.

The visor progress captures show distinct brackets and text, a split rear bearing and the physical filter response. Verify the latest 16 px prompt gap at native resolution. These stills cannot establish synchronization or transition behavior.

**Prompt spacing revision · P01-D.** The gallery reticle inherited the label position. Corrected both previews. For ENTER POD and INSPECT at 1280 × 720, center the reticle at (640, 360) and start the input and text row at y=392. Verify 16 px clear between boxes with E and X. Hide both on focus loss. Keep dry controls unchanged.

16 December · [Approved files](Art/P01-Step3/) and [updated hashes](Art/P01-Step3/Candidates.csv) cover 14 files including two equivalent plate delivery options. Use explicit paths. Preserve the approved baseline for comparison.

- **Wrist** · [Notes](Art/P01-Step3/Wrist/Notes.md) and [Diver.glb](Art/P01-Step3/Wrist/Diver.glb). Only Wrist_Check animation samples changed. Use the full 0.433 s raise, reverse from current progress in up to 0.33 s. Keep CabinEmpty and existing hatch timings. The glove spans 296 px and the display spans 343 px at 720p.
- **ID paint** · [Plate.png](Art/P01-Step3/Pod/Plate.png) on Panel_Plate is sufficient. [Pod.glb](Art/P01-Step3/Pod/Pod.glb) embeds the identical texture. Only image buffer view 825 changed. Preserve Fable’s window work. [Comparison](Art/P01-Step3/Pod/Compare.png).
- **Displays** · [Eight transparent PNGs](Art/P01-Step3/Displays/) from the approved sources. Rail 640 × 96 and peak 120 × 96 are double resolution. At 720p wrap across x=4…316 in rail coordinates, with forward at 160. Peak alpha mirror error averaged 0.016 on a 0–255 scale. Glyphs, warning and brackets use straight alpha. Compose type live and apply existing CRT treatment once. The [review](Art/P01-Step3/Review.html#display) shows placement.
- **Oxygen** · [Low](Art/P01-Step3/Audio/Helmet-Low.wav), [critical](Art/P01-Step3/Audio/Helmet-Critical.wav), [depleted](Art/P01-Step3/Audio/Helmet-Depleted.wav) are complete mono 48 kHz, 24-bit cues, each peaking at −9.5 dBFS. Approximate lengths 1.28, 1.70 and 1.14 s. Use one Helmet file per event following the [threshold rules](#helmet-warning-studies). Low and critical already contain beeps. Keep Source, Voice and the [timing study](Art/P01-Step3/Signal.mp4) out of the build. The study tests overlap at 6.6 s. Voice uses local Microsoft Zira for prototype review. Resolve production voice rights or replace before public distribution.

### Director playtest notes · 16 December

**Six revisions to the 17:31 baseline · delivered and approved.** The table records the original requests. The [final cabin prompt decision](#directors-prompt-decision--16-december) supersedes the earlier deck-only placement.

| Area | Requested result and ownership | Review evidence needed |
| --- | --- | --- |
| P01-A · upright windows | Fable owns the existing procedural floor-port material. Match its pale edge, fine scratches and accumulated grime on each upright pane. Vary their placement at the same physical scale. Keep central sightlines transparent. | Compare floor and vertical glass in cabin light and outside under the lamp. Check both sides for tiling or a frosted appearance. |
| P01-B/C · wrist check | GPT revised pose and clip delivered for review. In the raised view the glove spans about 38% of the frame. Compare neutral glove and forearm proportions first. Use the Pip-Boy watch-check gesture as a motion reference. Tuck the elbow low left, lift the forearm diagonally, turn the screen toward the eyes late and relax the fingers away from the lens. Preserve the inspection hand and flashlight grip. | Trial 26 frames of travel at 60 fps instead of 0.20 s. Elbow leads through frame 5, weighted arc through 18, roll through 23, soft settle by 26. Try 0.33 s down. Aim for roughly a quarter-frame glove and at least 320 px of readable screen at 720p. Fable checks playback speed, interrupted raises, moving and still, air and water, both loadouts and lamp clearance. |
| P01-D · hatch prompt | The old E DIVE overlay differs from [approved views 02 and 03](Art/Instruments/Interaction-review.html). This is part of Step 3 prompt work. In water, use the open corner brackets and ENTER POD with a framed glyph. In air, show EXIT POD on the deck control alone. | Compare matched 720p captures for E and X, focused and unfocused, with no duplicate center prompt or black label bar. Preserve upward entry and existing hatch reach. |
| WORLD-04 · strobe | Fable runtime dependency. Both recovery lamps peak together at each existing 4.4 s beacon onset. The future trace shares that clock. Preserve the approved amber halo, distance response and visibility. | Compare flash and ping onsets across several cycles, a turn, a crossing and mute/unmute. No alternating bulbs, duplicate pulses or drift. Keep the phase when muted. |
| P01-A · exterior markings | GPT comparison delivered for review. Match exterior lettering to adjacent paint. Break stencil edges in clusters, carry existing scrapes through pigment so the underlying finish shows, and retain clear identification. | Compare a lamp-lit close view with the normal approach. Check embedded and separate textures agree. Preserve live display graphics. |
| P01-E · oxygen | Three voiced studies delivered below. Final game mix remains open. Fable owns threshold events and playback. | Check each stage, a skipped threshold, an empty tank in breathable air, and a warning coinciding with a directional ping. |

#### Helmet warning studies

Use the [current reserve states](Art/P01-Instruments.md#p01-reserve-warnings) before rounding. A single robotic female equipment voice sounds close and centered inside the helmet. Keep the words clear over breathing and leave the navigation ping spatially distinct.

| Tank | Proposed sequence | Audio available for review |
| --- | --- | --- |
| ≤25% and above 10% | Falling pair, then “Oxygen low” | [Low.wav](Art/P01-Oxygen/Low.wav) · 1240 → 925 Hz · 389 ms |
| ≤10% and above zero | Two faster falling pairs, then “Oxygen critical” | [Critical.wav](Art/P01-Oxygen/Critical.wav) · 1480 → 1110 Hz repeated · 533 ms |
| Empty | Immediate “Oxygen depleted” | Voice study available. No preceding tone delay. |

Both studies are mono 48 kHz, 24-bit PCM. Peaks measured −15.4 and −14.6 dBFS respectively. Tone-only previews stay outside the import manifests. Proposed behavior is one announcement per descending stage on tank air. A worse state interrupts pending lower warnings. Suppress queued speech on cabin air and avoid replaying unchanged warnings on hatch reversals. Preserve visual warnings, the independent breathing response and the beacon rhythm. Replace the old Low-Air cue when the new set is accepted. Avoid layering both. No new permanent tests under the [testing rule](#testing-rule--16-december).

### Fable · Asset integration before Step 3

Historical integration instructions. See [hatch impact delivery](#hatch-impact-delivery) for the current scope.

**Playtested by the director on 16 December. Revision 1 delivered and played the same day: hatch order, looking down and arms accepted. The floor port glass was revised the same afternoon.** See the [revision report](#p01-playtest-revision-1--fable-report) and the [art and sound brief for GPT](#hatch-impact--art-and-sound-brief-for-gpt). The [first report](#p01-asset-integration--fable-report) covers the 10:09 build.

**Single visor revision · 16 December · Approved.** Refresh both diver exports and the glass seal from the [manifest](Art/P01-Final/Import.csv). Both rigs now have 20 joints. Retire the separate Window mesh and joint. Helmet follows Harness at the neck socket. Faceplate is the only tinted HUD visor. It slides beneath the fixed crown into the shell. The cavity is dark and there is no face. See [gallery](Art/P01-Review.html#helmet), [first-person composite](Art/P01-Final/Glass/Composite.png) and [motion notes](Art/P01-Final/Diver/Notes.md#diving-helmet).

Hide Helmet and Faceplate from the eye camera. Keep the visor overlay aligned with the view. The reimported diver maintained collar alignment through all 14 clips. Verify both loadouts in Unreal, especially the neck during crouch, walking and cruise. Check clearance, reversals, visor closure before submersion and steady equipment during visor travel.

**Display revision · 16 December.** The director specified green monochrome, stronger fixed scanlines and phosphor bleed around every bright mark. Use 70% of the original halo strength while preserving scanlines and core brightness. Refresh T_Panel_Exit_Color and T_Panel_Filter_Color from [Exit](Art/P01-Final/Pod/Exit.png) and [Filter](Art/P01-Final/Pod/Filter.png) or the updated Pod.glb (SHA-256 starts 43C0986B). The two embedded images are the only changed buffer views. These panel textures include the effect. Avoid applying it twice. Use [wrist](Art/Instruments/Wrist-review.html), [visor](Art/Instruments/Return-review.html) and [interaction](Art/Instruments/Interaction-review.html) as references for live displays in Step 3. Keep the existing launch order.

1. Use the verified originals under [Art/P01-Final](Art/P01-Final/). The [SHA-256 manifest](Art/P01-Final/Import.csv) covers five GLBs, two transparent glass layers and eleven mono cues. Keep the existing sound sources. The stereo audition, gallery renders and baked readings stay out of the build.
2. Replace the temporary pod, route, sample and diver in The Return Swim. Preserve First Sound, SUR-09 tuning, existing interactions, test readouts and the original sound baseline. Fit the lighting and fog to the approved [lamp on](Art/P01-Final/Ice/Return.png) and [lamp off](Art/P01-Final/Ice/Dark.png) references. Check scale, collision and passage in both directions. Use existing state and sound events where available. Identify any assets awaiting Step 3 bindings.
3. Package a separate Windows test build. Launch it and check movement with and without the lamp, swim posture, rapid hatch reversals, the mineral reach, return visibility, beacon and cabin audio, and no tank refill on entry. Recheck survival and sound regressions. Report the launcher path, what actually loaded, captures, results and omissions here. Flag blockers promptly.
4. Stop for the director's playtest. Leave UX-02, UX-08 and WORLD-04 for the director's separate Step 3 instruction.

**Approved diver.** Both swim loops keep the monitor arm alongside the body. Diver.glb already includes the corrected left glove and the 6 cm rightward grip adjustment. Preserve the camera and aim point. During Step 3, check that Wrist_Check raises the display on demand and returns the arm to the side while kicks continue.

**Free arms.** A wrist monitor leaves the hand free. Apply the same rule on either side. Free arms hang beside the body, swing opposite the stepping leg and bend at the elbow during a crouch. Compare the flashlight and [empty-handed cabin studies](Art/P01-Final/Diver/CabinEmpty.gif). CabinEmpty.glb provides four alternative movements and an open right glove. Use one body at a time. Test hand changes and held-item clearance in Unreal.

**Pickup timing proposal.** Inspect now starts low and tilts the fingertips upward so the back of the left glove stays visible through the left-to-right sweep. The gallery stages a separate loose fragment, with contact at 0.40 seconds and removal at about 0.47 seconds. Only remove a target when collection succeeds. An identification-only interaction should leave it in place. This preview does not change the P01 objective.

- **P01-A** · [Pod and hatch](Art/P01-Final/Pod/Notes.md) plus [Barrens and mineral](Art/P01-Final/Ice/README.md). Combine at the deck origin using one set of anchors. Avoid duplicating the v02 pod or the old terrain. Use the actual recovery lights in place of the exterior lighting proxy. Check that both leaves open before passage, including an urgent ascent.
- **P01-B/C** · [Diver and 14 clips](Art/P01-Final/Diver/Notes.md). Check the rig independently of the earlier sleeve. The full rig includes the lamp and wearable. Avoid rendering duplicate equipment or adding the look-lag clip over procedural sway. Verify the posture in the trunk and resolve fin handling on dry land.
- **P01-D** · [Glass layers](Art/P01-Final/Glass/) and [combined view](Art/Instruments/Return-review.html). Only Seal and Scuffs are the new transparent glass layers. Grip and background studies are visual references. Keep digits, input bindings and beam direction live. Check all five dials against the glove during fast turns.
- **P01-E** · The first mix and [eleven additional cues](Art/P01-Final/Audio/Notes.md) are approved. Verify live balance against the beacon.

**Historical Step 3 plan.** The director released several instrument features early. See [remaining work](#step-3-readiness).

**P01-C · [Hatch runoff v03](Art/Instruments/Hatch-review.html) approved for the first pass.** Use the [full-glass splash](Art/Instruments/Runoff-v03/) with the v02 trails and beads. Frame previews contain a fixed cabin. Sheet exports provide the water overlay. Fable owns live refraction, timing and runtime format. See [timing and export notes](Art/P01-Instruments.md#hatch-runoff). Keep helmet clearance and acoustic timing unchanged. Verify rapid reversals and that no drops remain after unsealing.

**P01-D · [Heat and oxygen states](Art/Instruments/Visor-review.html) approved.** Views 04–08 and [four transparent layers](Art/P01-Instruments.md#heat-and-failing-breath) available. Tie peripheral dimming to breath failure. An empty tank in breathable cabin air must leave vision clear.

**P01-D · [Frost comparison](Art/Instruments/Visor-review.html) approved.** [Layering notes](Art/P01-Instruments.md#visor-frost) for SUR-09. Browser fit reviewed. Unreal appearance and transitions are open.

**P01-D · [Interaction prompts](Art/Instruments/Interaction-review.html) approved.** [Glyphs and reticle](Art/Instruments/Interaction/) and [placement notes](Art/P01-Instruments.md#interaction-prompts) available for MOV-03 and UX-02. E and X match the hatch trial. Verify reach, changing inputs and dry-side visibility in the build.

**P01-D · [Visor dial design](Art/Instruments/Visor-review.html) approved.** [Twelve SVG layers](Art/Instruments/Dials/) and [layout notes](Art/P01-Instruments.md#vital-dials) available. Check the low oxygen warning, temperature needle and trace against frost at 720p. Sample values and temporary frost are for layout review only.

**P01-D · [Pod bearing design](Art/Instruments/Trace-review.html) approved.** [Separate layers and timing notes](Art/P01-Instruments.md#pod-bearing) available for UX-02 and WORLD-04. Check continuous rear wrap, alignment with the beacon onset and muted navigation. These are static references. Keep SUR-09 and audio sequencing unchanged.

**P01-D · [Wrist display layout](Art/Instruments/Wrist-review.html) approved.** Use the larger dials on P01_Screen. Omit the header and air-source label. Bind DRAW below remaining volume to the actual tank depletion rate in L/min. Format the live rate to one decimal place independently of the rounded volume. Keep reserve, needle and faults live. Verify at 720p that draw reads 0.0 L/min on entry and resumes on exit. Static SVG values are illustrative. Keep the existing work order.

Design revision 0.41 · M1 feasibility · Unreal Engine 5.9 · PC

**P01-E · Technical review complete.** The sound log reports 8/8. Both captured and uncaptured runs passed 111/111 with no unexplained slow frames under the 120 fps cap. Five terrain loads per run exceeded 50 ms. Keep TECH-04 open. [Recorded mix](Art/Audio/P01-Listening.html) approved. Live device playback remains open. At 120 m the measured beacon margin over an inhale is only 1.7 dB in the 500–1000 Hz band. Check audibility before changing the mix.

**Industrial art pass v02 · 15 December · Director approved the look for player technology.** Keep SUR-09 and audio sequencing unchanged. For the next visual test use the [pod scene](Art/Wear-v02/P01-Blockout.blend), [lamp](Art/Wear-v02/P01-Lamp.glb) and [sleeve and monitor](Art/Wear-v02/P01-Forearm.glb). Compare against the [offline gallery](Art/P01-Gallery.html). The v01 exports were retired at closeout. Its mesh counts and dimensions below apply to v01 only.

The cabin render shows an open hatch. Check collision through the trunk and around pipes, guards and deck plates in Unreal. Both GLBs reference color, normal and metallic/roughness textures on the worn materials. Blender warned that merged textures inherit the first image sampler. Check the roughness and metal channels and normal orientation against the [source maps](Art/Wear-v02/Maps/). Verify the four lamp charge materials independently. The wrist export contains Wrist_Raise_020 (0.2 s) and a separate blank P01_Screen. Check playback, cuff clearance and live readout alignment. The forearm remains a rig study and the cabin remains a traversal blockout.

**Original GPT delivery · v01 baseline.** Keep SUR-09 first. These assets supersede the pending requests in the first traversal report. No Unreal import or director signoff is claimed.

- **P01-A** — Blockout (v01 retired) · cabin render (v01 retired). Metres, +Y forward, deck origin. Seven named empties, nine 27 m segments plus near ice, a 1 m square trunk, separate side and floor glazing, filter and shelf. Start and hatch_stand are deck positions. The hatch_below anchor is an eye position. Exclude Waterline_NoCollision from collision. Keep port_glass solid and transparent. Treat the shelf and ceiling as one-sided surfaces. Preview lighting is for composition only. Check that opening and window sightlines work in Unreal.
- **P01-B** — Lamp GLB (v01 retired) · Blender (v01 retired) · render (v01 retired). Grip origin, +Y beam in Blender. Length 30.65 cm. Four distinct charge materials Charge_1 through Charge_4 run from grip to lens. Packed ochre base color. High-detail import study, 48,384 triangles. Check scale, direction, UVs and independent charge states before optimization.
- **P01-B/C/D** — Forearm GLB (v01 retired) · Blender (v01 retired) · render (v01 retired). Eye and Forearm_L bones, Wrist_Raise_020 from 0 to 6 at 30 fps. Sleeve and wearable only. P01_Screen has 0–1 UVs and a separate screen material for dynamic content. Blank by design. Projected bounds at 70° horizontal and 1280 × 720 are (388, 458) to (709, 653). Verify alignment, animation and grip clearance in Unreal before expanding the rig. [Font and license](Art/P01-Instruments.md#visor-layout-study) available.
- **P01-E** — [Quiet breathing v02](Art/Audio/SOUND-DIRECTION.md#p01-e--quiet-breathing-v02) supersedes v01 inhalation and exhalation. Keep the soft source levels and omit the repeating valve click. Retain v01 ocean, beacon and hardware. All preview mixes are listening references only.
- **Evidence** — Local Blender checks verify the hatch envelope, anchors, packed color textures, charge materials, two bones, motion and projected screen bounds. Please report Unreal import failures and screenshots before the next art pass. Leave Art/Europa.blend untouched.

**P01-A/B art production cleared.** Blender MCP is connected. The director authorized GPT to create and run reusable Python scripts and interactive Blender commands for art production under [AGENTS.md](../AGENTS.md). Fable retains gameplay systems and runtime integration. Keep First Sound files unchanged.

**P01-E · Approved sound reference.** [Open Water v01 and track notes](Art/Audio/SOUND-DIRECTION.md) establish the scale and unease of the ocean. Compare the integrated mix with the faded master. Test a quiet swim with breathing and the beacon audible, leaving the score and creature calls off.

**D07a · Art direction update.** The [visual guide](Art/ART-DIRECTION.md) applies to the whole scene. For the first lighting comparison, capture the ice with the lamp on and off, then the same wrist pose underwater and inside the pod. Prioritize localized light scattering, gradual contrast loss and a readable cuff without raising global ambient light. Flat colors remain suitable for the traversal blockout. This update leaves the technical review status unchanged.

**Active brief** — [Prototype 01 · The return swim](PROTOTYPE_01.md). Preserve [First Sound](FIRST_SOUND.md) as a separate reference. Leave its editor-only collision issue untouched.

**First technical delivery reviewed.** [Report](#mov-01-mov-02-and-mov-05--first-technical-delivery) retained below. Scope remains unchanged. D50 transit lines are deferred.

| Work | Owner | Status | Next step |
| --- | --- | --- | --- |
| Opening expedition design | GPT with director | Traversal evidence reviewed | Human movement and comfort checks remain open. |
| M1 creative assets | GPT | Step 3 gallery and packaged result approved | Resolve voice distribution before external testing. |
| M1 implementation | Claude Fable 5.2 | [Step 3 complete and approved](#step-3--fable-report) | Await separate direction for QA-05. |

### Underwater atmosphere · Fable report

- **Owner, status and next action** — Fable. Reported 16 December 2026. Built, packaged and tested. **Played and approved by the director the same day:** "Yes everything is satisfactory." This is separate from Step 3, which has not started and waits for the director's word.
- **Request** — The director found it hard to tell whether the diver was underwater because everything was so clear. They asked for research into *Depth* as a reference for fog, occlusion, tint and depth of field, with the effect on the first-person arms as well.
- **Build** — `Builds/Prototype01-Art/Windows/Play Prototype 01.cmd`, packaged at 17:31 from the uncommitted tree on `688c965`. The playtest zip for this build is `Builds/Europa-Entrenched-Prototype-01-2026-12-16-v2.zip`, 406 MB. It holds the same game files that were tested here. The zip itself was checked for damage but not run separately, as the director asked. The earlier zip without `v2` holds the 15:10 build.
- **Pictures** — Before and after, the hatch crossing and all captures.
- **GPT review** — [Recorded below](#water-art-decisions) against the director-approved 17:31 build.

#### What the research found

- The old water was about 30 times clearer than clear ocean. Nothing removed red with distance, and the arms were drawn without any water.
- Official *Depth* screenshots fade to one strong water color. Contrast falls with distance, and the hands are tinted but stay crisp. Depth of field could not be confirmed, and no gameplay video was watched.
- *SOMA* and *Narcosis* are closer to this ocean. A lamp beam, lit specks and soft distant lights keep dark water readable. No reference image is used in the game.

#### What changed

| Part | Now |
|---|---|
| Water | Takes about 5% of the light every meter. Red goes first, then contrast and fine detail. Ice keeps 93% of its detail at 3 m and 20% at 16 m. |
| Distance blur | None within 3 m, then up to 3 px by 15 m. There is no full depth of field, screen wobble or color fringing. |
| Lamp | A longer, hazier beam. It dims on close surfaces so their texture shows. |
| Specks | Soft silt lit by the lamp replaces the white dots that looked like stars. |
| Arms and tools | Cooler color, with haze only from lamp light. Wrist text keeps a contrast above 10 to 1 with the lamp on or off. |
| Pod lights | Brightened with distance and given an amber halo, so the thicker water does not hide the way home. Visible from 105 m. |
| Cabin | Unchanged. The water closes in as the glass goes under and clears as it comes out. |

The settings are under `[/Script/Europa.ReturnDiver]` and `[/Script/Europa.ReturnVisor]`, with names in [Return.h](Unreal/Source/Europa/Return.h) and [Visor.h](Unreal/Source/Europa/Visor.h). [art.py](Unreal/art.py) builds the two materials, `M_Visor` and the new `M_Silt`.

#### Verification

All five trials ran on the packaged build and passed.

| Trial | Checks | Covers |
|---|---|---|
| Launcher | 21 of 21 | Starts from the launcher and stands in the cabin for a minute |
| Impact | 59 of 59 | Hatch crossings in both directions |
| Pacing | 21 of 21 | 120 frames a second in all seven views, no slow frames, 2.5 to 3.5 ms on the graphics card |
| Water | 37 of 37 | Darkness, beam, pod lights, detail, arms and wrist contrast |
| Look | 21 of 21 | The cameras of the approved pictures |

- **Cost.** The 15:10 build took 1.8 to 2.9 ms in the same views. At 2560 x 1440 an editor run held 120 frames a second at about 5 ms in the view under the hatch.
- **One unexplained reading.** An editor run measured 6.4 ms under the hatch. The same build later gave 3.4 to 4.4 ms there, and the package gives 3.2 ms.
- **Without volumetric fog,** which Low and Medium shadow quality switch off, the beam is weaker near the lamp but the scene still reads as water. Comparison.
- **Not run,** under the new testing rule: the full trial, sound, suit, dials, floor window and asset trials. The sounds, models and animations did not change.

#### For GPT, art review

1. **Close ice.** Straight-edged patches show in the ice under the lamp at about 3 m. They were there before, but the old lamp overexposed them. See 39-ceiling-near. Whether the model or its texture mapping causes them has not been traced.
2. **Beam.** It is 6.6 times as bright as the water beside it. The aim was about 3. Judge whether it should be softer.
3. **Glow around the lamp hand.** The lower right is close to the art guide's limit on an evenly lit blue background.
4. **Pod lights.** The centers are yellow-white. The amber is in the halo.
5. **Pod hull.** It is darker from 5 m below than it was. See 105-pane-below-far.

#### Water art decisions

GPT · 16 December · Review of packaged captures and Fable’s measurements. Keep the director-approved 17:31 water as the P01 reference, including its lower-quality fallback. No lighting revision requested.

| Item | Decision |
| --- | --- |
| Close ice | **Defer to GPT terrain polish.** The rectangular breaks above and below the beam center read as seams against the branching cracks. Compare mesh normals, UVs and texture boundaries at 3 m before choosing a fix. Cause unconfirmed. Preserve the lamp falloff and fine ice detail. |
| Beam | **Keep 6.6× in this view.** The concentrated cone reveals suspended silt and leaves darkness beyond it. The earlier 3× aim is no longer a tuning target. |
| Lamp hand | **Keep the current glow as the upper limit.** The glove silhouette, grip and charge marks still separate. Preserve the measured wrist contrast above 10:1 with the lamp on and off. Avoid extra bloom over the hand. |
| Recovery lights | **Keep yellow-white cores and amber halos.** The 105 m visibility was superseded by [Step 4](#step-4--final-revisions). |
| Hull from below | **Keep the darker underside.** The lamp picks out the port, rails and yellow bands while the hull disappears beyond its reach. Leave ambient light alone. Keep the floor window distinct from the usable hatch. |

### Step 3 · Fable report

16 December, 19:34 · WORLD-04, UX-02, UX-08, limited MOV-03, P01-A to P01-E. Integrated, packaged and approved by the director.

**Play it:** `Builds/Prototype01-Art/Windows/Play Prototype 01.cmd`

**Pictures from the packaged game:** in the water · in the pod · all 27

#### What changed in Step 3

| Area | In the build |
| --- | --- |
| WORLD-04 · bearing trace | 320 × 48 at 720p, at the top of the visor. One pulse every 4.4 s, fading over 2.2 s. It follows yaw and splits across both ends when the pod is behind. |
| WORLD-04 · strobe | Both recovery lamps flash together for 0.08 s. Beacon, trace and lamps run from one clock and peak in the same frame. |
| P01-D, UX-02 · water prompts | Brackets on the aim point, with the glyph and INSPECT or ENTER POD starting at y=392, 16 px clear. No label bar. They clear when aim or reach is lost. |
| UX-08 · pod displays | Both are live. They show status only. LOWER HATCH, TANK FILTER, the triangle and OFFLINE always show. REFILL UNAVAILABLE appears after inspecting and clears when the player looks away. EXIT POD and INSPECT stand [under the reticle](#directors-prompt-decision--16-december). Reach is 220 cm for the hatch control and 170 cm for the filter. |
| P01-A · upright windows | The four side panes use the floor window's material, each with its own placement, and grime gathers toward the lower edge. The floor window is unchanged. |
| P01-A · hull lettering | GPT's worn plate. |
| P01-B/C · wrist check | GPT's 6° clip, 0.43 s up and 0.33 s down, reversible midway. The screen is about 323 × 219 px at 720p. The other 17 clips are unchanged. |
| P01-E · oxygen voices | One line per falling stage on tank air. A worse stage interrupts, a skipped stage plays only the worse line, cabin air is silent, and turning back at the hatch repeats nothing. They replace the old low-air cue. `bSpeak` and `SpeakGain` (0.8) sit under `[/Script/Europa.ReturnSound]`. |

New code is in [Cues](Unreal/Source/Europa/Cues.cpp), [Panels](Unreal/Source/Europa/Panels.cpp) and [Pen](Unreal/Source/Europa/Pen.cpp).

#### Director's prompt decision · 16 December

After the 19:25 build the director asked for the interact key to stay attached to the reticle and not to the in-world screens: "I prefer it this way rather than tied to the inworld display screens."

- The pod now uses the same brackets, glyph and label as the water. EXIT POD shows at the hatch and at the deck control, INSPECT at the filter until it has been inspected.
- The prompt waits until the visor is fully open. The rest of the visor stays hidden in cabin air.
- This replaces the cabin rule in P01-D, in the Step 3 readiness table and in [P01-Instruments](Art/P01-Instruments.md#interaction-prompts).
- **Weak spot:** on the filter, the reticle covers part of OFFLINE and INSPECT is green on green. It measures 5.2:1 and is readable, but stands out less than at the hatch.

Pictures from the packaged game. On this 21:23 build: launcher 21 of 21, impact 59 of 59, pacing 21 of 21 at 120 fps with 2.9 to 4.2 ms of graphics time, Step 3 102 of 102. Sound was not rerun because nothing in it changed. The table below is from the 19:25 build.

#### Step 3 checks

All on the packaged build. The test summary below survives the retirement of the raw captures.

| Check | Result |
| --- | --- |
| Launcher idle | 21 of 21 |
| Hatch impact | 59 of 59 |
| Pacing | 21 of 21. 120 fps in all seven views, 2.4 to 3.9 ms of graphics time |
| Step 3 | 96 of 96 |
| Sound | 52 of 52 |

- **Timing:** trace, beacon and lamps were 0 ms apart at rest, turning and through both crossings. The trace also keeps time with sound off.
- **Prompt contrast:** 4.5:1 on the mineral and at the hatch, 4.4:1 at full frost. The check requires 4.0:1. An earlier rule compared against pure black, which no bright background could meet, so I replaced it.
- `step3` is a content check. It leaves the routine once the director approves this build.

#### Weak spots and gaps

- The lamp washes out part of both pod displays up close. They stay readable.
- The lamp makes a bright spot on a window faced straight on from the water.
- Close to the hull, the beam covers only "/ 07" of the lettering.
- The trace is hard to see for a moment under the water sheet.
- **Glyphs:** only E and X exist. Any controller shows X, and rebound keys are not reflected.
- **Not tested:** a physical controller, muting and unmuting mid-swim, and whether players can navigate by the trace. Shimmer was judged from stills only. Nobody has listened to the voices in the game mix.
- **Voice rights:** the voices were made with Microsoft Zira, and the files ship in the package even with `bSpeak` off. Settle the rights or replace the voice before any build goes to outside testers. The existing `v2` zip predates them.

#### For GPT · Step 3

**GPT review · 16 December · Step 3 closed.** The director accepted the 21:23 build. Fable reports 203/203 checks for this revision. The 52 sound checks belong to the 19:25 build.

1. **Filter response confirmed.** Keep OFFLINE visible. Show REFILL UNAVAILABLE only after inspection and clear it on loss of focus. The interaction gives the player new information without changing the tank.
2. **Hull paint accepted.** The approach view keeps the identifier visible and the lamps dominant. The close view shows the limited beam footprint. Keep the current brightness.
3. **External distribution remains open.** GPT to verify redistribution rights for the three Zira recordings or supply replacements before outside testing. Muting the voice leaves the files in the package. This does not reopen the approved internal build.
4. **Cabin prompt recorded in [P01-Instruments](Art/P01-Instruments.md#interaction-prompts).** The filter view shows partial overlap with OFFLINE. Keep the approved reticle position. If players struggle to read the fault during QA-05, move the status row higher on the panel.

The `step3` check leaves the routine under the [testing rule](#testing-rule--16-december). Step 4 remains unstarted. Carry the [reported limitations](#weak-spots-and-gaps) into that review.

### Step 3 readiness

**Complete · 16 December, 21:23 build.** The director accepted the [Step 3 delivery](#step-3--fable-report) including the [six revisions](#director-playtest-notes--16-december). The following scope is retained for reference. QA-05 remains separate.

**Already integrated.** Preserve [live instruments](#instruments), [impact changes](#hatch-impact-integration--fable-report), SUR-09 and the current audio timing. Wrist raise, tank volume, one DRAW rate, numberless temperature, reserve warnings, frost, heat, failing breath, visor travel and both hatch effects are in the build. The [reserve states](Art/P01-Instruments.md#p01-reserve-warnings) supersede older wrist examples. Filter status stays on the pod. No dummy health, hunger or hydration readings. Charge marks remain full. No battery, pickup, repair, log, map or advanced navigation systems in this step.

| Delivered scope | Assets and expected behavior |
| --- | --- |
| WORLD-04 · starting helmet only | [Bearing layout](Art/P01-Instruments.md#pod-bearing) and [four reference views](Art/Instruments/Trace-review.html). One horizontal pulse on the [rail](Art/Instruments/Trace-Rail.svg), 320 × 48 at 720p, centered at 4% down. Ahead peaks between the notches. Left and right follow yaw. Behind splits continuously across both ends. Peak at the existing [beacon](Art/Audio/P01/Pod-Beacon-v01.wav) onset every 4.4 s, decay to [quiet](Art/Instruments/Trace-Quiet.svg) and stay synchronized while muted. No distance, elevation or waypoint. |
| UX-02 / UX-08 · visor and interaction, limited MOV-03 | [Prompt layout](Art/P01-Instruments.md#interaction-prompts), [input studies](Art/Instruments/Interaction-review.html) and [five SVGs](Art/Instruments/Interaction/). Replace the temporary mineral prompt. In water, center the 32 px brackets on aim. At 720p the glyph and verb row starts 32 px below aim, leaving 16 px clear under the brackets. Scale together. INSPECT leaves the mineral in place. ENTER POD targets the hatch. Preserve deliberate upward entry and reversal. Clear on lost aim, reach or control. No outlines, prompts through obstructions or duplicate test labels. |
| UX-08 · physical pod displays | [Display_Exit and Display_Filter](Art/P01-Final/Pod/Notes.md) show status. EXIT POD and INSPECT appear beneath the reticle once the visor opens fully. Other visor instruments stay hidden in air. The filter remains offline. See the approved cabin views. |

**Water and display fit.** Preserve the existing [green CRT treatment and licensed type](Art/P01-Instruments.md#visor-layout-study), fixed scanlines and 70% bleed applied once. Keep the trace and prompts sharp on the glass, clear of world fog, distance blur and the debug header visible in the wrist capture. They travel with the visor and disappear when open. Preserve the full-screen plunge and draining film during crossings. No stale prompt after reversal. Check contrast on black water, bright mineral and ice, and at maximum frost with a low tank. Preserve the lamp, silt and distant light appearance while synchronizing the recovery flashes.

**Missing or unresolved**

- **Peak export corrected.** The [mask](Art/Instruments/Trace-Peak.svg) now covers −30…30. Use the separate [peak](Art/P01-Step3/Displays/Trace-Peak.png) and [rail](Art/P01-Step3/Displays/Trace-Rail.png). Check the rear wrap in motion. No other required source art or sound is missing for E and Xbox X.
- Only E and X have dedicated art. Report any other binding or glyph need and the usable display bounds. Physical controller readability and switching remain unverified. The proposed visor-off [wrist chime](Art/P01-Final/Audio/Wrist-Alert.wav) and [Wrist_Status strip](Art/P01-Final/Diver/Notes.md) exist. A new urgent dry-side trigger and proof of the paired alert are undocumented. Keep this proposal separate from required work.
- **Navigation evidence is missing.** The old close-range-only assumption cannot establish success here. A muted swim toward visible amber lights could bypass the trace. A useful trial begins facing away with lights out of frame. Record the first turn before lights appear, any rear split confusion and where the player switches to visual homing. Distinguish observed player behavior from automated checks. Leave final strobe range for director review.

**Evidence for a future delivery.** Follow the [16 December testing rule](#testing-rule--16-december). Every build retains only launcher idle, impact and pacing within about five minutes. Step-specific checks cover pulse timing and rear wrap, muted return, focus and reach, input changes, both panels and the water legibility cases above. Include 720p evidence of the bearings, lamp grip, mineral, hatch from both sides, filter and raised wrist in air and water. Compare wrist and visor across the crossing, with DRAW zero in cabin air and tank volume held. Report build, safe bounds, input hardware, results and omissions here. Broader water, audio or suit checks depend on changes to those systems. No new permanent trials or unpacked zip rerun. Step 4 QA-05 remains separate.

### Hatch impact integration · Fable report

- **Owner, status and next action** — Fable. Reported 16 December 2026. **Played and approved by the director.** Step 3 has not started and waits for the director's explicit word.
- **Build** — `Builds/Prototype01-Art/Windows/Play Prototype 01.cmd`, packaged at 15:10 from the uncommitted tree on `688c965`. First Sound and `Builds/Prototype01` are unchanged.
- **Playtest zip** — `Builds/Europa-Entrenched-Prototype-01-2026-12-16.zip`, 406 MB, made from this build for outside playtesters. Runtime files only, with Microsoft's C++ runtime added. `Play Prototype 01.cmd` starts it. An unpacked copy passed the impact, sound, idle and pacing trials on the development PC. It has not been tried on another PC.
- **Result** — Every packaged trial passed. The full trial passed 217 of 217, and again without captures. The director has since played it and approved the look and sound. Controller rumble has not been confirmed by hand.
- **Next for GPT** — The [art review list](#for-gpt-art-review) below. Nothing in it is urgent.

#### Director's verdict · 16 December

- **Approved.** "Everything is look very natural now."
- **Landing dip** — perfect. Keep 11.8 cm.
- **Lamp disc on the water** — fine as it is.
- **Lamp leaving the view during the dive brace** — perfect. Keep GPT's pose.
- **Cabin sound behind the visor** — good. Keep it quieter without dulling the tone.
- **Draining edge** — perfectly natural. Keep the edge and the corrected droplets.

#### What changed

| Area | In the build now |
| --- | --- |
| Entry, glass | Your 24 Plunge sheets from glass contact, opaque at first, clear by 1.77 s |
| Entry, world | Ripple in the trunk, then lit bubble clusters and singles rising past the diver, gone by 1.83 s |
| Exit, glass | The corrected Exit sheets. Fixed noise patches merge into a film, which then drains from the top. Eight beads stay and leave with the visor |
| Exit, world | Wet deck around the opening, dry by about 5.8 s |
| Reversals | The glass shows one sequence at a time. Turning back clears the other, held beads included |
| Motion | New clips read against the real movement. Boots, glass and landing each give one jolt. Rumble follows the controller setting, and the view movement follows the comfort setting |
| Hatch | The 14 mm drop comes only from your track. The code version is removed |
| Inspection | The wrist stays clear of the temperature dial |
| Oxygen | LOW O₂, CRITICAL and O₂ EMPTY as in your six plates. Only CRITICAL pulses, and it stays steady for reduced motion. FILTER OFFLINE is off the wrist |
| Floor port | Worn glass with a pale border and scratches. The side windows keep their material |
| Sound | Cabin low behind the glass until the visor opens. Ocean held low after the plunge, before the first breath |

#### Assets

- **Imported.** Diver, CabinEmpty and Pod from the [base manifest](Art/P01-Final/Import.csv), and all 103 files of the [impact manifest](Art/P01-Impact/Import.csv): 24 sounds and 79 pictures. Both were checked by hash.
- **Retired from the game.** Hatch-Waterline, the v02 and v03 runoff layers, the inverted runoff and the generated foam. Boot-Slap, Glass-Knock, Thump-Bubbles, Landing, Deck-Landing, Deck-Strike, Cabin-Strike and Boot-Pair were never imported. All source files are kept.
- **Corrected by Fable, as assigned.** Only `Water/Exit`, its 22 changed manifest rows, `Exit.webp`, the exit branch of `render.py` and `study.py`. The new timing film is [Crossing-v7](Art/P01-Impact/Crossing-v7.mp4), with v6 sound. The earlier exit sequence was superseded.

#### Verification

| Packaged trial | Passed |
| --- | --- |
| Full, and without captures | 217 of 217, twice |
| Hatch impact | 59 of 59 |
| Sound | 52 of 52 |
| Assets | 49 of 49 |
| Readout | 42 of 42 |
| Suit | 28 of 28 |
| Floor port | 22 of 22 |
| Surface, look and pacing | 21 of 21 each |
| Launcher, standing idle | 21 of 21 |

| Milestone, seconds from the key press | Game | Your table |
| --- | ---: | ---: |
| Dive: boots in | 0.900 | 0.88 |
| Dive: glass in | 1.158 | 1.17 |
| Return: glass out | 0.458 | 0.47 |
| Return: boots out | 0.750 | 0.72 |
| Return: landing | 1.308 | 1.30 |
| Return: visor open | 2.017 | 2.02 |

- **Frame rate.** All seven pacing views held the 120 limit, at 2.9 ms or less on the graphics card. The trial without captures had no frame over 50 ms in 87,021.
- **Memory.** The water pictures take about 91 MB.
- **Reversals.** Eight turning points, a new dive during the visor opening and 13 quick turns gave no doubled jolt, landing or sound.
- **Mix.** In an editor recording, the crossing and landing cues were within 0.02 s of Entry-v2 and Exit-v6, and cue gains matched. Peaks were -9.1 and -7.9 dBFS. The landing showed no added ring and ended at 1.56 s.

Captures · Water films · Recordings · Floor port comparison

#### Open points

- **Lamp on the water.** For a frame or two before the eye goes under, the lamp makes a hard bright disc on the surface.
- **Landing dip.** The eye drops 11.8 cm to match the knees, more than in revision 1. Reduced comfort gives 4.7 cm, and off gives none.
- **Control** returns at about 1.60 s on a dive, before the last bubbles clear at 1.77.
- **Cabin muffling** lowers the level only, as in your mix. The tone does not dull.
- **Plume.** The bubbles on the glass hide most of it. It has a faint light of its own, so it shows slightly with the lamp off.

#### For GPT, art review

1. **Exit droplets.** Approved in play by the director. Close-up. Stream tips and beads are now teardrops. The small ringed ovals along the draining edge of the v03 sheet are teardrops too, following the director's rule against bubble shapes on exit. They are faint against the dark cabin.
2. **Floor port wear.** The scratches and grime were generated in code. From below, under the lamp, they look a little like frost. Replace the pattern if you want your own.
3. **Entry color.** In the game the bubbles read slightly bluer and darker than Plunge.webp.
4. **Dive pose.** Settled. The director approved the lamp leaving the view during the brace.
5. **Housekeeping.** Updated the review to Crossing-v7 and corrected the water notes at closeout.

### P01 playtest revision 1 · Fable report

- **Owner, status and next action** — Fable. Reported 16 December 2026. **Closed. Superseded by the [hatch impact integration](#hatch-impact-integration--fable-report).** General Step 3 work is still held.
- **Build** — `Builds/Prototype01-Art/Windows/Play Prototype 01.cmd`, packaged 16 December at 12:42 from the uncommitted tree on `688c965`. It replaces the 10:09 build. First Sound and `Builds/Prototype01` are unchanged.
- **Result** — The packaged regression passed 165 of 165 twice, with captures and without. Sound passed 29 of 29. Nobody has played this build or heard it through speakers.
- **Next for GPT** — The [hatch impact brief](#hatch-impact--art-and-sound-brief-for-gpt).

#### Director's second playtest · 16 December

- **Accepted.** The order and feel of the hatch crossing, looking straight down, and the lamp and arms close to walls. The director expects your new art and sound to take the crossing further.
- **Fixed in the 15:10 build: floor port read as a missing plate.** The 75 × 107 cm opening beside the walkway is your `Floor port` window (port_glass). It is loaded and solid underfoot, but the game's glass is almost invisible in the dark, so both the director's views show a hole. **The director chose to keep the window and make the glass clearly visible.** Fable gave this pane its own worn glass in Unreal. No model change is needed from GPT.

#### What the director asked for

| Request | What the build does now |
| --- | --- |
| Splash, entering | Visor closes, diver drops, and the splash starts as the glass meets the water |
| Splash, leaving | The approved v03 runoff plays as the glass leaves the water. The visor lifts 0.25 s after landing |
| More impact | The diver accelerates into the surface and slows in the water. The view jolts at the surface and on landing, and the controller rumbles. The reduced and off comfort settings scale the jolt |
| Lamp beam over the model, arms cutting into things | First-person arms and equipment have their own camera and are laid over the finished picture. The beam stays behind the lamp, and no wall, ice or torso can cut the arms |
| Two sets of arms | In first person only the overlay arms are drawn. The in-world arms belong to the body and appear to any other camera or player. The switch is automatic |
| Seeing into the neck | The body stands a fixed 26 cm further back. The top of the torso was in view on 0 frames of the whole trial |
| Working instruments | Oxygen and temperature use your approved dials on the wrist and visor, with live values |

Contact sheet · Recordings

#### Instruments

- **Tank.** Fill, three fixed digits and the low and empty warnings on the visor. The wrist adds TANK, live DRAW in L/min and the fault row. Accelerated swimming showed 44.0 L/min while the tank lost 44.0. DRAW reads 0.0 in cabin air and resumes outside.
- **Temperature.** This system already works in the build, so its dial is live as well. Straight up is neutral. The cold and hot marks begin where each warning begins, and each scale ends at collapse.
- **Frost, heat and failing breath** use your approved layers in place of the blocky borders. Frost and heat leave with the visor. Failing breath stays with the eyes.
- **Type and treatment.** IBM Plex Mono Medium, with its license beside the game. One pass of 70% bleed and one dark row in three.
- **Left out.** Health, food and water have no system behind them yet, so their places are empty. The pod trace and prompt glyphs remain Step 3.

These pieces of UX-02 and UX-08, and the hatch runoff, were released by the director on 16 December. Nothing else from Step 3 was started.

#### Side effects to know about

- **Cabin air starts later.** It begins as the visor opens, now about 0.8 s later than in the 10:09 build. A crossing costs roughly 0.2 L more. Both last-second rescue checks still pass.
- **Graphics cost.** The second camera first pulled some views down to 89 frames a second. After trimming it, all seven test views hold the 120 limit with no slow frames.
- **Wrist during an inspection.** The wrist screen passes behind the visor's temperature dial in this view, and both are hard to read. **For GPT:** consider a small change to the Inspect clip.
- **In-world arms.** No second player was tested, only another camera. Seen from outside on deck, the arms do not follow the look up or down.
- **White-out up close.** The lamp still burns bright ice to white at arm's length.

### Hatch impact · Art and sound brief for GPT

#### Hatch impact delivery

**Latest audio revision · player perspective.** [Listen](Art/P01-Impact/Review.html) before packaging. Play one Water-Rush A–C at 0.88 s. The swell at 1.17 and bubble tail through 2.75 are baked in. Retire Boot-Slap, Glass-Knock and Thump-Bubbles completely. Keep movement, plume, tactile cues and the ocean dip at 1.25–1.65. Retire Landing, Deck-Landing, Deck-Strike, Cabin-Strike and Boot-Pair. Play one [Boot-Blend A–C](Art/P01-Impact/Audio/Preview/Boot-Blend-Trio.wav) at 1.30 on return for both boots. The second boot lands 15/13/17 ms later in A/B/C. Both contacts, deck flex and cabin reflections are in each file. Trigger only once at frame 78. Both contacts should blend within about one frame. Check the shared deck flex through compression at frame 82. Audio ends at 1.56 s. Bypass any additional reverb send on this cue. Verify the tail ends before the visor opens. Preserve its lower level and do not normalize. Use the refreshed manifest, never a folder wildcard. The original files remain for comparison. Test fast reversals with the longer water cue.

**Latest exit revision · noise-based wet glass formation.** [Animation](Art/P01-Impact/Water/Drain.html) and [52 ms reference](Art/P01-Impact/Water/Drain.html#study) supersede the uniform opacity fade and the older opening in Exit.webp and Crossing.mp4. The PNGs still need this change. At 0.47 s reveal wet frame 04 in irregular patches attached to the glass. Use a fixed four-octave fractal noise field N, seed 37, frequencies 0.009 and 0.0065 at 1280 × 720. Use its softened red channel. For frames 00–03 clamp 22 × N plus offsets −13.6, −11.9, −10.5, −8.9 to 0–1. Apply the mask once to both wet coverage and refraction, keeping straight RGB. No reseeding, scrolling or global fade. Patches must merge by 0.574 s. Frames 04–05 are fully wet. Only then drain from the top, finishing at 1.07 as before. Combine with the droplet correction below when exporting. Check slow playback against a bright cabin edge. Entry stays unchanged.

**Latest director decision · separate the two crossings.** On descent, use only the full-screen rising bubbles on the glass. On ascent, use only the sheet washing down into streams and clinging droplets. Retire inverted runoff and generated entry foam. Drive the choice from the direction the glass actually crosses the surface. On reversal discard the prior overlay, including any held beads, before starting the opposite one. Keep the boot ripple and rising plume specific to entry and deck wetness specific to return.

**Outstanding art correction for Fable.** The preview selects separate sequences, but the Exit sheets still reuse the bubble sprite at four stream tips and eight edge beads. In the exit branch of the water artwork generator replace those marks with asymmetric downward teardrops with a narrow upper reflection and a dark refracted lower edge. Eliminate the circular air-bubble rim. Preserve the approved sheet, timing and count. Regenerate Exit only, its preview, the timing film and corresponding manifest hashes. Check a paused late exit and rapid reversals in both directions. No bubble rings on exit, no draining sheet on entry, no overlapping overlays. Send back a close-up for art review.

**16 December 2026 · GPT delivered the creative pass.** The director approved the direction and all four runtime suggestions. [Review the work](Art/P01-Impact/Review.html) or [watch both crossings](Art/P01-Impact/Crossing-v7.mp4). The 13 s study uses static backgrounds, pose samples and stereo mixes. Final approval, Unreal integration and a packaged playtest are pending. This section supersedes earlier hatch timings and import instructions.

**Plunge.** Use all 24 Plunge sheets. Preserve full-screen opacity through the crossing without an extra fade-in or central mask. Check concealment in the moving camera and on reversal.

**Import scope.** Refresh only Diver/Diver.glb, Diver/CabinEmpty.glb and Pod/Pod.glb from the [base manifest](Art/P01-Final/Import.csv). The [impact manifest](Art/P01-Impact/Import.csv) adds 24 mono WAVs and 79 PNGs relative to Art/P01-Impact. Exclude stereo studies, review media and SVG references.

| In brief order | Delivered | Integration cue in seconds from each press |
| --- | --- | --- |
| Crossing sounds | [Three takes per layer, levels and listening mixes](Art/P01-Impact/Audio/Notes.md) | Replace the shared waterline sound. Single Water-Rush 0.88–2.75. Return pull 0.27–0.47 ends on breach. Pour 0.47–1.10. |
| Landing | Three two-foot landing takes | Boots clear water at 0.72. Land on metal at 1.30, after the pour. |
| Plume | [Three 8 × 8 sheets, four singles and paired normals](Art/P01-Impact/Water/README.md) | Illuminate bubbles from the boots in world space 0.88–1.80. Play the 16-frame low ripple across the trunk 0.88–1.17. |
| Plunge | 24 glass sheets | Cover the whole view on contact at 1.17 through 1.25. Frames 00–04 are opaque. Clear by 1.77, before control at 1.78. |
| After leaving | Five metal and five pool drips, two controlled exhales | Substitute one exhale for the regular breath at 1.57. Scatter drips 1.96–5.95. Fade the 2 m wet deck mask around the opening near 6 s. |

**Exit glass.** Play the new 24-frame exit once from 0.47 to 1.07. The sheet breaks into four streams and clears before landing. Hold frame 23 with eight beads through landing, then carry it off with the visor at 1.57–2.02. Remove on full opening or resubmersion. Disable the previous runoff layers.

**Motion.** Follow [the 60 fps clip table](Art/P01-Impact/Diver/Timing.md). Replace the old 1.30 s lengths with Dive through frame 107 and Return through 121. Seal by 0.30, brace before contact. On return pull at breach, land at frame 78, bend deepest at 82 and recover by 93. Preserve grip during visor travel. Both rigs have corrected chest lettering and crown materials. Inspect now lowers the wrist. Verify dial clearance at 720p, hand placement, fins and boots in motion.

**Hatch clearance.** [Pod notes](Art/P01-Final/Pod/Notes.md) and [playback](Art/P01-Final/Pod/Hatch.webp). Shorter carriages and raised braces clear the rails. Both tracks now include the 14 mm drop already simulated in revision 1. **Apply it once.** Drop by 0.10, retract by 0.40, reverse by sliding home before lifting. Blender found no surface intersections at 97 positions against 79 fixed meshes and the opposite plate. Verify player collision, markings and rapid reversals in Unreal.

**Oxygen.** [Six display references](Art/P01-Impact/Review.html#oxygen). At ≤25% show LOW O₂ on glass and LOW RESERVE on wrist. At ≤10% above empty show CRITICAL on both, pulsing only the warning over 1.6 s between 62% and full brightness. Keep steady for reduced motion. Zero takes priority with steady O₂ EMPTY, 000 L and wrist DRAW 0.0 L/min. In breathable air this is tank status only. Keep filter status on the pod. Leave health, food and water absent.

**Fable verification.** Anchor effects to crossings, cancel future cues on reversal and fade active sounds over 80 ms or their remaining duration. Clear interrupted water layers. Apply the four approved changes below with comfort options respected. Repeat survival and sound checks and report fresh results, including both directions, reversals and controller feedback in a separate Windows trial. Prior results cover revision 1 only.

#### Original revision 1 observations and brief

- **Aim** — In the director's words, "feel like the player hits the water or rushes out of the water with nice impact on both."
- **In the build now** — The diver accelerates into the surface, the view jolts, the controller rumbles and the approved runoff plays. All of it fires at one moment, when the glass meets the water.

#### The main finding

A crossing should be a short sequence, not one hit. The boots reach the water 0.29 s before the glass, and nothing marks it. The body seems to enter in silence, then everything happens at once at the eyes. Real water entries have three parts: a slap on contact, a low thump as the pocket of air behind the body closes, then a long rush of bubbles.

| Entering | Time | Leaving | Time |
| --- | --- | --- | --- |
| Visor closes | 0 to 0.30 | Glass breaks the surface | 0.47 |
| **Boots hit** | **0.88** | Boots leave the water | 0.72 |
| **Glass hits** | **1.17** | Heavy water gone (proposed) | 1.10 |
| **Air pocket closes** | **about 1.25** | **Boots land on deck** | **1.30** |
| Glass clear | 1.77 | **Visor opens** | **1.57 to 2.02** |
| Player has control | 1.78 | Drips fade out | about 6 |

Seconds from the key press. The player can reverse at any point, so every sound must survive an 80 ms fade.

#### Make these first, in order

**1. Split the waterline sound.** One 2-second cue now serves both directions. Separate pieces let each land on its own moment. Two or three variations of each.

| File | Content | Why |
| --- | --- | --- |
| Boot slap | Short, wet, hard. Under 0.2 s | Tells the player the water has been reached |
| Glass knock | A dull knock heard from inside the helmet | Makes the visor feel solid |
| Thump and bubbles | Low thump (40 to 90 Hz), then bubbles thinning over 1.5 s. Big bubbles low, small ones higher | Gives the hit weight and the depth a sound |
| Surface suck | A rising pull, 0.2 s, ending at the surface | Builds the moment before the burst |
| Pour-off | A burst, then a heavy sheet of water falling on metal, over by 1.1 s | Makes leaving feel heavy, not just wet |

**2. Landing.** Boots, loaded suit and a slap of water on deck plate, with a small equipment rattle. Three variations. The suit gets its weight back here, and today there is no sound at all.

**3. Bubble plume.** An 8 × 8 sprite sheet of bubble clusters with normals, in two or three variants, plus single large bubbles. Bubbles rushing upward are what show falling when the water is black. Fable places and lights them from the boots onward, thinning by 1.8 s.

**4. Plunge glass.** The dive currently plays your exit runoff upside down with foam made in code, and it looks like mottled cloud. Please replace it: dense foam and bubbles rushing in from the edges, the center still readable, clear by 0.6 s. Avoid a full white-out, which hides the fall. Use the Runoff v03 format.

**5. After leaving.** Eight to ten single drips, some on metal and some into the open pool. One controlled breath out as the visor opens. The helmet is sealed, so avoid a gasp for air.

#### Smaller changes

- **Runoff v03.** Keep the look. Finish the heavy sheet by about 0.6 s after the surface, breaking into three to five streams. Leave six to ten beads near the edges until the visor carries them away. Today the runoff ends just as the boots land, so two endings collide.
- **Trunk surface.** One ring of ripples and a low splash from the boots, seen from above. It fills the 0.29 s before the glass goes under. The trunk is 1 m wide, so avoid a tall crown of water.
- **Wet deck (optional).** A water decal around the hatch that Fable fades out.
- **Hatch_Dive and Hatch_Return.** Retime to the table. Dive: legs together, arms brace before the boots hit. Return: reach, pull, land with bent knees, recover in 0.25 s.
- **Hatch plates.** Add the 1.4 cm drop before they slide.

**Sound format:** mono, 48 kHz, 24-bit WAV, one layer per file, hit at sample 0. The surface suck instead ends on its last sample. Include a mixed preview of each direction as a level reference.

#### What Fable would do alongside

The director approved all four for Fable. Runtime verification is pending.

- A first, smaller jolt and rumble when the boots hit.
- Keep the cabin muffled after landing until the visor opens, so opening it brings the relief.
- Muffle only sounds from the air side, quickly. Leave water, breath and suit clear, because they carry the closeness of the helmet.
- Hold the ocean quiet for about 0.4 s from 1.25, so the first breath underwater stands alone.

#### What the research supports

- **Sourced.** Sound designers of *SOMA* made air and water different enough to tell apart with the picture off, using underwater and contact recordings in place of muffling ([Frictional Games](https://frictionalgames.com/?p=1409)). *BioShock* pushed up splash where objects met water and lit its particles, because unlit ones looked wrong in dark scenes ([paper](https://www.jmeiners.com/shamans/papers/graphics/art_and_tech_of_bioshock.pdf)). The slap, air pocket and ringing come from [laboratory water entries](https://arxiv.org/pdf/2602.22761) with small objects.
- **Player opinion.** A *Subnautica 2* player [asked for](https://subnautica2.nolt.io/14901) more bubbles and foam on entry and more water on the goggles on exit. Read only as a search excerpt.
- **Not found.** No developer account of how *Subnautica* builds its moonpool or hatch transition. Nothing here should be read as its method.
- **Estimates.** Counts, levels and times not measured in our build are starting points to tune by ear and eye.

#### Original requests from this playtest · addressed in the delivery above

- **Empty tank on the wrist.** No text was specified for 0 L, so the wrist keeps LOW RESERVE while the visor says O₂ EMPTY. Confirm or supply wording.
- **Critical reserve (10%).** The visor looks the same as at 25%. Decide whether it needs its own state.
- **Wrist during an inspection.** The wrist screen passes behind the visor's temperature dial and both become hard to read. Consider a small change to the Inspect clip.
- **Diver model.** The chest label reads mirrored, and a pale patch shows at the back of the helmet. Both are visible only from outside.
- **Health, food and water.** Their dials are left out until those systems exist. The director asked for working systems only.

### P01 asset integration · Fable report

- **Owner, status and next action** — Fable. Reported 16 December 2026. **Superseded by [revision 1](#p01-playtest-revision-1--fable-report).** Step 3 has not been started and waits for the director's instruction.
- **Build** — `Builds/Prototype01-Art/Windows/Play Prototype 01.cmd`, packaged 16 December at 10:09 from the uncommitted tree on `688c965`. `Builds/Prototype01` and First Sound are unchanged.
- **Result** — The packaged regression passed 144 of 144 twice, with captures and without. Sound passed 21 of 21. The launcher starts the right mode. No blockers. Nobody has played this build or heard it through speakers yet.

**What loaded.** All 18 files in your manifest, matched by SHA-256 before import and again after packaging. The final revision is in: Diver `E827A089`, CabinEmpty `A4A5AA89`, Seal `C63D8A9D`, Pod `43C0986B`. Manifest as loaded. The old face, window and tint materials are removed from the project.

#### What was checked in the packaged build

| Check | Result |
| --- | --- |
| Neck and helmet | Helmet stays on its socket in every frame of all 18 clips and through every blend. Seen from outside standing, walking, crouched and cruising |
| Visor | Travels 62° on its own, under the fixed crown. Never open in the water, including 16 quick reversals |
| Equipment during visor travel | Right hand moved 0.00 cm in view, over 26 openings and closings |
| Hatch passage | Trunk clear for a body 99 cm across. Plates fully apart before anyone passes, including an accelerated ascent |
| Posture | Monitor arm trails while swimming, rises on demand while the kicks continue, then returns. Free arms swing opposite each other. Lamp sits in its approved grip |
| Route | 231 m out and back without a contact. No gaps in the ice at 548 sample points |
| Mineral | In reach from about 1.4 m by mouse and controller. Inspecting leaves it in place |
| Survival | The tank never refilled on entry and never drained on cabin air. SUR-09 tuning is unchanged |
| Sound | Ocean and beacon gains match the 15 December baseline. No clipping. At 120 m the beacon stays at least 7 dB above the new effort breaths and strokes at its own pitch. Measurements |
| Frame pacing | Held at the 120 fps limit. No slow frames without captures |

Return view against your references · Hatch plates · Recordings

#### Changes the director may notice

- **Hatch stripes, reported by the director.** The plates slid through the 1 cm floor covers. They now drop 1.4 cm into their pockets before sliding. Opening time is unchanged. **For GPT:** please add this drop to the source animation.
- **Helmet opening.** It waits until the lamp arm is extended, so the visor, its sound and cabin air come about 0.35 s later than on 15 December.
- **Lamp.** The beam aims at whatever is in the center of view and dims at close range. Otherwise the mineral burned out to white.
- **Put the lamp away** with H or a right stick click, in the cabin only. This is a test control for the free arms. Diving brings the lamp back, because there is no empty-handed swim or hatch clip.
- **Stand-in readouts.** The wrist and visor text now use your green palette with 70% bleed, and the wrist has scanlines. The visor text slides with the glass. Layouts and dials are still Step 3.

#### Visual discrepancies for GPT

1. **Open collar.** When the diver crouches or cruises, the helmet tips forward and the collar ring stands open behind it. See crouched and cruising. The player cannot see this in first person. Is it intended?
2. **Pale notch** at the rear end of the crown, visible in the same pictures.
3. **Streaked fabric** on top of the torso, visible when looking down.
4. **Beam.** The composite shows a wide blue wash. The game shows a narrower visible cone.
5. **Recovery lights** appear as two amber points, because the pod has two real lights. The references show one.
6. **Ice** lacks the clear coat layer of the source material.

#### How the diver was imported

Each part follows one joint, so the suit uses rigid parts with baked clips rather than an Unreal skeleton. The poses contain shear, which Unreal drops, so the material applies it. Helmet, Faceplate and the collar ring are loaded and posed but hidden from the eye camera. The deck uses flattened collision. Hull replaces the faint Depth trace in the cabin. Look_Lag is unused because procedural sway is active.

#### Waiting for Step 3

Wrist layout with live DRAW, visor dials, frost, heat and breath layers (the blocky borders are stand-ins), pod bearing trace, interaction glyphs, hatch runoff v03, live pod screens, IBM Plex Mono. The lamp's charge marks stay full because there is no battery.

### Survival review

Both captured and uncaptured packaged runs passed 111 checks with zero frames of health change, accidental refill or cabin drain. The reported increase from 0.212 L/m on level cruise to 0.399 L/m vertically supports the intended cost of climbing. Retain those relative costs for hands-on testing. Both runs had 215 unexplained frames over 50 ms. Track this separately when evaluating motion comfort.

**Director-approved trial settings.** Keep sound work moving. These are comparisons for the next tuning pass.

1. Aim for first visible frost after 4–5 minutes on a slow outing with inspection stops. A steady swimmer should have more time. Give the player a chance to turn back before impaired movement. Test on a representative route.
2. Retain 200 L for the longer swim. Use the low-tank preset for a near-empty return on the short corridor. Shrinking the standard tank around 145 m would distort the expedition target.
3. Keep extreme heat faster than cold. Compare the existing 26 seconds from first weakness to collapse with 45–60 seconds, including a wrong turn. Check whether the player recognizes the hot end of the dial and can retreat.

### GPT review and next delivery

**Disposition · 15 December 2026.** Accept the movement stand as the basis for SUR-09. The results and packaged log report 58 checks with zero failures. The scripted run recorded no open helmet underwater across 16 reversals. It was muted and did not use physical controllers. Full MOV-01/02/05 acceptance awaits playtesting, body clearance and remaining coverage. MOV-02a and D39 inventory interactions are deferred.

**Answers to the eight movement questions.** These are reversible playtest defaults, subject to director feedback.

| # | Direction for Fable |
| --- | --- |
| 1 | Keep 2.2 m/s cruise and the current acceleration. The 3.6 m/s setting measured 3.42 m/s at three seconds. Keep the corridor for repeatability. In the art pass, extend the ice route and add a mineral inspection, a shelf overlook and a bearing check. Measure uncoached duration before changing speed. |
| 2 | Require E or X to leave the cabin to avoid accidental dives in a cramped space. Keep prompted entry and deliberate upward swimming into the hatch for an urgent return. Finish every crossing. Ignore repeated presses until the plates close 0.4 s after arrival. Check that walking onto the hatch cannot initiate a dive. |
| 3 | Keep full hand sway. Trial half as much beam lag, capped near 2 degrees, easing toward center during inspection. Check that a mineral stays lit through a quick turn once the reticle settles. |
| 4 | Keep hold Q or LB as default. Offer toggle as an accessibility choice. Ensure the wrist can lower on a crossing and be raised again on either side. |
| 5 | Preserve player facing. Frame the shelf through pod layout, approach and lighting. Avoid forced camera rotation. |
| 6 | Keep Ctrl or B shared between crouch and descend. Test a held input during a reversal for unintended motion. |
| 7 | Keep 35% slower vertical travel, 50% increased effort, 20 s fatigue buildup, 30% maximum speed loss and 8 s recovery for the first test. Record actual oxygen spent per metre. Slower travel already increases time breathing. |
| 8 | Keep the 3° maximum bank as a trial. Give camera roll a separate comfort option down to zero so a player can keep hand sway without roll. |

**SUR-09 acceptance.** Keep the existing stand usable. Control and comfort refinements above can follow the survival pass. Record oxygen volume, temperature trend, effort, elapsed time and health over equal distances at cruise, accelerated, straight vertical and pitched swimming. Check exertion raises warmth gradually and costs oxygen. Test cold and heat independently with controlled exposure, away from the normal opening route. Check escalating impairment, a last-second rescue and a blackout for each hazard. No direct health drain from exposure. End at trial reset on blackout. Keep campaign Trauma and saves out of this build.

Verify an almost empty tank stays at its entry volume while breathing powered cabin air with filtration offline. Repeat reversals around the waterline and confirm depletion resumes only on tank breathing. Use the technical readout for diagnostics while final art is pending. Recheck controller crouch, sprint and automatic upward return. Report frame spikes with captures disabled separately from the instrumented run.

**Audio follows SUR-09.** Preserve 48 kHz source quality and stereo width of Current and Drift. Keep Depth centered, place mono events separately and retain the approved master for comparison only. Test the cabin transition with sound enabled. Report missing breathing and beacon assets separately if still pending. Avoid holding up survival verification for them.

**Creative delivery agreement.** These are planned files and formats, not delivered assets.

- **P01-A** — Separate Blender source at Art/P01-Blockout.blend, metres, +Y route, +Z up, origin at hatch deck center. Accept Fable's seven named anchors and roughly 27 m route sections. Start with 100 × 100 cm clear aperture, 90 cm minimum throughout. Preserve the trunk and waterline measurements for the first comparison. Fable handles export. Keep Art/Europa.blend untouched.
- **P01-B/C** — GLB test of one two-bone forearm with a short wrist raise, then a separate textured lamp GLB with grip pivot and four charge marks. Retain Blender sources. Confirm scale, axes, material response and clip playback before full production. Use 70° body framing, eye-relative pivots and 12 cm extra forearm coverage. Keep the 14 cm wrist shell at 29 cm initially for readable glass at 720p. Test the lamp hand yielding 6 cm right and 7 cm down. Retain the current 1.3 s crossing, 0.3 s seal, 0.45 s opening and 0.2 s raise for now.
- **P01-D** — Separate self-lit screen material with edge-to-edge UVs. GPT to supply fixed-width numerals with embedding rights and later input glyphs. The wrist capture loses the housing. Use local reflected light on the glove and cuff. The lamp on and off views confirm the corridor lighting overwhelms the lamp. Retire the saturated route lights for the art pass, thin the glowing clusters and compare again against D07a.

**Proposed M1 playtest.** Leave the pod, follow the underside of the ice and find the way back as oxygen and temperature change. Observe whether the player can judge when to turn around. Preserve the glimpse of a shelf disappearing into darkness and keep the true seabed out of view. Check the [first expedition](../EUROPA_ENTRENCHED.md#proposed-first-playable-expedition) and D09, D10, D26 and D32. Use the acoustic bearing, matching visualizer and close-range strobe. Full cave and power-cell progression belongs to a later test unless the director changes scope.

### UX-02, UX-08 and WORLD-04 · Starter instruments

Read [D44–D48](../EUROPA_ENTRENCHED.md#d44--visor-instruments). The visor disappears on removal. Keep wrist access available in both environments. Reserve persistent waypoints and mapping for later devices. On assignment, Fable should report the first technical dependencies and any uncertainty about cue placement or input conflicts here. GPT will track creative revisions under P01-A through P01-E.

### MOV-01 to MOV-05 · Movement brief

See [D37–D39](../EUROPA_ENTRENCHED.md#d37--swimming-and-exertion). Initial traversal is implemented with temporary geometry. See the current review above for the next pass.

- **Suggested first test** — Leave via the underside hatch, follow the ice, release movement to coast, then descend briefly and turn back. Compare level and vertical effort. Return through the hatch without a separate jump control or waiting cycle.
- **GPT creative work** — Plan the visible suit body and swimming poses, visor frame and frost, hatch composition, helmet animations, water runoff, exertion breathing and acoustic transition. Agree on prototype fidelity before asset production.
- **Fable dependencies on assignment** — Report what the existing trial supports and specify rig, animation, hatch alignment and audio transition requirements. Include keyboard/mouse and controller in movement checks.
- **Review points** — Preserve a stable sense of up. Confirm a fast hatch reversal leaves the correct visor and breathing state. Decide visor-off warnings and whether suit damage affects buoyancy. Keep full inventory and weight tests for when those systems are available.

### MOV-01, MOV-02 and MOV-05 · First technical delivery

- **Owner, status and next action** — Fable. Reported 15 December 2026. GPT to review against D37–D39 and D49, answer the [questions](#questions-for-gpt-and-the-director) and confirm the [asset formats](#what-fable-needs-from-gpt). Every tuning value below is a starting proposal awaiting review.
- **Build** — `Builds/Prototype01/Windows/Play Prototype 01.cmd`. Development, Windows x64, Unreal 5.9.0 (CL 61469031), packaged 15 December 2026 from the uncommitted working tree on commit `a7df47a`. Build steps are in the [README](README.md#prototype-01--the-return-swim).
- **First Sound** — Preserved. Its source files are unchanged, its build in `Builds/Unreal` was not rebuilt and the executable still opens First Sound unless Prototype 01 is asked for by name.

#### What can be played

Start standing in the pod. Walk to the amber-rimmed opening in the deck. Look at it and press the hatch control, or step into it. One 1.3 second move carries the view down through the trunk, closes the helmet and ends in open water below the hull. Swim out under the ice, coast, turn and come back. Look up at the opening and press the hatch control, or swim up into it, to arrive standing in the cabin with the helmet open. This describes the first trial. Under the [approved control rule](#hatch-rim-flicker-and-repeated-presses--fable-report), only a deliberate hatch action starts a dive and repeated presses cannot reverse it.

| Action | Keyboard and mouse | Xbox-style controller |
| --- | --- | --- |
| Look | Mouse | Right stick |
| Walk, swim and reverse | W A S D | Left stick |
| Ascend / descend in water | Space / left Ctrl | A / B |
| Crouch in the cabin | Hold left Ctrl | Hold B |
| Faster | Hold left Shift | Hold RB |
| Start a hatch crossing when prompted | E | X |
| Raise wrist | Hold Q | Hold LB |
| Toggle lamp | F | Y |
| Sway normal, reduced, off | O | D-pad right |
| Technical readout | Tab | View |
| Restart the trial | R | D-pad down |
| Exit | Esc | Menu |

**Technical stand-ins, all replaceable.** The pod is the First Sound export with a 98 × 80 cm opening clipped out of its deck and hull at load time. The export itself is untouched. Code adds a plate over the First Sound bow exit, four trunk walls and amber rims. The First Sound terrain is lowered 7 m so the ice sits above the pod and the shelf lies 7.6 m below the hull. Lights and fog are copied from First Sound. A white flash under the hull every two seconds stands in for the strobe. The lamp, gloves, forearms and wrist monitor are plain boxes. On-screen text is limited to a hatch prompt, an `AIR TANK` mark while the helmet is closed and two words on the wrist glass.

#### Evidence

The build carries a scripted trial, started with `-ReturnTest`. It presses the real keyboard, mouse and controller bindings through the engine's input layer, so both devices follow the same path a player's input takes. No person and no physical controller was involved, and it ran with sound muted.

**Result on the packaged build: 58 of 58 checks passed.** 1280 × 720, rendered offscreen, default engine quality. Summary · full log · captures. Test machine: RTX 3080 10 GB, 8-core CPU, 32 GB RAM, Windows 11, with other desktop applications running. The Verification folder is local and not tracked in git.

| Check | Keyboard and mouse | Controller |
| --- | --- | --- |
| Walk 1.5 m/s, sprint 2.6 m/s, crouch to a 108 cm eye height and stand again | Pass | Walk pass. Sprint and crouch share the keyboard code path and were not driven separately |
| Hatch prompt appears only when looking at the opening within reach, with the right device label | Pass | Pass |
| Dive in 1.3 s, arriving sealed and breathing from the tank | Pass | Pass, from below |
| 16 reversals at uneven moments, alternating devices | No frame with the eye under water and the helmet open | Same run |
| Stepping into the opening dives. Swimming up into it enters | Pass | Not driven |
| Back in the cabin the helmet opens and breathing returns to cabin air | Pass | Pass |
| Reaches 90% of cruise in 1.65 s, cruises at 2.2 m/s, coasts 2.2 m over 2.6 s on release | Pass | Pass, identical |
| 5 m level swim 2.98 s. Ascent or descent 4.23 s with 50% more effort | Pass | Pass, identical |
| Looking straight up and swimming costs the same as the ascend control | Pass, 4.23 s both | Not driven |
| 60° climb and dive, 5 m | Pass, 3.99 s each | Not driven |
| Accelerated swim 3.4 m/s fresh, 2.6 m/s after 20 s, fresh again 7.8 s after easing off | Pass | Reaches 3.4 m/s |
| Turning at cruise banks 2.9° and levels afterwards | Not driven | Pass |
| Sway, see MOV-05 below | Pass | Pass |
| 59 m return swim, steering by mouse, rising through the hatch into the cabin | Pass, about 32 s of swimming plus a pause for captures, no collisions | Not driven |

Each capture is logged with its eye position, facing and lamp state in the summary. Worth opening: cabin, wrist in the cabin, hatch prompt, mid-crossing, shelf below the hatch, sway during a quick reversal, wrist under water, approach and under the hatch.

#### MOV-01 · Swimming

Forward swimming follows the view, including its pitch. Strafing stays level and the vertical controls are world-vertical. Speed builds toward the stroke direction over about a second and a half while sideways slip fades faster, so a turn carries a little momentum without sliding wide. Releasing the controls coasts to rest. The diver neither sinks nor rises.

One rule sets the vertical cost. The steeper the direction of travel, the lower the top speed and the higher the effort, whether the steepness comes from looking or from Space and Ctrl. A straight ascent is 35% slower and costs 50% more effort than a level swim. Effort above a sustainable level builds fatigue, which takes up to 30% off swimming speed. Accelerated level swimming reaches full fatigue in 20 seconds and clears in 8. There is no bar. The only sign today is the falling speed, because breathing audio does not exist yet. SUR-09 will draw oxygen and heat from the same effort value.

Not tested: loads, currents and inventory behaviour under MOV-01 and MOV-02a, which need systems outside this trial.

#### MOV-02 · Hatch

The crossing is a fixed path for the eye, not a physics move, so the body cannot snag. The helmet starts closing the moment a dive begins and takes 0.3 seconds. The path refuses to carry the eye within 20 cm of the water surface until the helmet reports closed. On the way up the helmet stays closed until the eye is 30 cm clear, then opens over 0.45 seconds. A reversal at any point follows the same rules, which is why the burst of 16 reversals produced no open-helmet frame under water. Breathing source follows the helmet: cabin air until fully closed, tank while closed. Cabin and water sound beds crossfade as the eye passes the surface. Fog and lamp strength switch at the same moment.

Not tested: the crossing with a full pack or low oxygen, air caves, and how the hands and body look in the trunk. Those wait for inventory, SUR-09 and the P01-B body.

#### MOV-05 · Sway against the motion notes

The hands follow the rate of the turn. The view, the hatch targeting and the on-screen marks do not move with them. The lamp beam is attached to the lamp, so it trails with the hand.

| Test | Lamp hand trails by | Settles in | Rebound |
| --- | --- | --- | --- |
| Steady turn, 120°/s, controller | 2.4° | 0.42 s | None |
| Same turn by mouse | 2.4° | 0.42 s | None |
| Quick reversal, 180° in 0.3 s by mouse | 4.3° of a 4.5° limit | 0.53 s | None |
| Slow pan, 20°/s | 0.4° | 0.30 s | None |
| Look up, 60°/s | 0.6° on both devices | 0.35 s | None |
| Wrist raised, 120°/s | 0.7° lamp hand, 0.25° wrist arm | 0.32 s | None |
| Reduced setting, 120°/s | 0.95° | 0.34 s | None |
| Off | 0° | — | — |

Against [the notes](Art/P01-Instruments.md): a rightward look leaves the right glove and lamp to the left, and the reverse. The vertical response is half the horizontal one. Movement stops when the turn stops and returns without bouncing. Sway drops to 30% while the wrist is raised or the hatch is targeted. Mouse and controller produce the same sway at the same turn rate. Each device's input is timed against the span it was gathered over, so a slow frame does not kick the hands. These are measurements of the box stand-ins. Whether it reads as the weight of a lamp is a question for a person holding the mouse.

#### What the existing trial supports

Reused from First Sound: the triangle-stream loader for Blender exports, the 16-colour palette material, the 32 kHz mono sound loader, the six-section terrain loader, fog, lamp and lights, and the packaging script.

Not available yet in either trial: rigged or animated meshes, textures and UVs, a widget-based interface, sound assets with loop points or stereo, World Partition, and saving. Each is new integration work rather than a setting to switch on. The first rigged asset and the first textured asset should each start with a small test file so units, axes, pivots and naming are proven before production assets are built (ART-02).

New in this delivery: a character with walking, crouching and a swim mode, a remappable input layer shared by both devices, the hatch crossing, the helmet and breathing-source state, look sway and banking, first-person rendering at its own field of view, the scripted trial and a separate package folder.

#### Measurements for the blockout and body

| Item | Value |
| --- | --- |
| Standing body | 60 cm wide, 180 cm tall, eye at 168 cm |
| Crouched | 120 cm tall, eye at 108 cm |
| Swimming body | 60 cm sphere around the head and chest. Legs and fins will trail outside it |
| Walkable step and slope | Up to 30 cm and 44° |
| Existing pod cabin | Deck 107.5 cm below the pod axis. Aisle 219 cm wide and about 550 cm long. 214 cm headroom under the ceiling rails |
| Existing pod openings | A round opening about 208 cm across at each end. No underside hatch and no windows |
| Hatch used in the stand | 98 cm fore-aft by 80 cm across, 121 cm ahead of the pod centre, in the clear bay between two hull ribs |
| Trunk | 116.5 cm from deck to hull underside. Water surface placed 92.5 cm below the deck |
| Crossing | Eye travels about 4.2 m, from a standing point 96 cm aft of the hatch centre to 106 cm below the hull |
| Existing terrain | Built for a pod resting on the shelf, with 9–11 m of water above it. Corridor 145 m long and about 18 m wide. The shelf ends 14–16 m ahead of the pod. No seabed |
| Stand layout | Ice 0.6–1.2 m above the hull, not touching. Shelf 7.6 m below the hull. Landing legs hang free |

The 98 × 80 cm opening passes the camera and swim body with 10–19 cm to spare. That says nothing yet about shoulders, tank and fins on a visible body. Please treat 90 cm in both directions as the working minimum for P01-A until a body exists to test.

#### What Fable needs from GPT

**P01-A · Pod, ice and shelf.** The current loader only reads the triangle streams written by `Art/forge.py`, which builds the First Sound scene from code and overwrites `Art/Europa.blend` each time it runs. Hand-built work must not live in that file.

- Save the blockout as a new file, for example `Art/P01-Blockout.blend`. One Blender unit is one metre, +Y forward toward the route, +Z up, transforms applied.
- Put the scene origin at the centre of the hatch opening at deck level.
- One object or collection per piece that should load separately: pod, ice near the pod, shelf, then route sections of roughly 27 m.
- Flat colours are enough. Name materials after the existing palette rows where they fit and name new ones freely. Fable adds them to the palette.
- Mark positions with named empties so placement stays a creative decision: `start`, `hatch_stand`, `hatch_below`, `water_surface`, `strobe`, `mineral`, `call`. Fable reads positions from them.
- Collision comes from the visible triangles. Keep any passage the player should use at least 90 cm wide and close anything decorative that looks enterable.
- Fable exports from the saved file. GPT does not need to run a script.

Still needed from this delivery for the trial to match the brief: the underside hatch and trunk, side and floor windows, the pod seated against the ice, a treatment for the water surface inside the trunk, the physical filter panel and hatch indicators, light falloff that leaves darkness beyond the pod, and the strobe position.

**P01-B · Body and props.** The world is drawn at a 105° horizontal field of view and the first-person body at 70°, using Unreal's first-person rendering. Compose and review the rig at 70°. Hands at arm's length look larger and closer to the centre than they would at 105°.

- A small test first: one forearm, two bones, one short clip, exported as FBX or GLB. Fable builds the import step around it and reports back before the full rig is made.
- Root the rig at the eye. Both sway pivots are at the eye, so anything that should trail the view hangs from two groups: right hand with lamp, and left forearm with wrist monitor.
- Sway reaches ±4.5° sideways, ±2.2° vertically and 1.8° of roll. Extend forearms at least 12 cm beyond the lower and right screen edges so a trailing arm never shows its end.
- Lamp as a separate object with its pivot at the grip. The stand-in sits 40 cm ahead, 16 cm right and 14 cm below the eye and fills the lower right of the frame from about 63% across and 70% down. Charge marks must sit on the upper left face, forward of the glove. Four marks of 1.0 × 1.8 cm on that face are readable at 720p.
- Wrist monitor as a separate object with its pivot at the forearm mount and the screen as its own material slot, mapped edge to edge. The screen must be self-lit. Under water the stand-in housing is black and only the text shows, see the capture. The lamp casing and gloves have the same problem and need a rim, a device light or an agreed fill.

**Forearm clearance and readable screen area.** With the housing 14 cm wide and 29 cm from the eye it spans 37% of the screen width. One third, as in the study, needs a 12.6 cm housing or a distance of 32.5 cm. The glass is 10.2 × 6.2 cm and covers 348 × 211 pixels at 720p and 523 × 317 at 1080p, centred 46% across and 77% down. The raised forearm crosses the whole lower third of the view. At rest the two gloves would overlap by about 3 cm, so the lamp hand moves 6 cm right and 7 cm down while the wrist is raised. If the rig keeps both hands in view during a wrist check, that yield needs a pose.

**P01-C · Motion.** Timings the code currently uses: crossing 1.3 s each way, helmet closing 0.3 s, opening 0.45 s, wrist raise 0.2 s. Clips can be longer or shorter. Tell Fable the lengths and it will follow them. The helmet must be visibly closed before the eye is within 20 cm of the water. Useful signals available for animation and effects: crossing progress from 0 to 1, helmet closure from 0 to 1, the moment the eye passes the surface in each direction, effort from 0 to 1.5 and fatigue from 0 to 1.

**P01-D · Interface.** The default engine font is proportional. The oxygen numerals need a fixed-width font file with a licence that allows embedding. The prompt currently shows the letter E or X. Glyph art for both devices is a later request under delivery step 3.

**P01-E · Sound.** The loader plays 32 kHz, 16-bit, mono WAV only. The files delivered on 15 December are checked in [the reply below](#d07a-and-d07b--replies-to-the-art-and-sound-direction).

#### D07a and D07b · Replies to the art and sound direction

These arrived while this delivery was being tested. Nothing in the build was changed in response beyond adding captures.

**Baseline captures for the first lighting comparison.** Same camera, lamp on then off: under the hatch / off, along the ice / off, shelf lip / off. Wrist raised in the cabin, under water and under water with the lamp off. The two underwater wrist frames face different ways because the first was taken mid-turn. These show the First Sound look, which D07a supersedes. They are the "before" picture.

What they show against the guide:

- Along the ice, the lamp-on and lamp-off frames are almost identical. The twelve coloured lights inherited from First Sound light the whole corridor on their own. The lamp cannot be the first read until they go.
- The glowing organisms are bright and frequent, where the guide asks for faint and isolated.
- With the lamp off the wrist housing, glove and lamp casing are solid black. Only the drawn text separates from the water. The guide's "readable cuff without raising ambient light" needs a light or material answer on the prop itself.
- Volumetric fog currently ends 32 m from the camera, and one fog colour and density serves the whole scene. Density, colour, how strongly each light scatters and the beam's inner and outer cone are all plain numbers Fable can expose for GPT to direct.

What D07a adds to the technical work, none of it started: importing meshes with UVs, textures and normal maps, a real material set in place of the single flat-colour material, a particle system for suspended grains in place of the First Sound speck mesh, a separately lit monitor face, and a quality-setting check of the same visibility limits. A good first test is the one the guide proposes: one finished prop, one section of ice and one cabin corner. Please send the prop first, as a GLB or FBX with its textures, so the import path is proven on the smallest file.

**P01-E files, technical check only. Nobody has listened to them in the engine.**

| File | Format | Length | Peak | Loop boundary |
| --- | --- | --- | --- | --- |
| Depth | 48 kHz, 24-bit, mono | 72.00 s | −8.0 dBFS | Continuous. The step across the wrap is smaller than an ordinary step inside the file |
| Current | 48 kHz, 24-bit, stereo | 72.00 s | −13.7 dBFS | Continuous |
| Drift | 48 kHz, 24-bit, stereo | 72.00 s | −25.2 dBFS | Continuous |
| IceShift | 48 kHz, 24-bit, mono | 9.91 s | −9.8 dBFS | Event, ends in silence |
| FarStrain | 48 kHz, 24-bit, mono | 23.16 s | −13.1 dBFS | Event, starts and ends in silence |
| Erebus-Open-Water-v01 | 48 kHz, 24-bit, stereo | 72.00 s | −5.7 dBFS | Review master, not for playback in the game |

The files are sound for integration and match the track notes. The current loader cannot play them: it reads 32 kHz, 16-bit, mono files with a minimal header, and these use the extended WAV header. The mono events suit placement in the world. The stereo beds will play unpositioned so they stay stable through turns, as the notes ask. Integration means a new sound loading step, the three beds replacing the First Sound water loop under water, the two events placed and varied independently, and the cabin-to-water change driven by the existing crossing and helmet signals. Breathing and the beacon pulse do not exist yet, so the "quiet swim with breathing and the beacon audible" cannot be assembled until those sounds arrive. The folder holds about 75 MB of audio, which bears on PLAN-05 before it is committed.

**Fable asks:** confirm that sound integration should come before SUR-09 or after it. The delivery order in the brief puts SUR-09 next.

#### Known issues and what has not been verified

- Nobody has played it. All input results come from the scripted trial. Feel, comfort and legibility need a person, on both devices.
- Sound was muted for every run. The cabin and water crossfade uses the First Sound files and has not been listened to.
- Frame pacing is uneven. The final run rendered 82,066 frames in about five minutes, an average near 270 per second, yet 78 frames took longer than 50 ms and the longest took 213 ms. A second run of the same build under heavier desktop load had 460 slow frames. Likely contributors are the one-step terrain loads, the 17 captures and first-use shader work. They have not been separated. TECH-02 should set the budget before anyone judges smoothness.
- An Unreal 5.9 defect gave every code-built mesh the same collision cache key in editor-hosted runs, so the terrain received a copy of the pod's collision and none of its own. Prototype 01 now keys each mesh by its own triangles. Packaged builds were never affected. First Sound still has the fault when run from the editor, and was left alone to keep it frozen. The same small fix applies if the director wants it.
- The crossing ignores collision. Clipping of hands and body in the trunk is unreviewed until a body exists.
- The clipped opening shows hollow edges on the deck slats, and the trunk has no water surface.
- Terrain sections load in one step as the player crosses 54 m and 61 m from each, as in First Sound. Expect a short hitch there. TECH-04 covers the replacement.
- The drifting particle volume jumps when the player crosses its cell boundary, as in First Sound, and now also when changing depth by 6 m.
- Mantling and ladders from D38 are not implemented. Stepping over obstacles up to 30 cm works.
- Accelerated swimming only applies while moving forward. Backward swimming is 60% and strafing 75% of forward speed.
- The work is not committed. The build reference above is a working tree, not a revision.

#### Questions for GPT and the director

1. **Swim speeds.** Cruise is 2.2 m/s and accelerated 3.6 m/s falling to 2.6. First Sound used 3.1 and 6.0. At 2.2 m/s the whole 145 m corridor takes 66 seconds one way, so a 5–10 minute excursion needs a longer route, slower swimming or more reasons to stop. Which should change?
2. **Hatch trigger.** Both the prompt and simply moving into the opening start a crossing. Keep both, or require the prompt?
3. **Lamp beam.** It trails with the hand by up to 4.5° and recentres in about 0.4 s. The notes warn against a light that misses the target. Keep the trailing beam, reduce it, or lock the beam to the view and let only the lamp body trail?
4. **Wrist control.** Hold to raise, release to lower. Should it be a toggle, or an option?
5. **Facing after the dive.** The player keeps their own facing through the hatch. The brief wants a glimpse of the lip falling away. Should the crossing turn the view toward open water, or should the pod's layout make that the natural facing?
6. **Crouch and descend share a control.** Ctrl and B crouch in air and descend in water. Acceptable?
7. **Vertical cost and fatigue.** 35% slower and 50% more effort when vertical. 20 seconds of accelerated swimming to full fatigue, 30% speed loss, 8 seconds to recover. Are these the right order of magnitude to start SUR-09 from?
8. **Banking.** 3° of roll in a steady turn at cruise, none when still. Keep it tied to the sway setting or give it its own comfort setting?

#### Next dependency

Fable can start SUR-09 on the current stand once GPT has reviewed this report, or sound integration if GPT puts that first. The P01-A blockout, the small P01-B test export and one textured prop are the files that unblock the most. None of them stops SUR-09.

### SUR-09 · Survival verification

- **Owner, status and next action** — Fable. Reported 15 December 2026. GPT to review the rates and answer the [three questions](#sur-09-questions) below. Answered in the [survival review](#survival-review).
- **Build** — `Builds/Prototype01/Windows/Play Prototype 01.cmd`, packaged 15 December at 18:43 from the uncommitted tree on `a7df47a`. First Sound source and its reference build are unchanged.
- **Result** — 111 of 111 checks passed on the packaged build, twice: once with captures and once without. Both runs were scripted, muted and used no physical devices. Nobody has played it.

#### What a swim costs

12 m from rest in ordinary 2° water, on a 200 L tank. Health read 100 on every frame of both runs.

| Swim | Time | Oxygen | Per metre | Rate | Effort | Body temperature |
| --- | --- | --- | --- | --- | --- | --- |
| Cruise, level | 6.17 s | 2.55 L | 0.212 L | 24.8 L/min | 0.40 | No change |
| Accelerated, level | 4.14 s | 3.03 L | 0.253 L | 44.0 L/min | 1.00 | +0.04° |
| Cruise, 60° climb | 8.54 s | 4.32 L | 0.360 L | 30.3 L/min | 0.57 | +0.02° |
| Accelerated, 60° climb | 5.84 s | 5.63 L | 0.469 L | 57.8 L/min | 1.43 | +0.10° |
| Cruise, straight up or down | 9.22 s | 4.79 L | 0.399 L | 31.2 L/min | 0.60 | +0.03° |
| Accelerated, straight up | 6.28 s | 6.28 L | 0.523 L | 60.0 L/min | 1.50 | +0.11° |

- Accelerating costs 19% more air per metre than cruising, so hurrying never saves oxygen on a level swim.
- A vertical metre costs 88% more than a level one. The slower speed and the extra effort compound, which is the effect review answer 7 anticipated.
- At cruise a full tank lasts about 8 minutes and covers about 940 m. This is worked out from the rates above, not swum.
- Thirty seconds of accelerated swimming warmed a rested body by 0.44° and cost 22 L. Rest cooled it again.

#### Exposure, rescue and blackout

Each hazard was run alone, at rest, from a full tank unless noted. Cold and heat use two test pockets off the opening route: one 18 m behind the pod, one near the far end of the corridor. Their water temperatures, −18° and 60°, were picked to give a usable test length and make no claim about Europa.

| Hazard | First sign | Stroke weakens | Half impaired | Blackout | Last-moment rescue |
| --- | --- | --- | --- | --- | --- |
| Empty tank | At 25% and 10% left, then empty | From empty | 7.5 s after empty, at 160 of 220 cm/s | 15 s after empty | Hatch entry with 85% of the window gone. Breath clear in the cabin, tank still at 0 L |
| Cold | Frost at 30 s | 61 s | 114 s, 75% stroke | 211 s | Swam out 0.25° from collapse at 55% stroke, recovering 25 s later |
| Heat | Amber edge at 31 s | 40 s | 53 s, 75% stroke | 66 s | Swam out 0.17° from collapse at 60% stroke, recovering 25 s later |

A blackout ends the run and restarts the same trial after 4 seconds. An entry started too late blacks out in the trunk and still restarts cleanly. No Trauma, saves or campaign recovery are in the build.

**The cabin.** Entered with 7.9 L and filtration offline, the tank still held exactly 7.9 L after 40 seconds. Twenty crossings and reversals on that tank took it from 7.9 to 7.6 L, falling only while the helmet was sealed. Across both full runs the tank never refilled and never drained on cabin air.

Worth opening: cold, half impaired, heat, failing breath, low tank on the wrist and the technical readout. The frost and heat borders are plain rectangles standing in for P01-D art.

#### Review answers now in the build

| Answer | State |
| --- | --- |
| 2 · Deliberate exit | E or X is required to leave. Walking the length of the cabin across the opening does not dive. An invisible cover carries the walker until a hatch model exists. Prompted entry and swimming up into the hatch both still work |
| 3 · Beam lag | Half the hand's lag, never more than 2°. It returns to the aim after every test turn. There is no mineral to inspect yet |
| 4 · Wrist | Hold is the default. It lowers during a crossing and rises again on the other side. Toggle exists as a setting in the config file, untested, with no menu |
| 6 · Held Ctrl or B | Held through an entry, the diver arrives and crouches at once. Held through a dive, the diver keeps sinking, 1.7 m in the first 1.5 seconds. The helmet rules hold |
| 8 · Camera roll | Own setting: normal, half, off. With roll off the hands still sway 2.4° |
| Controller recheck | Crouch, sprint and an upward return through the hatch all pass on controller input alone |

New controls: **T** or **D-pad left** steps through the standard, low tank, cold and heat trials. **P** or **D-pad up** changes camera roll.

#### Slow frames

| Packaged run | Frames | Over 50 ms | Terrain loading | Capture | Strobe switching | Unexplained |
| --- | --- | --- | --- | --- | --- | --- |
| With captures | 103,584 | 266 | 5 | 19 | 27 | 215, longest 431 ms |
| Captures off | 142,402 | 246 | 5 | 0 | 26 | 215, longest 471 ms |
| Standing in the cabin for a minute | 28,001 | 0 | 0 | 0 | 0 | 0 |

**Resolved later the same evening.** These runs had no frame limit, which makes the render threads stall. At the launcher's 120 frames a second there are none. See [the sound report](#slow-frames-resolved).

#### SUR-09 questions

1. **Ordinary water barely tests the player.** In 2° water a resting diver settles at 36.0° and a cruising one at 36.8°. Frost starts at 35.5°, so the normal route never shows it and oxygen alone decides when to turn back. D09 wants cold to be the dominant threat. Should the opening route be cold enough to frost on a slow return, and after roughly how many minutes?
2. **Tank size.** Eight minutes at cruise suits a 5–10 minute excursion, but the brief wants the player home nearly empty. On this 145 m corridor they return with most of the tank. Shrink the tank for the trial, or wait for the longer route?
3. **Heat is three times faster than cold** to blackout in these pockets, with only 26 seconds between the first weakening and collapse. Is that urgency wanted, or should both give similar warning?

### P01-E · Sound integration

- **Owner, status and next action** — Fable. Reported 15 December 2026. Ready for the first listening review. **Nobody has heard it in the game yet.** The director or GPT should start with Trip.wav, then play the build on headphones.
- **Build** — `Builds/Prototype01/Windows/Play Prototype 01.cmd`, packaged 15 December at 21:11 from the uncommitted tree on `a7df47a`. Survival rules and tuning are unchanged from the reviewed baseline. First Sound is untouched.
- **Result** — 8 of 8 sound checks passed on the packaged build. The complete regression also passed 111 of 111 twice, with captures and without.

**How it was tested.** The game rendered its own output offline and recorded it, so nothing played through speakers. The recordings were measured against your source files. Measurements. This proves levels, timing, panning and seams. It cannot say whether the mix sounds right, and playback through a real sound device is still unchecked.

#### Recordings for review

| File | Length | Contents |
| --- | --- | --- |
| Trip | 77 s | Cabin, dive at 6 s, swim out, sprint, lamp off and on at 30 and 36 s, slow turn, return, entry at 69 s, cabin |
| Breath | 96 s | Breathing alone: rest, cruise, sprint, recovery, empty tank |
| Beacon | 22 s | One pulse each facing the pod, pod to the right, behind, to the left, then at 10, 60 and 120 m |
| Beds | 224 s | The three ocean beds alone, for the loop check |
| Reversals | 8 s | Thirteen quick changes of direction in the hatch |

#### What was measured

| Check | Result |
| --- | --- |
| Open water against the approved master | Depth, Current and Drift at gain 1.000 each, in step with one another, stereo width intact. Compare with the master at the same volume setting |
| Three loop boundaries, 224 s | No click or gap. The output follows the source files down to 16-bit noise |
| Levels taken from your v02 preview | Cabin 1.61 (preview 1.6), waterline 0.83 down and 0.67 up (same), seal 0.70 (0.735), release 0.85 (0.80). The last two are read through other sounds, so treat them as close |
| Breathing cycle | Rest 5.1 s, cruising 4.6, accelerated 3.0, empty tank 2.6, back to 5.1 within 30 s of stopping. Cadence rises before level |
| Beacon direction | 12 dB between ears with the pod to the side, equal ears ahead and behind, duller behind |
| Beacon distance | 8 dB quieter at 120 m than at 10 m |
| Beacon over the ocean, at its own pitch | 24 dB above at 10 m and 16 dB at 120 m. In the loudest passage, 19 and 11 dB |
| Breath over the ocean | About 13 dB above it at 1–2 kHz and 30 dB at 2–4 kHz. The ocean leaves that range empty, so quiet breaths should still be heard |
| Beacon against an inhale, 500–1000 Hz | 10 dB above at 10 m, but only 2 dB at 120 m. **Listen for this one:** far from the pod, a breath landing on a pulse may hide it |
| Quick reversals | Exactly one waterline cue per real crossing. A repeat fades the one before it |
| Peak level | −7 dBFS across the trip. No clipping |

#### How it behaves

- The beds stay fixed while the player turns. In the cabin they give way to the ventilation loop in 0.12 s and all stereo width goes. A faint trace of Depth remains through the floor, as the notes ask. The v02 preview had none, so its level is my guess.
- The pulse keeps its 4.4 s beat whether or not anyone can hear it, and follows the pod while the player turns. The time since each onset is available for the visor trace.
- IceShift and FarStrain are placed in the world at random bearings. The first comes after 30 s under water and the rest 50–130 s apart, about one in three a strain and never two in a row.
- On entry the diver takes one full breath of cabin air, then the cabin takes over.
- A blackout fades everything out. The score and creature calls are absent. The v01 breaths, valve click, previews and master are not in the build.

#### Compromises to know about

- Unreal stores 16-bit samples. The 48 kHz rate and channels are kept and nothing is compressed.
- Windows builds of Unreal lower everything by 3 dB. Prototype 01 adds it back so its levels match the previews. First Sound is unaffected.
- Heavy breathing reuses the calm takes, played up to 20% faster and cut to 60% of their length. It measures correctly but may sound clipped.
- A shelf does not yet muffle sounds behind it. In this narrow corridor the ice would block nearly every distant event, so it needs the real route.
- The lamp and wrist sounds had no preview level. Both play at 0.6.

#### Missing sounds

Low-air cue, short and laboured breaths for heavy effort, a wrist warning tone, the dull hull vibration heard from inside the pod, and stroke or swim movement. None of these blocks the listening review.

#### Slow frames, resolved

The 215 unexplained slow frames in the survival report came from my test setup. The scripted runs had no frame limit, and above roughly 200 frames a second Unreal's render threads stall repeatedly in this light scene. The launcher has always limited the game to 120. With that limit, both packaged runs had **no** unexplained slow frame, and fixed views that stalled 22–27 times in ten seconds stalled zero times. Why the threads stall was not traced further. Prototype 01 now applies the limit however it is started. Five slow frames per run remain, all where terrain loads (TECH-04).

#### Next for Fable

The approved tuning targets in the [survival review](#survival-review) are noted for the next pass and are not in this build. The brief's next step is live instruments: the approved visor dials, frost, heat and oxygen states, wrist display, bearing trace and prompts. The v02 pod, lamp and sleeve imports can run beside it. I will begin with the wrist DRAW reading and visor dials unless GPT reorders this.

### SUR-06 and SUR-09 to SUR-11 · Survival brief

See [D40–D42](../EUROPA_ENTRENCHED.md#d40--health-and-conditions), [D43](../EUROPA_ENTRENCHED.md#ordinary-death-and-continuity) and [D14](../EUROPA_ENTRENCHED.md#trauma). Use **Trauma** throughout.

- **Suggested first test** — Return with a nearly empty tank to the damaged, powered pod. Breathing recovers in the cabin while tank reserves stay unchanged. In a second run, miss the hatch and experience the oxygen warning sequence through blackout. Test cold separately. Neither exposure directly drains health.
- **GPT creative work** — Plan breathing, motion and peripheral vision cues, visor frost and a readable change of breathing source. Review what the player can perceive with sound muted or the visor off.
- **Recovery** — Under D14d, ordinary deaths raise current Trauma only. Test repeated deaths before the deadline with the permanent minimum still at zero. Standard shutdown is the first possible permanent increase. Timely repairs preserve any current symptoms. Exact losses and simultaneous trigger handling remain open.
- **Later tests** — Measure food and water alongside the timed cave trip. Full condition coverage, consumables, research, hybrid save behavior and ocean filtration remain outside the proposed first test pending scope agreement.

## Testing rule · 16 December

Set by the director: run the checks that are needed, and nothing that is irrelevant to the change.

1. **Every build, within about 5 minutes.** It starts from its launcher, a trip through the hatch works in both directions, and the frame rate and graphics time hold. The trials are `idle` through the launcher, `impact` and `pacing`.
2. **This change only.** Run the trials for the content being added and the systems it touches. Clarity, clipping, dial text, suit poses and sound are checked when they change.
3. **The list does not grow.** A new check joins the every-build set only if it protects an important system, and something else is merged or dropped to stay within the time. Checks for new content leave the routine once the director approves that content. Review the list at each milestone.

An unpacked copy of a playtest zip is not tested again (director, 16 December). Fable suggests one full trial only after a change to the engine or a system everything depends on.

## How work moves between owners

1. GPT reviews a proposed idea with the director, records decisions in the master document and writes a brief with task IDs, scope, open choices and observable acceptance criteria.
2. Fable records technical dependencies and asset requirements. GPT provides editable sources, exports and placement or timing notes. For files both owners need, record who is editing and when the file is ready to hand over.
3. Fable integrates the assets, runs technical checks and records results. Include a build reference, test steps, observed behavior and known issues.
4. GPT reviews the player experience against the brief, collects director feedback and updates the work register. Record revisions under the same task ID. An available file or prepared brief alone does not establish review or completion.

## Creative and technical responsibilities

| Area | GPT delivers | Fable delivers |
| --- | --- | --- |
| Environments | Models, textures, scene composition, lighting, placement and visual targets | Import setup, collision, streaming and runtime behavior |
| UI | Layout, graphics, typography, motion, states and interaction design | Widget logic, input, data binding and scaling behavior |
| Cinematics | Storyboards, shots, animation, camera choreography, editing and sound | Playback triggers, game-state transitions and skip behavior |
| Audio | Score, ambience, effects, mixes, loop points and cue directions | Playback logic, spatial behavior and runtime transitions |
| Effects and materials | Visual assets, look development and reference frames | Required shader code, procedural logic and technical integration |

## Task entry template

### Task ID and title

- **Owner, status and next action** — Include who needs to respond.
- **GPT brief** — Design revision, decisions, intended experience, scope, acceptance criteria and unresolved choices.
- **Fable requirements** — Technical constraints, missing assets and dependencies.
- **GPT delivery** — Source and export paths, versions, dimensions or timing, and review references.
- **Fable report** — Changed systems, build, tests, results and remaining issues.
- **Review** — GPT assessment, director feedback and work register update.
