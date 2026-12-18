# Carryover · approved art from Prototype 01

These 160 files are exact copies of the approved P01 art that GPT's [baseline inventory](../Baseline/Inventory.csv) lists for P02. The nine files marked "Study only" were left out. Every copy matched its SHA-256 in the inventory. Paths below this folder are the original ones, so an inventory path can be looked up here directly.

[Unreal/art.py](../../Unreal/art.py) and [Unreal/sound.py](../../Unreal/sound.py) read their inputs only from here. Both check the delivery lists and stop on any difference. [Asset-mapping.csv](../../Verification/Step-01/Asset-mapping.csv) shows what each file becomes in the game.

**Do not edit these files in place.** Put a revision in its own new folder under `P02/Art/` with its own `Import.csv`, then name it in the handoff so the importer can be pointed at it.

| Folder | Contents |
| --- | --- |
| `P01-Final` | Pod, diver, empty hands, ice, mineral, visor glass and 11 sounds |
| `P01-Impact` | Water pictures and the 24 hatch sounds |
| `P01-Step3` | The revised `Wrist_Check` clip, the worn plate colour and three oxygen warnings. Its list, `Candidates.csv`, also names the studies that were left out |
| `Audio/P01` | 15 original cues and beds |
| `Instruments/PNG` | Frost, heat and failing breath |
| `Fonts/IBM-Plex-Mono` | The typeface and its license |
| `Wear-v02`, `*.blend` | Editable Blender sources. They contain all their textures and link to no other file. The build does not use them |

## Rights

- **IBM Plex Mono** is under the SIL Open Font License 1.1. Every package includes [OFL.txt](Fonts/IBM-Plex-Mono/OFL.txt).
- **The three oxygen warnings** (`P01-Step3/Audio/Helmet-*.wav`) were made with Microsoft Zira Desktop 11.0, the Windows text-to-speech voice. The director accepted them for prototypes on 17 December 2026. The rights for commercial use are unresolved: get permission or replace the voice before any commercial release.
