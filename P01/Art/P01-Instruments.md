# P01-D · Instruments and motion

[Approved visor](Visor-P01-v01.png) · [Approved wrist concept](Wrist-P01-v01.png) · [Playable brief](../PROTOTYPE_01.md)

## Step 4 · Body temperature

[Four states](Instruments/Thermometer-review.svg) · [Layered neutral master](Instruments/Dials/Thermometer.svg) · [Trend chevron](Instruments/Dials/ThermalTrend.svg)

Use the same numberless vertical thermometer on both displays in the existing temperature square. This supersedes the circular thermal face and needle in earlier studies. Retain the originals for P02 comparison. The preview captions are review labels only.

In the 100 × 100 master, draw the face once. The column spans x 47–53 from y 89 to the current cap. Keep the bright cap inside the tube at the same width as the fill. Map the existing cold collapse, cold warning, neutral, heat warning and heat collapse readings to y 81, 66.5, 45, 23.5 and 9 respectively. These are invisible anchors for continuous interpolation. Keep the bulb filled. Use the static neutral example only as a layer guide.

Center the arrow group at (27, 50) on the left, midway between the heat waves and snowflake. Its position stays constant at every fill level. Point up when warming, mirror vertically around the center when cooling and hide when steady. Omit all scale marks. Keep the existing CRT pass and draw above frost.

**Final build · 17 December.** Repeat the chevron once, twice or three times according to rate. The second appears at 1 degree per minute and the third at 2. Light travels toward the tip every 3, 2.2 or 1.5 seconds respectively. Reduced and disabled sway use steady illumination. Align the visor gauge with the oxygen dial and scale the wrist instrument to 80%. [Packaged views and timing](../HANDOFF.md#temperature-arrows-and-gauge-position--fable-report).

## P01 reserve warnings · 16 December

[Compare the six display states](P01-Impact/Review.html#oxygen). Use the tank fraction before rounding the volume. The examples use a 200 L tank.

| Reserve | Visor | Wrist | Motion |
| --- | --- | --- | --- |
| Above 10% through 25% | LOW O₂ | LOW RESERVE | Steady |
| Above zero through 10% | CRITICAL | CRITICAL | Warning only, 1.6 s cycle from full to 62% and back. Steady with reduced motion. |
| Empty | O₂ EMPTY | O₂ EMPTY | Steady, 000 L with wrist DRAW 0.0 L/min |

Keep the dial and digits steady throughout. A depleted tank in breathable air does not indicate suffocation. Keep the visor hidden when open. Filter status belongs on the pod. Health, food and water remain omitted from the trial until functional.

## Visor layout study

**Prototype type sample.** [IBM Plex Mono Medium](Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf) from [Google Fonts](https://github.com/google/fonts/tree/main/ofl/ibmplexmono). Preserve the [SIL Open Font License and copyright notice](Fonts/IBM-Plex-Mono/OFL.txt) alongside any distributed copy. Test the sequences 100 L, 099 L and 008 L in the same field at 720p. Keep the unit still as the reading changes. Verify that O and 0 are distinguishable and that the oxygen label renders correctly.

Reference centers are percentages of the 16:9 image measured from the upper left. Treat these as starting positions for playtesting. Check clearance against glass edges, frost and the raised lamp at 720p and 1080p.

| Instrument | Center X / Y | Behavior |
| --- | --- | --- |
| Acoustic trace | 50 / 4 | Center peak when facing home. Preserve the same timing as the audible pulse. |
| Tank | 10 / 90 | Largest arc. Remaining volume in fixed-width digits. |
| Temperature | 19 / 91 | Continuous vertical thermometer, no digits. See Step 4 above. |
| Health, food, water | 76, 84, 92 / 91 | Matched small arcs, one icon and value each. Fixed readings appear in artwork only. |

Keep the middle clear until a target is in reach. Use one green phosphor family on every monitor, projected dial, trace and prompt. Main marks use #65F477, dividers #328B42 and urgent readings #94FF9F. Pair warnings with text and a symbol.

At 320 × 192, retain a sharp core over two soft copies of all luminous marks with blur radii of approximately 1.15 and 3.7 pixels. Composite the combined halo at 70% opacity behind the full-strength marks. Darken one row in three by about half. Keep the raster fixed to the display. Scale to the final visible size and fade the lines before they shimmer at distance. Apply the effect once to display emissions. Preserve normal lighting on the housing, glass reflections and external scene. Check 024, 0.0 and 12.0 at 720p.

## Vital dials

**Visual treatment approved · 15 December 2026.** The five dials and warning layout are ready for integration tests. Frost artwork remains open.

[Compare a normal swim and a cold return](Instruments/Visor-review.html). The layout uses a 1280 × 720 reference frame. Oxygen drops from 184 L to 024 L across the two samples. Health, food and water stay at 100, 082 and 076 to match the wrist. The sample arcs and warnings establish no balance values.

The [transparent SVG layers](Instruments/Dials/) have common pivots. Align each face and its fill at the center of the 100 × 100 view box. Start the fill at the lower left and reveal it clockwise through 240° in proportion to the remaining fraction. Rotate the temperature needle around (50, 50) continuously with neutral straight up. Keep the thermometer upright. The icons use a 24 × 24 view box. Supply digits and localized warnings separately. Keep DRAW on the wrist only.

## Visor frost

**Approved artwork.** Fade in [first frost](Instruments/Frost-Rime.svg) at the cold warning. Retain that pattern and fade [additional crystals](Instruments/Frost-Spread.svg) over it as cold worsens. Reverse the sequence during recovery. Both layers are transparent 2560 × 1440 SVG sources with a 1280 × 720 view box. Preserve the grain and displacement when rasterizing. Place both beneath instruments. Remove them with the helmet.

The [comparison](Instruments/Visor-review.html) holds the readings steady across the two frost states to isolate visibility. Verify on dark water and lit ice in Unreal, especially the split rear signal, left warning icons and controller prompt. No exposure thresholds are specified by this artwork.

## Heat and failing breath

**Approved visual states.** [Compare views 04–08](Instruments/Visor-review.html). Each pair uses transparent 2560 × 1440 sources with the same placement as frost. Blend each second layer over the first. Keep live readings independent.

- **Heat.** Introduce the [amber edge](Instruments/Heat-Edge.svg) with the HEAT warning and a hot needle. Layer in the [haze and heat waves](Instruments/Heat-Rise.svg) as impairment increases. Check the marks against warm vent lighting with sound muted.
- **Oxygen.** Low reserve alone leaves vision clear. When the diver runs out of breathable air, introduce [peripheral dimming](Instruments/Breath-Peripheral.svg), then [narrow the visible area](Instruments/Breath-Narrow.svg) as collapse approaches. Keep the pod trace and hatch action visible through the rescue window. At blackout, fade the entire view including the instruments.
- **Recovery.** Clear the breath effects when breathing resumes. A diver in breathable cabin air with an empty tank should see normally. Check this case during rapid reversals.

## Hatch runoff

**Director decision · P01 impact pass.** Reserve [the draining sheet](P01-Impact/Water/Exit.webp) for emergence. On submersion [rising bubbles](P01-Impact/Water/Plunge.webp) cover the entire visor to conceal the hatch transit. The two effects never overlap, including on rapid reversals. See [the current delivery](../HANDOFF.md#hatch-impact-delivery) for timing and outstanding work.

**Proposed timing study** · [Play at normal or quarter speed](Instruments/Hatch-review.html). The 0.45 s preview uses the duration of helmet opening as a reference. In the game, start at the upward waterline crossing. Keep the existing 30 cm clearance before helmet opening. Water and helmet movement have separate timing.

**[Revised exit study](P01-Impact/Water/Drain.html).** Over the first 104 ms, patches of water spread from fixed points across the glass and join into a continuous film. A noise mask shapes those patches. Frames 04–05 cover the glass. The upper edge then recedes downward, leaving narrow streams and beads behind. By frame 19 the broad sheet has cleared. This supersedes both the incoming edge in v03 and the uniform opacity fade.

**Handoff.** The [v03 folder](Instruments/Runoff-v03/) contains editable Sheet SVGs, transparent Sheet PNGs and Frame previews with the cabin baked in. Only the previews include simulated refraction. Use the sheet outline to confine live distortion to wet glass. The thin lip catches warm cabin reflections. Leave the dry area clear. Reveal the existing [trails](Instruments/Runoff-v02/PNG/) and [beads](Instruments/PNG/Runoff-Beads.png) behind the receding edge. Start trail motion near frame 05 and finish by 23. Hide everything on submersion or when the glass leaves view. Check rapid reversals. The full-resolution sequence is an art reference for choosing a runtime material and memory budget.

## Interaction prompts

**Final placement approved · 16 December 2026.** The [final prompt decision](../HANDOFF.md#directors-prompt-decision--16-december) supersedes the earlier cabin studies. Physical controller validation remains open.

[Compare keyboard, controller and loss of focus](Instruments/Interaction-review.html). These are crops at 720p. The [five transparent layers](Instruments/Interaction/) include focus brackets, E and X glyphs, a hatch symbol and a filter symbol. Use the existing [warning triangle](Instruments/Dials/Alert.svg) for the offline filter. Supply the text separately for localization.

Underwater, center the 32 px focus asset on an actionable target and place the top of the glyph and text row 32 px below the aim point at 720p. This leaves 16 px clear beneath the reticle. Scale the gap with the interface. Use INSPECT for the unidentified mineral and ENTER POD for the hatch. Clear both marks on loss of focus or reach. Preserve the alternate upward swim into the hatch.

In cabin air, wait until the visor is fully open. Use the same reticle, gap and input row as underwater. Show EXIT POD when targeting the hatch or deck control. Show INSPECT at the filter until inspection. Keep all other visor instruments hidden. The panels show status only. TANK FILTER and OFFLINE persist. REFILL UNAVAILABLE appears after inspection until the player looks away. P01 supports E and Xbox-style X. Remapped glyphs remain open.

## Pod bearing

**Visual treatment approved · 15 December 2026.** Live timing, visibility and muted navigation still need playtesting.

[Try the four bearings](Instruments/Trace-review.html) before revealing their labels. Each image shows one pulse at its strongest. The strip is 320 × 48 at 720p, centered horizontally at 4% of the frame height. The paired notches mark straight ahead. The two ends meet directly behind the swimmer.

Use the transparent [scale](Instruments/Trace-Rail.svg) and [pulse](Instruments/Trace-Peak.svg) as separate layers. The half peaks in the rear view come from wrapping one pulse around the ends. As the player turns, let the stronger half move inward and the other disappear. Avoid a sudden jump at the rear bearing. Keep elevation and range out of this horizontal study.

Align peak brightness with the [mono beacon](Audio/P01/Pod-Beacon-v01.wav) onset. Let the bars decay to the [quiet scale](Instruments/Trace-Quiet.svg). Preserve the timing when audio is muted. Test the rear view without labels or coaching and check whether anyone interprets it as two transmitters. Verify legibility through frost before accepting the design.

## Wrist monitor · approved 15 December 2026

Preserve the broad ochre bezel, recessed glass, three glove-sized buttons on the right edge and dark cuff wrapping the forearm. Keep the casing clear of the wrist joint. Match the visor's green dial marks and brighten the fault triangle.

**Proposed fit test.** Raise the left forearm across the lower center of the view and rotate the glass toward the eyes. Start with the housing close to one third of the screen width, matching the study. Keep the right hand and lamp clear of the readout. Check the smallest digits at 720p, then check clearance while swimming and crossing the hatch. Set final dimensions against the rig. The buttons establish physical scale. Their functions remain open.

## One return, three views

**P01-D · Approved screen layout** · [Scale comparison](Instruments/Wrist-review.html) · [Underwater](Instruments/Wrist-TANK.svg) · [Inside the pod](Instruments/Wrist-CABIN.svg)

DRAW beneath the tank volume is the only rate on the display. The larger oxygen and temperature dials occupy the former header space. Omit the air-source label. At the crossing the sample draw falls from 12.0 to 0.0 L/min and volume holds at 024 L. The bright green arc still marks a low tank when FILTER OFFLINE replaces LOW RESERVE. All values are illustrative. The SVGs use a local monospace fallback when Plex is unavailable.

| Moment | Visor | Raised wrist |
| --- | --- | --- |
| Approaching hatch | Tank low, pulse centers, strobe visible | Positive draw, declining volume |
| In breathable pod | Entire visor disappears | DRAW 0.0 L/min, volume holds, FILTER OFFLINE |
| Back underwater | Visor returns with the carried reserve | Draw resumes at current demand |

The 184 L and 024 L studies show separate moments. Match the actual remaining volume across a crossing. Keep all five vitals readable on the wrist. The concept's bottom icons need compact readings in the functional display.

## MOV-05 · Direction for the first motion pass

During a rightward look, let the right glove and flashlight lag slightly to the left before settling into their resting pose. Reverse the gesture on a leftward look. Try a smaller vertical response. Movement should stop when the player stops turning. Avoid repeated bouncing, camera drag or a drifting light that misses the targeted object.

Compare a slow pan across a seam in the ice, a sharp turn toward the beacon and a wrist check while turning. Keep the visor fixed to the view. Reduce hand movement during close interactions. Ask whether the player felt the weight of the lamp and whether it impeded inspection.
