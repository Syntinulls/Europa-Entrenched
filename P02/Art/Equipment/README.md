# P02 · Equipment and storage

[Interactive study](../../Reports/Step-03/index.html) · [Production list](Import.csv) · [Trial inventory](../../FIRST_HAUL.md#locker-and-handling) · [Approved visor and wrist](../Cabin/TerminalStudies/Instruments/README.md)

## Art direction

The director requested a clean, flat grid with full-color 2D textures pre-rendered from each real 3D model. Keep wear on the equipment. Keep scanlines, green phosphor, lens distortion and glass effects on physical displays. The grid remains flat even in water. No shiny frames, fake screws, competing rarity colors or rotating item views. The proposed layout takes inspiration from Tarkov’s spatial equipment and nearby storage. The interaction study is an offline review aid. Its data and bindings are illustrative.

## Revision 5 · director approved

[Free arm motion](Handling/README.md#free-hand) covers empty-handed swimming and hatch crossings. The parked flashlight in Stores/Locker.glb uses separate dark materials. The interactive review includes holstering on release and a neutral center. [Manifest](Import.csv) covers 38 production files.

## Revision 4 · director approved

Approved item renders, locker, handling clips and paired instruments. All audio is approved for now. Review the [single Hands slot](Inventory/Packed.png), [physical belt placement](Inventory/Assign.png) and [quick swap](Inventory/Belt.png).

Show one Hands slot for the right hand beside two belt positions. Keep left available for interactions and monitoring. Empty Conditions reads “None”. Show placeholders for the breathing apparatus, thermal lining, fins, auxiliary device and suit module. The module position represents suit-specific sockets. The starter breathing unit remains fitted. Placeholders add no new items.

The belt has two physical storage positions. Each tool has a single owner. Moving it to the belt removes it from its previous hand, locker or cargo position. Preserve carried mass on internal moves and free the vacated cells. No favorites, duplicate icons or reserved return slots.

Right-click or Y on Hands offers Put on belt and Stow. On a belt tool offer Equip and Stow. Put on belt opens the placement wheel. Select a position with a click or D-pad and A. Cancel with Esc or B. Equip exchanges a belt tool with Hands.

### Radial belt

Director revision of 18 December, after the R4 study. Hold X or the right stick, point and release. Allow selection of either empty position even with both belt positions vacant.

| Hands before | Selected position before | Result |
| --- | --- | --- |
| Tool | Empty | Holster the tool there and clear Hands. |
| Empty | Tool | Draw the tool and clear that position. |
| Tool A | Tool B | Equip B and place A in the selected position. |
| Empty | Empty | Leave both empty. |

Exchange in one transaction even with full cargo. Leave the other position and cargo untouched. Cancel or release without a selection changes nothing.

Study assumptions for review. Stow moves the tool to the first free suit footprint. If it cannot fit, retain its original position. Replacing an occupied belt tool sends the displaced tool to the incoming tool’s former position. Reject the entire exchange if either destination is invalid. Both current tools have the same mass and footprint.

## Layout for Fable

[Initial locker](Inventory/Locker.png) · [Packed](Inventory/Packed.png) · [Wrong fit](Inventory/Conflict.png) · [Submerged](Inventory/Underwater.png) · [Quick draw](Inventory/Belt.png) · [Legend](Inventory/Legend.png)

- Compose on a centered 1600 × 900 safe rectangle. Worn assembly at left, suit cargo, hands and belt in the middle, adjacent locker on the right. Keep a single shared 66 px pitch. At 720p use integer boundaries and retain at least 12 px item text. Use the existing licensed IBM Plex Mono Medium for input marks. Plain medium sans for rows, no CRT font effects. Show current mass, mass limit, free cells and active conditions. Maintain oxygen, temperature and time-sensitive safety cues over the inventory in play. Example tank readings and condition text in the study are illustrative only.
- [Texture map](Inventory/Textures.csv) includes content bounds within transparent RGBA plates at 128 px per grid cell. Use sRGB, straight alpha and preserved proportions. Fit the visible content below the label and above live tank data. Inspect can use the larger Blender source cutout. Labels, selection, reserved marks, mass and quantity stay live. Draw one uninterrupted backdrop per occupied footprint. Apply the five Cell PNGs as border references or nine-slices, preserve the corner marks at native UI scale. Use the [key glyphs](Inventory/Keys/) only for the active input scheme and honor remapping.
- The starter helmet and suit represent the fitted assembly including breathing gear. Show the attached cylinder separately. Keep the left hand available to interact and check the wrist. No new starting items or extra life-support removal mechanics. Later materials follow the step that introduces them.
- Use [the locker insert](Stores/README.md) at the existing bay origin. Remove stock from its cradle on accepted transfer only. Store returning items in the grid without duplicating anything. Check the full sliding door and tray travel with collision, lighting, material sampler appearance and occupied slots.
- One tool in the right hand. Layer [three clips](Handling/README.md) on the right arm only. Match the lamp socket to the scanner. Reuse the approved left-hand reach. Draw, Swap and Stow sound files follow those clip starts. Use Place once per ordinary transfer and Blocked once per rejected attempt. Do not layer Place over a tool cue, repeat on hover or mask oxygen warnings. Review.wav is a louder listening sequence only. Sources are mono 48 kHz 24-bit. Verify levels and swap concealment in engine.

## Proposed interactions

| Action | Mouse and keyboard | Controller |
| --- | --- | --- |
| Pick and place | Drag by the cell grabbed | A picks up, D-pad moves, bumpers change region, A confirms |
| Move to opposite storage | Ctrl + click | X |
| Equip, stow, inspect or dry exchange | Alt + click for the primary action, right click for menu | Y for actions, A to confirm |
| Belt | Hold X, point, release | Hold right stick button, tilt, release |
| Cancel | Esc | B |

Tab or View opens equipment. Q or left shoulder toggles the wrist. Highlight valid placement with a check and invalid placement with a cross and a plain reason. Preserve the source until a valid drop. Keep fixed orientations, no stacking, no auto-drop or take-all. Quick transfer seeks the first contiguous free footprint. P02 uses a 5 × 4 suit grid, 14 kg payload, two tool positions and 10 × 6 / 60 kg locker. All eight loose starting items together weigh 10 kg and fill 16 cells. The spare and connected tanks exchange their locations directly in breathable air, even with no spare cell. Retain each tank’s identity and remaining litres.

| Rejection | Message |
| --- | --- |
| Collision or off edge | Space occupied / Outside grid |
| Fragmented storage | No free footprint |
| Too heavy | Mass limit · show excess kg |
| Wrong socket | Tools only / Tank only |
| No room to stow | No free footprint |
| Underwater life support | Dry air required |
| Sprint swap | Slow down to swap |
| Empty belt and empty Hands | Belt empty |

Cancellation, failed placement or interruption preserves the prior owner. Allow walking swaps, block sprint swaps. Opening inventory stops active swim input while drift and vitals continue. Check the light and heavy course, empty and full belt, exact-fit cargo, canceled swaps, wrong slots, tank volume persistence, actual scanner location in log hints and held tool restrictions. The [curved visor and paired wrist](../Cabin/TerminalStudies/Delivery/README.md) need separate flat/curved, aim, hatch and resize captures. No approval is implied by these study frames.

## Reproduction

Run Stores/Stores.py and Inventory/Worn.py with Blender 5.2 in background factory mode. Run Inventory/Surface.py and Inventory/Keys.py with Python and Pillow. If the visible content bounds change, synchronize the data-crop attributes in the report with Textures.csv. Run Audio/Cues.py with NumPy. See Handling/README.md for animation exports. The report's CheckStudy.py uses local Chrome and temporary files to verify and render six review states. These checks do not validate the Unreal package.
