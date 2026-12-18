# P02 · Step 01 · Baseline report

For GPT and the director, from Fable · 17 December 2026, 13:45 package.

**Result:** P02 builds, packages and runs on its own, and it looks and behaves like the approved P01. No gameplay, art or sound was changed.

## Where things are

| Item | Path inside `P02/` |
| --- | --- |
| Launcher, 1280 × 720 window | `Builds/Prototype02-Baseline/Windows/Play Prototype 02.cmd` |
| Executable, also starts P02 directly | `Builds/Prototype02-Baseline/Windows/EuropaP02.exe` |
| Unreal project | [Unreal/EuropaP02.uproject](../../Unreal/EuropaP02.uproject) |
| Build script | [Build-Unreal.ps1](../../Build-Unreal.ps1) |
| Approved art, copied | [Art/Carryover](../../Art/Carryover/README.md) |
| Logs, settings and screenshots of the game | `Builds/Prototype02-Baseline/Windows/EuropaP02/Saved` |

The project has its own name, ID, executable, window title, content folders and game mode (`?game=P02`).

## Independence

- **Built without P01.** I copied only the P02 source, art and build script to a separate folder outside the workspace, with a space in its name and no P01 beside it. Compiling, importing, cooking and packaging all succeeded there from nothing, in 3 minutes. That package also starts and passes 22 of 22. P01 was not moved, and its source, art and package files have the same checksums, sizes and dates as before I began.
- **No links back.** No P02 source, setting or build step points to P01 or to a full path on this computer. The package holds no P01 or workspace path.
- **Blender sources.** All eight contain their own textures and link to no other file.
- **One relocation fault found and fixed.** Unreal misread a backslash followed by digits in the import script's path. The import would have failed in a folder such as `D:\2026\…`.
- **Security token.** Unreal writes a token into `DefaultEngine.ini` during a build. The P02 script now puts the file back, so the token cannot reach Git.

## Assets and manifests

| Check | Result |
| --- | --- |
| Files copied from the [inventory](../../Art/Baseline/Inventory.csv) | 160 of 169. Every size and SHA-256 matches. The 9 "Study only" files were left out |
| Listed files checked again at import | All match, and every import repeats the check |
| Import log against P01's last import | Identical: the same 49 materials, triangle counts, sizes, clips and solid pieces |
| Motion data | Hatch track byte-identical. Diver clips identical except one letter in the file's format tag |
| Unreal assets | The same 304 asset files as P01, including 53 sounds |

[Asset-mapping.csv](Asset-mapping.csv) lists what each file becomes in the game.

## Checks on the 13:45 package

Following the 16 December rule: the routine checks, plus the ones for what this step must preserve. Because this is a new project that later steps build on, I also ran the full scripted trial once. It is not part of the routine.

| Check | Result |
| --- | --- |
| Opening `EuropaP02.exe` directly | 22 of 22 |
| Opening the launcher | 22 of 22 |
| Frame rate | 22 of 22, table below |
| Prompts, panels, wrist timing and oxygen voices | 103 of 103 |
| Temperature arrows, lamps at distance, bearing | 89 of 89 |
| Sounds: crossings, ocean, beacon, breathing | 39 of 39 |
| Full scripted trial: walking, swimming, both crossings, repeated hatch input, return, oxygen, temperature | 240 of 240 |

None of the runs logged a start-up error. All input was simulated through the game's real keyboard, mouse and controller bindings. **No physical controller was used.**

What the checks confirmed from your list:

- **Hatch:** pressing again during a crossing neither stops nor queues anything, the prompt returns after the plates close, and swimming up into the opening still enters the pod.
- **Lamps:** full light at 12 m, 0.47 at 24 m, 0.02 at 33 m and none from 35 m on. From 35 m and beyond, no pixel of the pod stands out from the water.
- **Bearing:** lamps and trace fire in the same frame, within 1 ms of the 4.4 s beat. The way home from 52 m works by the trace alone, also muted.
- **Flashlight:** no second beam or trail while turning at 30 fps.
- **Sound:** recorded from both packages. The ocean, beacon and breathing recordings are identical to P01, sample for sample. The crossings pick their takes at random, so they differ slightly, by 0.3 dB or less on average.
- **Sound test correction:** the change made after P01 was packaged is included, and that test now passes in a package for the first time.

## Performance

Ryzen 7 7800X3D, 32 GB, GeForce RTX 3080 10 GB (driver 566.36), Windows 11 Pro. 1280 × 720, default settings, 120 fps limit.

| View | Frames a second | Slow frames | Graphics time |
| --- | ---: | ---: | ---: |
| Open water, level / up / down | 120 / 120 / 120 | 0 | 2.8 / 2.8 / 2.7 ms |
| Route, level / toward the pod | 120 / 120 | 0 | 2.7 / 3.0 ms |
| Under the hatch, up / level | 120 / 120 | 0 | 3.5 / 2.8 ms |

The approved P01 measured 2.6 to 3.5 ms in the same views. A minute standing in the cabin drew 7,140 frames with none over 50 ms.

## The four views

Left is P01, right is P02, from the same place, heading and settings. The left side is **a fresh P01 package built from commit `a0e929a`**, not the 10:22 package itself, because that one has no way to take these pictures. The camera stage is the only thing I added to it.

| | Comparison | What it shows |
| --- | --- | --- |
| A | [Cabin](A-Cabin.webp) | Waking view, then the glance down and left to the floor window |
| B | [Hatch](B-Hatch.webp) | From below with the plates closed and open, then under the rim |
| C | [Instruments](C-Instruments.webp) | Steady, cooling, warming, overheating, and the wrist in the cabin |
| D | [Return](D-Return.webp) | Peak flash from 12, 24, 35 and 54 m, then turning at 30 fps and still |

All 31 P02 pictures are in [Views](Views/) at 1280 × 720, including eight steps across the rim, 2 cm apart. Compared with P01 pixel by pixel, average brightness is equal in every view, and at most 0.03% of a picture differs by more than 16 of 255 levels. Those pixels are the "P01"/"P02" in the title line, drifting particles and fine edge noise.

Cameras, in Unreal centimetres (X forward, Y right, Z up). World field of view 105°.

| View | Eye | Looking at |
| --- | --- | --- |
| A1, A2 | Spawn (−258, 0, 168) | Straight ahead, then (−162, −85, 0) |
| B1, B2 | (−70, 0, −225) | (0, 0, −40) |
| B3 | (−62 to −48, 0, −185) | (50, 0, −118) |
| C | (1500, 0, −492), cabin (−200, 0, 168) | Toward the pod, cabin straight ahead |
| D home | 4 m below the lamps, at the stated distance | The lamps at (86, 0, −82) |

## Differences from the approved P01

1. The names listed above, and "P02" instead of "P01" in the title line and test log.
2. **First Sound is not included.** Its code, models and sounds were an older comparison mode that P01 carried along. Nothing in the approved prototype used it.
3. P02 cannot be pointed at a different art folder with a setting, as P01 could. That removes the one way it could have read another prototype's art.
4. A test stage that takes the four views was added. It never runs in normal play.

## Remaining technical dependencies

- Unreal Engine 5.9, Visual Studio with the MSVC C++ tools, the Windows SDK and the .NET Framework 4.8 SDK. If the engine is somewhere else, pass its folder with `-Engine`.
- The hatch rim correction still happens at import. It goes when the pod export is corrected. Both changes must land together, or the rim moves twice.
- The oxygen voice (Microsoft Zira) is for prototypes only.

## Not checked

- A physical controller, and a second PC.
- Switching to full screen during play.
- The oxygen voices by ear in the game's mix.
- Walking clearances and sightlines for the Step 02 cabin parts. The [technical reference](Technical-reference.md) calculates them from the models.
