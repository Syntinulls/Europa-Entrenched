# Cabin displays · Step 02

[Scale at 720p](Preview/Scale-720.png) · [Log](Preview/Log.png) · [Controller](Preview/Log-Pad.png) · [Coordinates](Layout.csv) · [Checksums](Import.csv)

## Fable delivery

Use `Sharp/` for static face references. Rebuild the changing fields with the carried IBM Plex Mono Medium and the sharp 128 px white alpha masks in `Icons/`. Tint each mask once. `Layout.csv` is in pixels from the upper left. Rectangle ends are exclusive. Align type to Left and Baseline at Em size. Top and BottomExclusive include glyph overshoot. Inks are sRGB. All physical displays use key face #021005, the filter's 1.9 emission target and the existing phosphor material. Preview plates simulate bleed and scanlines for review only. Keep the live display sharp before shading, with one raster cycle per six face pixels fading at distance.

| Display / panel suffix | Face pixels | Active metres | Step 02 reference |
| --- | --- | --- | --- |
| Clock | 1080 × 336 | 1.080 × .336 | [Wake](Preview/Clock.png) · [15 min](Preview/Clock-Reserve.png) · [5 min](Preview/Clock-Warning.png) · [Zero](Preview/Clock-Zero.png) |
| Filter | 896 × 504 | .677 × .381 | [Disconnected](Preview/Filter.png) · [Inspection](Preview/Filter-Inspect.png) |
| Fabricator | 896 × 504 | .576 × .324 | [Manual repair](Preview/Fabricator.png) |
| Cells | 1024 × 256 | .640 × .160 | [Both faults](Preview/Cells.png) · [Inspection](Preview/Cells-Inspect.png) |

- Bind each display to its matching panel, e.g. `Display_Clock` and `Panel_Clock`. The locker uses physical lettering.
- **Clock** shortens the diagnostic to SHUTDOWN IN so the label fits at waking distance. Center the fixed-width digits on x 540. Use the single active-play clock. Redraw on a changed second. At 15 minutes brighten the middle pair of side bars, then all three pairs at five minutes. Preserve the steady digits. Zero shows the final clamped frame before shutdown handling. No other surface repeats the countdown.
- **Cells** shows two damaged sockets. Inspecting the bank shows the separate climate fault under the damaged cells. Return to A/B on ending inspection. Climate and cell state stay independent. Keep the transition player-driven without auto-cycling or taking over the camera.
- **Filter** distinguishes loss of tank refill from loss of breathable cabin air. Show NO CASSETTE for the 1.65 s valve response, then restore OFFLINE. The warning triangle belongs to this service fault. Preserve the existing exit panel and filter interaction clearance.
- **Fabricator** shows held / required with the two initially unidentified silhouettes. Left is copper ore, right is iron ore. The icon file names are private production labels. Keep the two counters at 0/2 and 0/1 until materials exist. Later steps provide identification, real inventory and repair states.
- **Personal log** is a close view of the wrist terminal in its own 1280 × 720 coordinate space, independent of the water visor. Toggle with L or LT and adapt the close legend to the current binding. Pixels outside the panel remain transparent in the sharp plate. Keep simulation running. Retain vital warnings, suppress competing target prompts while reading and close without triggering an interaction. Title capacity is 31 characters. Wrap copy at 49 monospace characters for up to three lines, anchored at x 210 with baselines 302, 344 and 386. Use the coordinator's contextual entries. POWER LOSS illustrates the waking state only. The inventory readout and log should never stack.

## Readability check

[Scale plate](Preview/Scale-720.png) compares face-on projections at 100% image zoom. Calculated em height uses 491 × face width in metres × type em / (distance × face pixel width) from the [Step 01 reference](../../../Verification/Step-01/Technical-reference.md). The 15 px target applies to essential text. ER / 07 is a decorative equipment ID.

| View | Distance | Predicted size at 1280 × 720 |
| --- | --- | --- |
| Clock | 3.634 m | 16.2 px label, 27.0 px digits |
| Filter | 1.70 m | 15.7 px title, 30.8 px fault, 15.1 px service line |
| Fabricator | 1.30 m | 17.5 px title, 20.4 px repair, 15.8 px legend, 24.5 px counts |
| Cells | 1.30 m | 22.2 px title, 17.2 px sockets, 20.5 px climate |
| Log | Screen | 46 px title, 29 px copy, 26 px footer |

Check actual angles, occlusion, panel emission and text in the packaged build at normal seating distance. The scale plate omits material and lighting passes. Check dry and wet log views with the warning layer and both bindings. Confirm switching inspection on the bank never hides the forward countdown permanently.

Recreate these art plates with `python screens.py` from this directory using Pillow and the carried font. `Import.csv` covers layout, sharp plates and masks.
