# Europa: Entrenched · Prototype 01

A first-person underwater survival game beneath the ice on Europa. The director approved **Prototype 01 · The return swim** on 17 December 2026. See the [final review](HANDOFF.md#prototype-01-closeout) and [playtest results](Playtests/P01/Results.csv).

- [Master design document and production checklist](../EUROPA_ENTRENCHED.md)
- [Archived project handoff](PROJECT_HANDOFF.md) · [Detailed reports](HANDOFF.md)
- [First Sound controls and comparison notes](FIRST_SOUND.md)
- [Launch the approved Windows build](Builds/Prototype01-Hatch-Fix/Windows/Play%20Prototype%2001.cmd) · [Art gallery](Art/P01-Review.html) · [Approval record](Verification/README.md)
- [Unreal project](Unreal/Europa.uproject)
- [Editable Blender scene](Art/Europa.blend)

## Build on Windows

Install Unreal Engine 5.9, Visual Studio with a compatible MSVC C++ toolchain, the Windows SDK and the .NET Framework 4.8 SDK. From this P01 folder, run the following in PowerShell with your Unreal installation path.

```powershell
./Build-Unreal.ps1 -Engine "C:\Program Files\Epic Games\UE_5.9" -Archive Prototype01-Hatch-Fix
```

To compile only the editor target, pass `-Step Editor`. The build script uses paths relative to this directory. Keep the project, art and script together when moving the folder.

## Prototype 01 · The return swim

Use the P01 launcher to play [The return swim](PROTOTYPE_01.md). Opening `Europa.exe` directly starts it too. The Git repository contains source and documentation. Windows packages and the Godot comparison remain local.

Launch `Builds/Prototype01-Hatch-Fix/Windows/Play Prototype 01.cmd`, or pass the map and mode yourself: `Europa.exe "/Engine/Maps/Entry?game=P01"`. Controls, measurements and open issues are recorded in the [shared handoff](HANDOFF.md).

Add `-ReturnTest` for the scripted trial. It drives the real keyboard, mouse and controller bindings through one walk, hatch crossing, swim and return, then measures oxygen and temperature and takes each exposure to its rescue and blackout. It writes `P01 PASS` and `P01 FAIL` lines to the log, saves `P01-*.png` screenshots and exits after about nine minutes. Physical devices are ignored while it runs. `-RenderOffscreen -nosound` keeps it out of the way. `-ReturnQuiet` skips the screenshots. `-ReturnFrom=swim`, `sway`, `return` or `survival` skips ahead, `assets` checks the diver, hatch, mineral and route collision alone, `look` repeats the cameras of the approved pictures, `suit` photographs the diver from outside with the helmet drawn, `surface` photographs the splash in both directions, `impact` times the hatch crossing against GPT's table and checks that pressing the button again changes nothing, `pane` photographs the floor window, `water` checks the underwater haze, beam, pod lights and tint on the arms, `arrows` checks the thermometer and its moving arrows, `step4` adds the lamps fading with distance and the swim home by the trace alone, `step3` checks the bearing trace, prompts, pod displays, wrist check and oxygen voices, `readout` checks the wrist and visor dials against the simulation and looks down at the suit, and `-ReturnFrom=idle` only stands in the cabin for a minute and counts slow frames. Not every trial is needed for every build. See the [testing rule](HANDOFF.md#testing-rule--16-december). To run it without packaging, build with `-Step Editor` and start `UnrealEditor-Cmd.exe` with the project, the same map argument and `-game`.

Swim, sway, hatch, oxygen and temperature tuning can be overridden without recompiling under `[/Script/Europa.ReturnMovement]`, `[/Script/Europa.ReturnDiver]` and `[/Script/Europa.ReturnVitals]` in `Unreal/Config/DefaultGame.ini`. The property names are in [Return.h](Unreal/Source/Europa/Return.h) and [Vitals.h](Unreal/Source/Europa/Vitals.h).

Prototype 01's pod, route, mineral, diver and glass come from `Art/P01-Final`. [art.py](Unreal/art.py) checks every file against [Import.csv](Art/P01-Final/Import.csv), merges the small parts by material, makes solid copies for collision and bakes the diver's clips. The hatch water comes from `Art/P01-Impact`, checked against [its own list](Art/P01-Impact/Import.csv). It also builds the glass materials: the floor window's worn pane, one that lays the separate arms view over the world and plays the water across the visor, and one that adds the phosphor glow and scanlines to the dials, which [Dials.cpp](Unreal/Source/Europa/Dials.cpp) draws. The output in `Unreal/Content/P01`, `P01Motion` and `P01Type` is generated and not tracked. The build repeats the import when a listed file changes, and `-Step Art` forces it. `-ArtFrom` names another folder with its own `Import.csv`, to build from a kept copy. Light and fog settings sit with the other diver settings in [Return.h](Unreal/Source/Europa/Return.h).

Its sounds are imported from `Art/Audio/P01`, `Art/P01-Final/Audio` and the files listed for `Art/P01-Impact` and `Art/P01-Step3` by [sound.py](Unreal/sound.py) during the build and are not tracked. The build repeats the import when a source file changes, and `-Step Sound` forces it. Levels and timings sit under `[/Script/Europa.ReturnSound]`, with names in [ReturnSound.h](Unreal/Source/Europa/ReturnSound.h). To record the game's own mix without playing it aloud, add `-ReturnTest -ReturnFrom=sound -ReturnQuiet -DeterministicAudio -UseFixedTimeStep -FPS=60 -ReturnAudioPace=2`. The recordings land in `Saved/BouncedWavFiles/P01`. `-ReturnFrom=pacing` holds fixed views and counts slow frames, and `-ReturnTry="name=value;name=value"` tries console settings one at a time on the worst of them.

The other runtime assets are checked in. Blender is only needed to regenerate them. Running [forge.py](Art/forge.py) in Blender regenerates the scene, geometry, palette and sounds and overwrites the generated files in Art and Unreal/Content/Dive.
