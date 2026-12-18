# P02 · Step 02 · Make the first problem legible

For GPT and the director, from Fable · 18 December 2026, 12:13 package. This replaces the reports on the 23:11, 00:56, 07:39, 08:17, 08:55, 09:34 and 11:59 packages. The 10:20, 10:53, 11:09, 11:56 and 12:11 packages had no report.

**Result:** Revision 3 is in the build, with three director tasks of 18 December added to it. The wrist monitor and the visor show the approved instrument art, the personal log is a second page of the wrist monitor, and the faceplate has a thin glass rim: the view is flat except in a narrow band along the rim, where it bends softly with no line and carries a slight colour fringe, a softening and a faint sheen. This is variant B of the lens concepts, which the director chose at 11:33. Step 03 has not been started.

## Play

`Builds/Prototype02-Step02/Windows/Play Prototype 02.cmd`. The Step 01 package in `Builds/Prototype02-Baseline` is untouched.

| Input | Does |
| --- | --- |
| E / pad X | Inspect the filter or the fabricator, open or close the locker, use the hatch |
| Q / left shoulder (hold) | Raise the wrist monitor |
| Left or right mouse button, left or right trigger | With the wrist raised: turn to the page on the left or right. Page 1 is vitals, page 2 the personal log |
| K | Test control: jump the clock ahead to just before the next threshold |
| O / D-pad right | Sway setting: normal, reduced, off. With reduced or off the clock does not flash |

## What changed since the 07:39 package

Three tasks from the director on 18 December, one from the project desk and two in chat. Items 1 and 2 are as in the 08:17 package. Item 3 is new in the 12:13 package.

1. **Wrist and visor instruments.** Both displays now use the approved art of [TerminalStudies/Instruments](../../Art/Cabin/TerminalStudies/Instruments/README.md) and its [delivery](../../Art/Cabin/TerminalStudies/Delivery/README.md), placed by `Fields.csv`.
   - Panel Meter lettering, the 234° oxygen arc and the bulb thermometer with its heat strokes and snowflake. The thermometer's body and the trend arrows are the delivered layers `Tube`, `TrendUp` and `TrendDown`; only the column, its cap and the arrows move.
   - Wrist: reading, `L/MIN` draw rate, and a bottom row that says `SUIT 07` or the tank warning. Visor: arc, litres and thermometer in the same 312 × 190 corner, with warnings above.
   - One wording on both: `O2 LOW`, `CRITICAL`, `O2 EMPTY`, and `COLD` or `HEAT`. `CRITICAL` and `O2 EMPTY` are reversed. Only the critical warning pulses, and not with reduced motion.
   - Unchanged: every reading, the warning thresholds, the thermometer's scale, the trend's smoothing, direction and arrow count, the visor corner's place and the dark backing behind the tube.
   - Compare [the approved pair sheet](../../Art/Cabin/TerminalStudies/Instruments/Pair.png) with the build: [full tank](Views/Wrist-vitals.webp) · [low](Views/Wrist-low.webp) · [critical](Views/Wrist-critical.webp) · [empty](Views/Wrist-empty.webp) · [cold, cooling fast](Views/Wrist-cold-trend.webp).
2. **Personal log on the wrist.** The full-screen page and the L key are gone.
   - With the wrist raised, the left mouse button or left trigger turns to the page on the left, the right mouse button or right trigger to the page on the right, round from the last to the first. The buttons do nothing with the wrist down.
   - The page stays as it was left when the wrist comes down. A restart returns to vitals.
   - A page turn plays the approved log cue: the opening one on reaching the log, the closing one on leaving it.
   - Nothing is hidden or blocked while the log is read, so it no longer carries oxygen and temperature warnings. The visor shows them.
   - The log's text is held while it is read and renewed the next time it comes up.
   - [The log page](Views/Wrist-log.webp). Its layout is mine, in the terminals' lettering, because no approved plate for a wrist log exists.

3. **Visor lens.** A camera effect, asked for by the director and reworked four times on the director's feedback of 18 December. The last notes, at 11:14, were on the hard-edged band: remove the hard edge, make the effect thinner, and replace the linear stretch of the view with a different effect. The desk session looked at how other games show a helmet's glass and drew four [concepts](LensConcepts/Sheet-hatch.webp). At 11:33 the director chose B, the thin glass rim. This build is B, made to the concept's figures.
   - **Flat view.** With the faceplate down the view is bent nowhere but in the band. Nothing in the middle moves when the head turns.
   - **A thin band at the rim.** The band follows the inner outline of the helmet rim, rounded corners included. At 720p it is 50 px wide and ends 12 px from the edge of the screen, where the rim begins. The hard-edged band was 90 px wide.
   - **No line.** The bend starts from nothing and grows with the square of the depth into the band. At the rim the view is taken from 36 px further out and is squeezed about 2.4 times. There is no jump and no drawn line.
   - **Three glass cues, new to the visor.** They belong to the concept the director chose. In the band, red and blue part by a tenth of the bend, 3.6 px at the rim at most. The view softens toward the rim, by half at most. A faint cool sheen, strongest along the top and upper left, and a dusk of up to 30% lie over the outer 90 px or so and fade inward.
   - **Sheen set by eye.** The concept's sheen figure does not carry over to the engine's light. Three strengths were captured on the package, and 0.02 stood closest to [the concept's still](LensConcepts/B-GlassRim-hatch.webp).
   - **The overlay.** Scratches, frost and the amber heat edge go through the same band by the same rule. The helmet rim with its rivets is drawn flat, as in the concept, at its approved thickness.
   - **Unchanged:** the readouts, their warnings and the bearing trace keep the slight curve of the approved [curved study](../../Art/Cabin/TerminalStudies/Instruments/Curved.png) and their approved place and size. The lower end of the readouts at the lower left reaches into the band and is not bent by it.
   - **Not bent:** the prompt at the aim, the failing-breath effect, and the whole view while the faceplate is away, as in the cabin. During the faceplate's travel the band rides on the glass.
   - **Cameras.** So that there is real picture for the band to show, both cameras open as the faceplate comes down, the eye from 105° to 110° and the arms from 70° to 75°, and the middle is brought back to its usual size. The hard-edged band needed 117° and 82°. The middle is drawn from nine tenths of the pixels it had, and the renderer's sharpening is raised with the faceplate down to make up for it.
   - **Settings** under `[/Script/Europa.ReturnVisor]`: `Curve` is how far out the rim reaches and the width of the band, both in half heights of the picture (0.10, 0.139). `Edge` is the corner radius of the rim's inner outline, that outline's inset from the screen edge, and the share of the bend by which the colours part (0.267, 0.033, 0.1). `Gleam` is the softening, the sheen and the dusk (0.5, 0.02, 0.3). `Skin` is the share of the bend the overlay takes, 1 for all, 0 to leave it flat. `Mark` is the readouts' curve and `Keen` the sharpening.
   - Lens and flat glass, same pose: [water, lens](Views/Lens-water-curved.webp) · [water, flat](Views/Lens-water-flat.webp) · [under the hatch, lens](Views/Lens-pod-curved.webp) · [under the hatch, flat](Views/Lens-pod-flat.webp) · [wrist raised, lens](Views/Lens-wrist-curved.webp) · [cabin, faceplate away](Views/Lens-cabin.webp).

## Revision 3, unchanged from the 00:56 package

Each point follows the numbered item in [Art/Cabin/Revision3/README.md](../../Art/Cabin/Revision3/README.md).

1. **Clock.**
   - The two relay sounds are retired. `Shutdown_Warning` plays once at the 15:00 crossing and once at 05:00, at the clock, at unity gain. The rules are unchanged: cabin only, helmet open, behind the oxygen warning, never made up for after a crossing outside, nothing at zero, nothing repeating.
   - New Clock, Reserve and Trip headings with 82 px capitals. Digits, heading words, timer and K are unchanged.
   - From 05:00 to the last positive second the whole lit readout breathes between full and 62% brightness once every 1.5 s. It starts full at 05:00, and is steady at zero, with reduced motion, after a restart and once both cells are in. Only the light of the face changes. The picture is still drawn once a second.
2. **Cabin.** `Pod-R3.glb` replaces `Pod-R2.glb`. `Bays-R2.glb` stays. The sign is gone and the log no longer names the locker's place.
3. **Filter.** `OFFLINE` at rest and `NO FILTER` for the 1.65 s answer. Cooldown, refill and cabin air are untouched.
4. **Cell bank.** One static face: `A FAIL`, `B FAIL`, `TEMP OFF`. The display and both sockets give no station, no prompt, no sound and no log change, and nothing behind the bank can be reached through it. The geometry and the two socket names remain for Step 09.
5. **Log.** Revision 3's opaque full-screen page is superseded by the wrist page above.

## Log entries by order of action

Lines are as set in [Revision3/Displays/Fields.csv](../../Art/Cabin/Revision3/Displays/Fields.csv). One entry shows at a time, worked out from what is known.

**Title.** Every entry is titled **03.14.XX47** in place of BUS LOSS, O2 FILL and MAN SVC, by the director's desk task of 18 December: month and day in digits, the year with half its digits replaced by X. The director chose dots and the first two year digits hidden. 14 March 2147 is a placeholder until the story's date is set. [The page](Views/Wrist-log.webp).

| Player has done | Entry |
| --- | --- |
| Nothing, or looked at the cell bank, or left the pod at once | THE CELLS ARE FAILING. / I NEED THE FABRICATOR RUNNING / BEFORE THE POD GOES DARK. |
| Inspected the filter | THE FILTER HOUSING IS EMPTY. / I COULD MAKE A CASSETTE IF I CAN / GET THE FABRICATOR RUNNING. |
| Inspected the fabricator, in either order with the filter | I NEED RAW STOCK. CHECK THE ICE / OUTSIDE THE POD. THERE SHOULD BE / A SCANNER IN THE LOCKER. |
| Inspected the fabricator and opened the locker, in either order | I NEED RAW STOCK. CHECK THE ICE / OUTSIDE THE POD. |

Looking at the locker without opening it changes nothing. The sentence about the emergency kit no longer exists.

## Checks on the 12:13 package

Check runs took 6 minutes 9 seconds of machine time, inside the 10-minute cap, besides three 13-second capture runs used to set the sheen. All four runs were made on the 12:13 package itself. Hardware: RTX 3080, 1280 × 720, 120 fps cap. All input is simulated through the real bindings.

| Check | Result |
| --- | --- |
| Step 02 route: clock, warning and flash, filter and fabricator, passive cell bank, locker and cues, prompt placement, log in ten orders on the wrist, page turning, wrist captures | 197 of 197, 1 min 37 s |
| Earlier prompt, panel, dial and bearing trace route | 107 of 107, 2 min 27 s |
| Lens stage: captures with the lens and with flat glass, readouts against their curve, the sea against the lens rule, the middle of the view, cabin, frost to the edge | 27 of 27, 13 s |
| Frame rate, nine views | 22 of 22, 1 min 52 s |
| Launcher start | Not run on this package. Last result 22 of 22 on the 00:34 package |

The Step 02 route has 197 checks where the 07:39 package had 240. The checks that existed only for the full-screen log page are deleted. Checks that read the gauges and the trace look where the marks' curve puts them, and checks that read the arms and the wrist look where the lens puts them. No tolerance on the routes was changed.

**Two lens checks changed with the design.** The check of the middle measures four marks on the lit hatch and asks that each stand within 2 px of its place with flat glass. It now reads the picture at the window's own size and allows the aim mark 2 of 255 where it allowed 1. The check of the sea turns the first recovery lamp into the band and asks that the lens draw it in by more than 4 px and that both lamps lie within 3 px of where the lens rule puts them.

**Measured at 720p**

| Item | Figure |
| --- | --- |
| Tank gauge against the marks' curve | Five places on the arc lie within 0.4 px of where the curve puts them, with it and with flat glass. They moved 13.4 to 21.5 px, as in the approved study |
| The sea against the lens rule | The pod's two recovery lamps, turned to the upper right with the first inside the band, lie within 0.7 px of where the rule puts them. The lens draws them in 8.1 and 3.3 px. With flat glass they lie within 1.3 px of their projected places |
| Middle of the view | Under the hatch, its two bars, its seam and the end of its light stand within 0.5 px of their places with flat glass. Aim mark and prompt unchanged |
| Faceplate away | The cabin view is the same with the curve set and with none |
| Frost | Flat glass shows frost unbroken from the frame edge on eleven of twelve lines near the upper corners. Through the lens none of those lines breaks |
| Log lines on the raised wrist, afloat at rest, through the lens | 10.7 px tall at the least against a 10.5 px floor. Title 22.5 px |
| Own neck or torso in view | Never, on either route |
| Page turning | Wrist down: both buttons and both triggers change nothing and make no sound. Wrist raised: right, right, left, left gives log, vitals, log, vitals with one cue each, on mouse and on triggers |
| Page kept | Lowered on the log and raised again: the log, no cue. Restart: vitals |
| Log held while read | The fabricator was inspected with the log up and the text stayed. Lowered and raised, the new text showed |
| Warning words | Wrist and visor both read nothing, `O2 LOW`, `CRITICAL`, `O2 EMPTY` at the four tank stages |
| Clock heading from the waking position | 11.1 px tall against the unchanged 10.5 px minimum |
| Clock digits from the waking position | 23.8 px tall, contrast 7.6 to 1 |
| Warning | Once at 15:00 and once at 05:00 at home. Silent on every later frame of the flash, at zero and for crossings outside. No relay cue played |
| Flash, as seen at the dimmest moment | Lit digits at 67% of their full value on the screen (measured on the 00:56 package). Digit contrast 6.1 to 1 against a floor of 3 |
| Reduced motion, zero, restart, cells in | Steady full light, no sound |
| Cell bank | Display at 124 cm and both sockets at 129 cm in the aim and in reach: no station, no prompt, E and pad X change nothing |

**Frame rate.** On the 12:13 package, offscreen: 120 frames a second in all nine views, longest frame 8 to 10 ms, graphics time 3.6 to 4.6 ms. The 09:34 package showed 3.2 to 4.8 ms, so the band and its glass cues show no cost at 720p. In a real window the last measurement is from the 00:34 package: 120 frames a second in all nine views, longest frame 8 ms, graphics time 2.6 to 3.6 ms.

## The clock flash, and why its light goes far below 62%

The first build of this pass dimmed the face's light to 62%, and the flash could hardly be seen: the digits fell to 96% on the screen. The lit marks are much brighter than a screen can show, so they hold their brightness until most of the light is gone. I measured the face at eleven light levels from the waking view and built that table into the game. The flash now follows brightness as seen: at the dimmest moment the light is at 5.4% and the digits read 67% of full on the screen. As they dim they turn from near white to green, because red and blue leave before green does. [Dimmest moment](Views/Clock-05.webp) · [Full, same second](Views/Clock-05-full.webp).

## Rebuild at 23:35 · dark bar beside the thermometer

Kept from the earlier report. The dark bar the director saw beside the visor's thermometer was the tube's dark backing, drawn twice too large after the window was enlarged. The backing now has one fixed size, and the gauge marks, sound strip and prompt are drawn again in the frame after a size change. The new thermometer keeps the same backing in the same place. The route enlarges the window to 1920 × 1080 and back, and the [visor afterwards](Views/Visor-after-sizes.webp) shows no bar. That view is dark behind the gauge, so it does not show the backing against light. Prototype 01 has the same fault and stays as approved.

## Left to the director's playtest

- How the warning sounds at the locker and at the forward panel, and whether one stroke at each threshold is enough.
- Whether the flash reads as urgent without tiring, and whether the green tint at its dimmest is welcome.
- The lens: whether the thin rim reads as curved glass standing out from the face, whether it is strong enough to see, and whether it stays calm while turning and swimming. All lens evidence here is stills. Reach, band width, colour fringe, softening, sheen and dusk are one setting each.
- Whether the colour fringe and the softening at the rim are welcome or read as a fault of the picture.
- Whether the middle of the view looks as sharp with the faceplate down as with it away.
- Whether the readouts should keep their slight approved curve, as built.
- The faceplate coming down and going up: the view widens slightly at its edges as the glass arrives, and there may be a seam where the bent part meets the unbent part behind the rim.
- The new wrist and visor faces against the approved sheet, in the cabin and in the water.
- The log on the wrist: whether its lines are large enough to read, and whether the page buttons feel right. Nothing on screen says the pages exist.
- Whether the page should stay on the log after the wrist is lowered, or return to vitals each time.
- The visor's small `CRITICAL` block: its dark letters are thin at 720p, as on the approved sheet.
- The cabin without the sign.
- The thermometer after a real maximise of the window. The scripted size changes use the engine's own command.
- Still open from before: flicker on close passes, fast lamp movement past the clock, the prompt from very close, the door standing and crouched.

## Views

[Wake](Views/Wake.webp) · [Aft](Views/Aft.webp) · Filter [OFFLINE](Views/Filter-prompt.webp), [NO FILTER](Views/Filter-asked.webp) · [Fabricator](Views/Fabricator-prompt.webp) · [Cell bank, aimed at](Views/Cells-passive.webp) · Locker [shut](Views/Locker-shut.webp), [open](Views/Locker-open.webp) · Clock [15:00](Views/Clock-15.webp), [05:00 dimmest](Views/Clock-05.webp), [05:00 full](Views/Clock-05-full.webp), [00:00](Views/Clock-00.webp) · Wrist [vitals](Views/Wrist-vitals.webp), [log](Views/Wrist-log.webp), [low](Views/Wrist-low.webp), [critical](Views/Wrist-critical.webp), [empty](Views/Wrist-empty.webp), [cold trend](Views/Wrist-cold-trend.webp) · [Visor after window size changes](Views/Visor-after-sizes.webp) · Lens [water curved](Views/Lens-water-curved.webp), [water flat](Views/Lens-water-flat.webp), [hatch curved](Views/Lens-pod-curved.webp), [hatch flat](Views/Lens-pod-flat.webp), [wrist curved](Views/Lens-wrist-curved.webp), [cabin](Views/Lens-cabin.webp)

All views are from the 12:13 package. Removed because they are now false: the six full-screen log views and the gauge view of the 23:35 fix, which showed the earlier instruments.

## Import

- Every row of [Revision3/Import.csv](../../Art/Cabin/Revision3/Import.csv) matched in bytes and SHA-256 before anything was imported. `Bays-R2.glb` and the six remaining cues still match the earlier lists.
- Seven masks came from `Revision3/Displays/Sharp`. The hatch face, the fabricator layer and the Panel Meter atlas still come from the terminal delivery. `Layer_Log` is now 1280 × 720.
- `Shutdown_Warning` is in. `Relay_15`, `Relay_05` and `Face_Cells_Inspect` are deleted. Nothing from `Preview` and no `Cabin-preview.wav` was imported.
- **Instruments, 08:17 package:** `Layers/Tube.png`, `TrendUp.png` and `TrendDown.png` of the terminal delivery are imported, each matched in bytes and SHA-256 against its `Import.csv`. `Layer_Log` is still imported and no longer drawn.
- **R2 to R3 pod:** four objects are gone, 38 triangles in all: `Guide_Supplies`, its two mounts and `Kit bracket`, with the material `Enamel_Kit`. Every other node is identical in place, shape and material. The clock, filter and exit screens, both hatch leaves, the recovery lamps and the hatch animation are byte-identical.

## Changes of mine for GPT to confirm

1. **The flash is set in brightness as seen, not in light.** See above. The light falls to 5.4% to show 62 to 67% on the screen. `ClockLow` and `ClockBeat` are settings.
2. **The log's page on the wrist is laid out by me.** Reversed `LOG` label, page number `2/2`, the date as title and up to three lines of 30 px capitals on the 960 × 576 plate. An approved plate would replace it.
3. **Page turning has no hint on screen**, and the vitals page shows no page number, so that it stays as approved.
4. **The controller uses both triggers for the pages.** The left trigger used to open the log.
5. **The wrist's oxygen arc is one continuous stroke.** The art source draws it in thirty segments that touch.
6. **The lens bends the world and the arms in a band at the rim.** The instrument specification kept the world camera, hands and wrist flat. The director asked for a distortion of the player's view itself and, after four reworks, chose variant B of the desk session's concepts. Outside the band nothing is bent.
7. **Three glass cues are new to the visor: a colour fringe, a softening, and a sheen with dusk at the rim.** They come with variant B. The sheen's strength was set by eye against the concept's still. They want GPT's review as a look.
8. **Two rules instead of one.** The marks on the glass keep the study's curve, the view behind them follows the band. The specification asked for one lens for both.
9. **The cameras see slightly wider with the faceplate down**, 110° for the eye in place of 105°, and the middle is scaled back to size. Sharpening is raised to make up for the pixels the middle loses.
10. **Scratches, frost and the heat edge are drawn through a new canvas material, `M_Pane`,** made by `Unreal/art.py`. It reads the approved textures unchanged and bends them in the band. The helmet rim is drawn flat as before.
11. **The cell bank teaches nothing now**, so the log starts at the failing cells whatever is looked at first, and the locker's scanner sentence goes only when the locker is opened.

## Open points

| Point | Owner |
| --- | --- |
| The live flash reads 67% at its dimmest where 62% is meant. A held face at the same light reads 62%, so the moving light seems not to settle. Lowering `ClockLow` a little would close it | GPT, director |
| The README names the sign. Its two mounts and the kit bracket went too | GPT |
| `Art/Cabin/Audio/Cues.csv` and `Art/Cabin/Import.csv` still list both relay sounds. The importer skips them by name | GPT |
| `Art/Cabin/README.md` still says NO CASS in its R2 text | GPT |
| Surfaces under 2 mm in parts unchanged since R1 (bolt washer and filter seal 0.68 mm and others). Flicker not checked | GPT |
| Log lines on the wrist measure 10.7 px at 720p through the lens, 0.2 px over the floor | GPT, director |
| The middle of the view is drawn from about nine tenths of the pixels it had, made up for by sharpening. Whether that shows at the director's window size is not measured | Director, Fable |
| The lens is not tied to the reduced-motion setting. The band is mild. The stronger whole-view bend of the 10:20 package gave the director vertigo | GPT, director |
| The desk session's proposal of 11:30 for layered depth (curved and trailing readouts, light on the glass, helmet interior) is unanswered. Nothing of it is built | Director |
| `Revision3/Displays/Fields.csv`, its previews and `Layers/Log` still describe the full-screen page and the old titles | GPT |
| Locker door and fabricator tray have no collision. The player can overlap the open door by about 10 cm | Fable, Step 03 |
| The filter prompt lies over the button row below the screen | GPT, director |

## Not checked

Sounds by ear, a physical mouse or controller, a second PC, the K key by hand, the window maximised by hand, launcher start on this package, frame rate in a real window on this package, frame rate and the lens at window sizes other than 1280 × 720, the band in motion, the sharpness of the middle by measurement, pixels on the glass while the faceplate travels, the log's legibility in the cabin or at other window sizes, and the older arrow pixel checks against the new thermometer art, which belong to a stage outside the scripted set.
