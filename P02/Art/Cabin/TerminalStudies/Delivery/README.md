# ER 07 · Approved instrument handoff

[Selected designs](../Selections.md) · [Type proof](Type/Proof.png) · [Fields](Fields.csv) · [Import manifest](Import.csv) · [Glass comparison](../Instruments/Review.html)

The director approved the paired gauges and the strength shown in [Curved](../Instruments/Curved.png). The illustrations use the same lettering as the seven selected terminals. The current package still shows the earlier design.

## Step 02 closeout

Use this manifest alongside the two R2 models and eight cabin cues from [Cabin](../../README.md). Keep the R2 manifest for those assets. Its older Displays entries are superseded. The new PNGs are white with linear ink coverage in alpha. Tint once with the approved green phosphor over dark glass, then apply the existing bleed and scanlines once. Do not bake glow into the mask. Use the alpha channel directly and preserve the reverse lettering.

| Part | Asset or layer | Live content |
| --- | --- | --- |
| Countdown B | Layers/Clock-Header, Reserve-Header, Trip-Header | SHUTDOWN at wake, CUT PEND from 15 minutes, PWR CUT from five through zero. [Clock glyphs](Type/README.md) at x 40, y 136. Preserve timer and cue logic. |
| Filter A | Faces/Filter, Filter-Inspect | Switch FILL INHIB to NO CASS for the 1.65 s valve response. |
| Fabricator C | Layers/Fabricator | Counters centered at x 221 and 674, top 352, cap 88. Initially 0/2 and 0/1. Preserve the two unnamed silhouettes. |
| Cells C | Faces/Cells, Cells-Inspect | Match the socket letters. Reveal the separate regulator fault on inspection. |
| Hatch D | Faces/Hatch | Fixed D01 and down arrow. Retain targeting and hatch behavior. |
| Log A | Layers/Log | Position the 942 × 408 face at (169,100) in 720p. BUS LOSS, O2 FILL or MAN SVC. Recompute the wording and close binding from actual state. Omit the locker direction once it has been found. |

[Fields.csv](Fields.csv) uses native face pixels from the upper left. AnchorX is left, center or right according to Align. Top is the top of the letter, WidthLimit zero means unconstrained, and Advance is the sample cell width. Ink values are on a 0–255 scale. Live strings must fit the same field and align to the same anchor. The three log body lines start at y 127, 180 and 233. Keep text uppercase. Strip obsolete directions as in [the action-order table](../../../../Verification/Step-02/Direction-report.md#log-entries-by-order-of-action). Omit the scanner sentence after opening the trial locker. Keep the ice clue general until a visible seam exists.

## Step 03 equipment pass

Use the [instrument specification](../Instruments/README.md) after Step 03 authorization. The wrist and visor face samples are independent checks. Keep all readings live. The visor sample masks are flat, ready to project through the glass once. The body of the thermometer is in Layers/Tube, with a 100-unit design drawn at 5×. Place it at (570,33) at native size on the wrist and (338,108) at 200 × 200 on the visor mask. Add the moving fill and cap using the existing temperature scale. Center TrendUp or TrendDown at (27,50) in that 100-unit square, spaced 10 units per arrow around that point. Hide the group when stable.

The oxygen arc runs 234° clockwise from 153° measured from screen right. The wrist uses center (292,257) and radii (236,202), width 17. The visor mask uses center (208,237), radii (113,114), width 9. Preserve the rate on the wrist only and the existing oxygen warnings.

## Scope of files

The manifest indexes live layers, glyphs, individual symbols and fixed station faces. Other Faces images are sharp snapshots for visual comparison. Skip the sample readings during import. [Offline plate source](../Deliver.py) and [atlas source](Type/Atlas.py) are for art production. No gameplay changes are included.
