# P02 · Technical reference for Step 02 exports

For GPT, from Fable · 17 December 2026. This lists the engine facts that new cabin, display and hand art has to fit.

**Where the numbers come from.** *Code* is read from the P02 source. *File* is measured in the delivered GLB, PNG or WAV. *Computed* is worked out from those two. Treat every computed value as **not checked in game** unless the line says otherwise. The [captures](Baseline-report.md) confirm the waking view and the glance down to the floor port. P02 uses the same pod, diver and layout constants as P01.

Positions are in **Blender metres, +Y forward, +X starboard, +Z up, origin on the deck at the hatch centre**, unless a line says Unreal.

## 1 · Coordinates
Unreal uses centimetres, X forward (outbound), Y right (starboard), Z up. The importer ([art.py](../../Unreal/art.py), `Glb.pieces`) converts:

`Unreal X = 100 × Blender Y` · `Unreal Y = 100 × Blender X` · `Unreal Z = 100 × Blender Z`

Example: the exit display centre, Blender (0.823, −0.655, 0.175) m, becomes Unreal (−65.5, 82.3, 17.5) cm. Unreal yaw 0 looks along Blender +Y, and positive yaw turns toward +X. That is the opposite sign to a Blender Z rotation.

| Height | Blender Z, m | Source |
| --- | ---: | --- |
| Roof underside | 2.182 | File |
| Lowest fittings at head height (handrails 2.083, lamps 2.085, overhead lines 2.092) | 2.083 | File |
| Deck, also the flat walking plane | 0.000 | Code `Deck` |
| Water in the trunk | −0.925 | Code `Water` |
| Keel, underside of the trunk | −1.170 | Code `Keel`. The delivered skirt ends at −1.165 |

The empties in Pod.glb (`start`, `hatch_stand`, `strobe` and so on) are not read. The positions are constants in [Return.h](../../Unreal/Source/Europa/Return.h). If you move one, tell me.

## 2 · The player

| Item | Value | Source |
| --- | --- | --- |
| Collision capsule | 0.30 m radius. 1.80 m tall standing, 1.20 m crouched, 0.60 m swimming | Code |
| Eye above deck | 1.68 m standing, 1.08 m crouched | Code |
| Spawn | Feet at (0, −2.58), facing +Y, level | Code `Start` |
| Standing mark for the hatch path | (0, −0.96), eye at 1.68 m | Code `Top` |
| World camera | 105° horizontal, 72.5° vertical at 16:9 | Code `Fov`, vertical computed |
| Hand and arm camera | 70° horizontal, 43.0° vertical at 16:9 | Code `HandFov`, vertical computed |
| Nearest visible surface | 3 cm from the eye | Code |
| Step height | 0.30 m. Lower solid objects are stepped onto | Code `MaxStepHeight` |

- A passage needs 0.60 m of clear width plus some margin. The eye stays at least 0.30 m from a solid vertical face.
- At 1280 × 720, an object at depth *d* metres covers **491 × size ÷ d** pixels (computed, world camera).

## 3 · Interaction

### How aiming works today
- For a display, a line runs from the eye along the aim. It must meet the part's **bounding box, enlarged by 6 cm on every side**, within that part's reach.
- The hatch and the mineral use their own tests, shown in the table.
- The box is aligned to the world axes. A tilted face therefore gets a thicker target than it looks.
- Any solid surface more than 6 cm in front of the hit point blocks the line. Parts that are not solid do not block it.
- Only one thing is offered at a time. The hatch wins over the filter, and the filter cannot be offered while the hatch is.
- The prompt always sits at the **centre of the screen**, never on the object. You do not need to supply a prompt anchor.
- In the cabin, the prompt waits until the visor is fully away.

| Target | Reach from the eye | Where it can be used (computed) | Code |
| --- | --- | --- | --- |
| Exit display | 2.20 m | Up to 1.66 m away horizontally when standing, 2.03 m crouched | `ExitReach` |
| Filter display | 1.70 m | Eye at Y −0.70 or further forward when aiming at its centre. **Not from the standing mark**, which is 0.2 to 0.3 m too far aft | `FilterReach` |
| Hatch, from the cabin | 2.60 m along the aim | Aim must meet the deck within 0.65 m of the hatch centre in X and Y, and point more than about 6° down | `Targeting` |
| Hatch, from the water | 3.00 m to the keel | Same ±0.65 m square. Ice and hull block it | `Targeting` |
| Mineral | 1.25 m | Aim must hit the mineral mesh itself. Water only | `Reach` |

- The cabin hatch test **ignores objects in the way**. Keep new interactive faces outside the ±0.65 m square, and do not place one where the aim runs through it onto that square.
- The near edge of the hatch is already in reach from spawn: 2.56 m along the aim against a 2.60 m limit (computed).

### What a new interactive part needs from its model
1. **Its own object, with an exact, agreed name.** No `.001` suffix. I add that name to a list in the importer. An object whose name is not on the list is merged into the hull and cannot be targeted, moved or changed.
2. **Bounds that match the area the player should aim at.** For a cover or a socket, a separate plate or the part itself will do. It does not need to be a screen.
3. **Nothing solid more than 6 cm in front of it.**
4. **A separate solid body if it should stop the player.** Named separate parts have no collision by default.

### Prompt and buttons
The prompt area is 200 × 92 px at 720p, with the aim point 22 px below its top. Text is 16 px. One line holds at most about 15 characters (computed). Current words are INSPECT, ENTER POD and EXIT POD.

| Action | Keyboard | Controller |
| --- | --- | --- |
| Move / look | WASD / mouse | Left stick / right stick |
| Use | E | X |
| Rise / sink or crouch | Space / Left Ctrl | A / B |
| Faster | Left Shift | RB |
| Lamp | F | Y |
| Wrist (hold) | Q | LB |
| Quit | Esc | Menu |
| Test controls: readout, restart, sway, roll, next trial, stow lamp | Tab, R, O, P, T, H | View, D-pad down, right, up, left, right stick click |
| **Not used yet** | Mouse buttons, wheel, number row, other letters | **LT, RT, left stick click** |

## 4 · Cabin space

### Existing parts (file)

| Part | X | Y | Z |
| --- | --- | --- | --- |
| Clear interior between hull faces | −1.23…1.23 | −3.92…1.42 | 0…2.182 |
| Hull ribs reach inward to | ±1.125 | six bands a side | 0…2.20 |
| Pipes and struts along both walls reach inward to | ±0.984 | −2.82…0.85 | 0.15…0.84 |
| Filter housing (`Filter case`) | −0.130…0.810 | 1.090…1.424, seal to 1.047 | 0.795…1.625 |
| Filter screen (`Display_Filter`) | −0.021…0.656 | 1.016 | 1.099…1.480 |
| Pipe bank left of the filter | −0.829…−0.319 | from 1.029 | 0.11…1.92 |
| Access door under the filter | −0.157…0.776 | from 1.229 (louvres from 1.186) | 0.201…0.735 |
| Exit station | 0.618…1.028 | −0.804…−0.556 | 0…0.194 |
| Exit station, invisible blocker (code) | 0.61…1.04 | −0.81…−0.55 | 0…0.80 |
| Exit screen (`Display_Exit`), lying flat | 0.663…0.983 | −0.708…−0.601 | 0.175 |
| Port locker body / doors / pulls | −1.201…−0.811 / to −0.770 / to −0.737 | −3.680…−2.820 | 0.010…1.750 |
| Starboard locker, a mirror of it | 0.811…1.201 / from 0.770 / from 0.737 | −3.680…−2.820 | 0.010…1.750 |
| Floor port glass. Clear view is 0.73 × 0.87 m | −1.250…−0.500 | −2.150…−1.080 | 0 |
| Upright windows, both sides | ±1.27 | −2.650…−1.120 and −0.770…0.510 | 0.900…1.740 |
| Raised hatch edge | to ±0.60 | to ±0.60 | 0…0.035 |

### Where the player can stand (computed)
These are limits for the **centre** of the standing capsule. Furniture edges are 0.30 m further out.

| Y range | Centre X |
| --- | --- |
| −3.62…−2.87, between the lockers | −0.45…0.45 |
| −2.50…−1.21 | −0.69…0.69 |
| −0.94…−0.40, beside the exit station | −0.70…0.33 |
| −0.25…0.47 | −0.71…0.69 |
| Furthest forward, at the filter | Y about 0.72 |

The player can walk over the closed hatch and the floor port at any time.

### Space for new parts (computed, empty in the current model)

| Area | Free box: X, Y, Z | Seen at wake-up? | Limits |
| --- | --- | --- | --- |
| **Above the filter** | −0.34…0.81, 1.05…1.40, 1.68…2.08 (1.15 × 0.40 m face) | Yes, unobstructed. Centre lands near pixel (672, 333) | Centre is X 0.235, not 0. Hides the `Service plate` on the bulkhead behind |
| **Under the filter** | −0.15…0.77, 1.00…1.15, 0.10…0.78 | Yes, unobstructed, 3.8 m away | In front of the existing access door |
| **Starboard deck, aft of the exit station** | 0.62…1.00, −2.57…−1.13, 0.09…0.88 | Only its far upper corner, low on the right | Above 0.88 it covers a window. The centre of the capsule keeps a 0.96 m band |
| **Starboard, beside the hatch** | 0.72…1.00, −0.50…0.50, 0.09…0.88 | Yes | Only 0.28 m deep. Same window limit |
| **Port, beside the hatch** | −0.98…−0.72, −0.98…0.50, 0.09…0.88 | Yes | 0.26 m deep, and two pipe unions intrude. The band narrows to 0.74 m |
| **Aft bulkhead** | −0.73…0.73, −3.92…−3.62, 0…2.08 | No, directly behind the player | Standing room in front remains |
| **Wall between the windows**, each side | 0.35 m wide, Y −1.12…−0.77 | Yes, at an angle | Two ribs and their bolts stand here |

### Checking the positions in [Cabin.svg](../../Art/Baseline/Cabin.svg)

| Plan item | Result |
| --- | --- |
| 01 Forward service face, X ±0.56 | **Conflict.** The real housing runs from −0.13 to 0.81. The drawn box overlaps the pipe bank by about 0.22 m and stops 0.25 m short of the housing's starboard end |
| 01 Clock above the filter | **Fits** in 1.15 × 0.40 m if centred on X 0.235. See the text limits in section 5 |
| 02 Hatch and standing mark | **Fits.** Both match the code |
| 03 Floor port | **Matches.** The seals reduce the clear view to 0.73 × 0.87 m |
| 04 Start | **Matches** the code |
| 05 Port locker | Position **matches** the existing locker. **Conflict with the waking view:** its nearest corner is about 107° to the left, and the view ends at 52.5°. Looking level, the player must turn about 54° before any of it appears. **Seen in game:** the glance down and left to the floor port ([view A2](Views/A2-floor-window.webp)) does bring its doors in at the lower left |
| 06 Starboard bay | **Conflict.** It is not empty: a mirrored locker fills it. It is also behind the player at wake-up. With that locker removed there is 0.46 m of depth from the door plane to the hull, less 0.12 m where conduits run at Z 0.74…0.84 forward of Y −2.95 |
| Not drawn | The **exit station**, its 0.80 m tall blocker, the locker doors and pulls, and the wall pipes |

Both lockers are closed solid boxes with no interior. Opening one needs a new body, a cavity and a separate door.

**Door swing (computed, 0.78 m door).** Hinged on its aft edge, the swing stays 0.25 m clear of a player at spawn. Hinged on its forward edge, it overlaps that player by about 0.23 m. Open at 90°, the door reaches X −0.02 and leaves 0.75 m to the starboard pulls. A tray that slides out 0.3 m opposite leaves about 0.49 m, which is too narrow to pass. Moving parts have no collision today, so a door would pass through the player unless I add it.

## 5 · Displays

### Render targets

| Display | Layout size | Render target, px | Physical size | Object / material |
| --- | --- | --- | --- | --- |
| Filter | 896 × 504 | 1344 × 756 | 67.7 × 38.1 cm | `Display_Filter` / `Panel_Filter` |
| Exit | 768 × 256 | 1152 × 384 | 32.0 × 10.7 cm | `Display_Exit` / `Panel_Exit` |
| Wrist | 320 × 192 | 960 × 576 | 10.2 × 6.2 cm | `P01_Screen` / `screen` |
| Visor dials | 312 × 190 at (24, 530) | 2 px per screen pixel | Screen overlay | None |
| Visor bearing | 320 × 48, top centre | 2 px per screen pixel | Screen overlay | None |

Layout sizes are your approved pictures. New pod panels can use any layout size. The game draws at 1.5 samples per layout pixel.

### What a new screen needs
- One flat rectangle (two triangles) as its own object, with its own uniquely named material.
- UVs filling 0 to 1, upright as the reader sees it: **top left of the picture at the top left of the face**.
- The same width-to-height ratio as the layout picture.
- No glass mesh over it. The display shader adds the glass tint and raster.

The texture in the GLB is replaced at runtime. I redraw the layout as live lines and type, so send the layout with positions in its own pixels, plus every state.

### Colour, brightness and refresh
- Type is **IBM Plex Mono Medium** only. Every character is 0.6 em wide. Capitals and digits are 0.70 em tall (file).
- Inks in [Pen.h](../../Unreal/Source/Europa/Pen.h): normal `65F477`, urgent `94FF9F`, pointer `88FF96`, trace `43CE55`, divider `328B42`, key face `021005`. The pod panels also use muted `40AD50`.
- The `M_Phosphor` shader adds bleed and dark raster rows. Deliver sharp marks without either effect. On pod panels one raster cycle is 6 layout pixels. It fades out at a distance so it does not shimmer.
- Brightness comes from the material's emission strength in the GLB: 1.9 for the filter, 2.0 for the exit. Exposure is fixed. A screen does not light the cabin unless I add a light.
- Panels are redrawn **only when their content changes**. A clock that changes every second fits this. Continuous animation would need a redraw every frame.

### Text height on screen at 1280 × 720 (computed, em height in pixels)

| Filter panel text | Spawn, 3.60 m | Standing mark, 1.98 m | At 1.00 m |
| --- | ---: | ---: | ---: |
| OFFLINE, 108 | 11.1 | 20.3 | 40.1 |
| TANK FILTER, 62 | 6.4 | 11.6 | 23.0 |
| REFILL UNAVAILABLE, 41 | 4.2 | 7.7 | 15.2 |
| ER / 07, 32 | 3.3 | 6.0 | 11.9 |

The exit panel's 55 px title is about 7.5 px from directly above when standing and 12.4 px when crouched. Its position and the hatch prompt carry more information than its text.

**Smallest readable text.** The smallest type in the approved instruments is 15 px on the wrist and 16 px on the visor. Use **15 px em as the working minimum at 720p**. That is our own baseline, not a tested limit. It needs about **3.1 cm of em height per metre of distance**.

**The clock above the filter, seen from spawn (3.63 m).** The minimum em is 11.1 cm.

- `01:00:00` is 53 cm wide at that size. It could grow to about 24 cm em, 32 px on screen, in the 1.15 m width.
- `TOTAL SHUTDOWN IN` on one line needs 1.13 m, which fills the whole width with almost no margin. Two lines, or a shorter label, leave room for the digits.

### Wrist screen
- At full raise, one layout unit is about **one screen pixel** at 720p. The screen appears at roughly x 317–661, y 328–571 (computed), slightly rotated.
- The tank fills the upper left and the thermometer the upper right, with a divider at y 117.
- **Free:** x 165–310, y 120–190 is always empty. The rest of the bottom band is empty except when a tank warning uses x 11–162, y 142–163.
- It works in the cabin as well as in the water.

### Visor
- The frame artwork is fully clear inside **x 40–1240, y 35–684** at 1280 × 720, with more loss in the corners (file, horizontal limits from the centre row).
- **Used:** bearing at x 480–800, y 5–53. Tank, temperature and their warnings in x 24–336, y 530–720. Prompt at x 540–740, y 338–430. Start-up help and the Tab readout run from y 60 at the left.
- **Free:** the lower centre and lower right, x 345–1240, y 530–684. No places are reserved in code for health, hunger or hydration.
- Frost, heat and breath layers are drawn over the world and **under** all marks.
- **The visor is hidden in breathable air.** In the cabin only the prompt is drawn. The log needs its own surface or overlay.

## 6 · Hands and attachment
**Joints (20, in this order):** Eye, Harness, Bicep_L, Forearm_L, Hand_L, WatchLED, Bicep_R, Forearm_R, Hand_R, Lamp, Helmet, Faceplate, Thigh_L, Shin_L, Boot_L, Fin_L, Thigh_R, Shin_R, Boot_R, Fin_R.

| Item | How it attaches |
| --- | --- |
| Lamp | **Right hand.** `P01_Lamp_Grip` follows joint `Lamp`, a child of `Hand_R`. Both rest at (0.220, 0.400, −0.140) m from the eye |
| Wrist monitor and screen | **Left arm.** `P01_Wrist` and `P01_Screen` follow `Forearm_L` |
| Empty right hand | A separate `Hand_R` mesh from CabinEmpty.glb, swapped in when the lamp is stowed with the test key H. The lamp returns by itself on the next dive |

- `Inspect` uses the left hand. At its contact frame, 24, the fingertips are 59 cm ahead, 11 cm left and 15 cm below the eye (computed). It plays for the mineral only. Inspecting the filter plays no animation.
- **Arms and held items are drawn by the 70° camera and laid over the finished world**, so nothing in the cabin ever covers them. The same object appears **1.86 times larger** in the hand than in the world at the same distance (computed).
- For the same reason, a fingertip will not line up with a world object unless it is near the centre of the screen. Expect contact poses to need adjustment against an in-game capture.

### Motion import limits
- Every mesh must follow **one joint only**, at full weight. No smooth skinning and no separate finger motion.
- Clips are sampled at **60 fps**, with one key per frame. A channel that does not change may have one or two keys.
- Joint names and order must match exactly in Diver.glb, CabinEmpty.glb and the Step 3 Diver.glb. A new joint means exporting all three together.
- Clip names are limited to 32 plain characters, or 26 in CabinEmpty.glb, where `Empty_` is added in front.
- Today the importer stops if the Step 3 file differs from Diver.glb in any clip except `Wrist_Check`.

**Delivering a new held item:** model it in the rest pose, as its own mesh, fully weighted to `Hand_R`, `Lamp` or `Hand_L`. Send its name so I can register it. An unregistered mesh stops the import.

**Delivering a new clip:** a named action on the same rig at 60 fps, with duration, contact frames and any frame where an item changes hands.

## 7 · Import specification

### GLB

| Topic | Rule |
| --- | --- |
| Transforms | Metres. Apply rotation and scale on every mesh object, or the import stops. Location may stay. **Parent transforms are ignored**, so do not parent a mesh to a moved empty |
| Pivots | Pod parts are placed from the deck origin, and their own pivots are discarded. Only the hatch plates move, by sliding. **A hinged door or sliding tray needs new import code**: put the object origin on the hinge line, or at the closed tray position, and name the axis |
| Pod animation | Only the `Hatch_Port` translation track is read. The starboard plate mirrors it. Other pod clips are ignored |
| Merging | All unlisted pod objects are merged by material into one hull mesh |
| Collision | In the hull, glass and recovery beacons, every connected piece with a side of **12 cm or more** becomes solid, using its exact triangles. Smaller pieces are visual only |
| Collision exceptions | Pieces lying wholly between Z −0.14 and 0.08 are never solid: the deck is one flat plane. The exit station uses a simple box instead |
| Windows | Object names starting with `Port` or `Floor port` are treated as window glass. Do not use those prefixes for anything else |
| Compression | No Draco or meshopt, no sparse or interleaved data. Include normals and one UV map |
| Density | No LODs and no Nanite, so full triangle counts are drawn. The pod has 109,518 triangles and the diver 192,578 (file). The code sets no budget |

### Materials and textures
- Materials become one entry per distinct look. Numbered copies such as `ochre.001` are folded together, and anything after a hyphen is ignored when comparing. Reuse the existing names for existing finishes.
- Names with behaviour attached: `Panel_Exit`, `Panel_Filter`, `Panel_Plate`, `Recovery_pulse`, `screen`, `strip`, `Wrist_Status`, `Charge_1` to `Charge_4`, `Rift`, `port_glass`. Do not reuse them. **Never name a material `Solid`.**
- Read from the file: base colour, metal and roughness, normal, emission and transmission. **Ignored:** ambient occlusion, alpha and cut-outs, vertex colour, a second UV map and texture offset or scaling.
- Any material with transmission becomes glass. All others are opaque and visible from both sides.
- Textures are PNG, 8-bit RGB, embedded in the GLB. Current sizes are 512 and 1024 square. Roughness is in green and metal in blue. Normal maps use the OpenGL direction (green up), as Blender exports them.
- Full-screen PNG layers are 2560 × 1440 RGBA with real transparency.
- Sequences are 24 separate frames numbered `00` to `23`, played over 0.6 s (40 fps) and reduced to 1280 px wide on import. A different count or duration needs a code change.

### Audio
- 48 kHz, 24-bit PCM WAV. All 53 carried files follow this, and 51 are mono. Import stores 16-bit samples without compression.
- Use **mono** for anything with a position in the world. Stereo is for background beds.
- Loops repeat the **whole file**, so cut the file exactly to the loop. Our script sets no loop points. Whether a sound loops is set by name in [sound.py](../../Unreal/sound.py).
- Gains are linear multipliers on the delivered level and are set in [ReturnSound.h](../../Unreal/Source/Europa/ReturnSound.h). A gain of 1 is intended to match your preview. State the gain you auditioned with.
- No cabin sound has a position today. New machine sounds need an origin in Blender metres.
- Hyphens in file names become underscores in Unreal. Each new file must be added to the script by name.

### Manifest
Each delivery folder has an `Import.csv` with the columns below. The importer recomputes SHA-256 and stops on any difference. Write the hash in **upper case**. `Bytes` is for people and is not checked. Sample from the [current list](../../Art/Carryover/P01-Final/Import.csv):

```csv
"Asset","Bytes","SHA256"
"Pod/Pod.glb","23862360","D24907DEE02BE44C396CF87DBA4F3260EB195858CCB8FE83FAC4305643D785B1"
```

### Flicker rule
**No two visible faces may share a plane.** They take turns on screen and flicker. Keep them at least 2 mm apart, the distance used in the approved fix.

The current pod breaks this rule at the hatch rim, and `apart()` in art.py corrects it on import. Objects named `Skirt` are moved 2 mm into the opening and 2 mm down. Objects named `Trunk` are cut off at Z −0.1245, under the deck slabs. On the next pod export:

1. Build those offsets into the model.
2. Tell me in the handoff. I remove `apart()` in the same change. If it stays, the skirt moves a second 2 mm.
3. Check that the opening still clears 0.996 m between the skirt faces, which is what the game has now (computed).

## 8 · What I need from you before Step 02 integration
1. **How is the locker found at wake-up?** It is behind the player at spawn, and so is the starboard bay. Only a glance down and left shows its doors. [Step 02](../../PROTOTYPE_02.md#02--make-the-first-problem-legible) asks for a supply path from the waking view. The choice is between a visible cue, a different position or a different spawn heading. The last one changes an approved view, so it needs the director.
2. **Where does the fabricator go?** Replacing the starboard locker gives 0.46 m of depth. The starboard deck aft of the exit station gives 0.38 m, up to 0.88 m high.
3. **Clock panel:** confirm a centre at X 0.235, the face size and whether the label takes one line or two.
4. **Cell bank:** position, number of sockets and whether each socket is aimed at separately. Separate sockets need separate named objects.
5. **Locker door:** hinge edge and opening angle. For any tray, its travel and axis.
6. **Delivery form:** new parts can come in their own GLB in pod coordinates, which leaves the approved pod untouched. Removing a locker or correcting the rim needs a new Pod.glb. Tell me which you plan.
7. **Object names** for every interactive, moving or display part, agreed before export.
8. **Log:** where it appears, since the visor is absent in the cabin, and which layout area it uses.
