# Europa: Entrenched · First Sound

Two Windows x64 trials of the same short swim. These are local graphics and traversal studies. The demo does not advance the campaign or simulate oxygen, temperature or death.

**Repository scope.** Only the Unreal trial is maintained here. The Godot project, launchers and packaged games referenced below are local comparison files. See the [build instructions](README.md) to recreate the Unreal executable.

## Play

The [Godot launcher](../Builds/Play%20Godot.cmd) remains available locally. The separate Unreal comparison package was retired after P01.

- **Godot 4.7.2 Forward+** — open [Builds/Godot/Europa.exe](../Builds/Godot/Europa.exe).
- **Unreal Engine 5.9** — launch `Builds/Prototype01-Hatch-Fix/Windows/Europa.exe` with `"/Engine/Maps/Entry?game=/Script/Europa.DiveMode"` to select First Sound. Opening the executable directly starts P01.
- Keep each executable next to all of its companion files. Use headphones and keep the display brightness and volume unchanged between runs.

| Action | Keyboard and mouse | Xbox-style controller |
| --- | --- | --- |
| Look | Mouse | Right stick |
| Swim, steer and reverse | W A S D | Left stick |
| Ascend / descend | Space / left Ctrl | A / B |
| Swim faster | Hold left Shift | Hold RB |
| Toggle lamp | F | X |
| Show instruments | Tab | View |
| Return to start | R | Y |
| Exit | Esc | Menu |

## Two passes

1. **Listen.** Leave the open hatch. Swim straight and look down as the shelf ends, about 14 m out. Stop and listen, then turn toward the orange hatch ring. Swim back through it. How far from home did you feel? Which sounds seemed to come from outside?
2. **Stress the route.** Reset and turn on the instruments. Keep near the central axis at the starting height. Watch for the swimmer roughly 30–41 m out, slightly below you. Try sweeping the lamp across the ice, then switch it off. Sprint to the far boundary at 145 m. Turn around and check for a hitch or a sudden change in the terrain on the return.

This test corridor has invisible limits. The pod remains loaded. Six terrain sections share a 27 m spacing, a 54 m load distance and a 61 m unload distance. The illuminated organisms mark the direction of travel. There is no score or end screen. Reset to repeat the sound sequence.

## Review sheet

Run at the same resolution and repeat once after shaders and resources have warmed. The FPS overlays are a convenience, with different sampling windows. Use frame captures or a common measurement tool for quantitative comparisons.

| Observation | Godot | Unreal |
| --- | --- | --- |
| Visibility in the pod and at the shelf | | |
| Flashlight edge, shadow clarity and particle motion | | |
| How easily the orange hatch can be found on return | | |
| Direction and distance of the call | | |
| Movement, mouse and controller feel | | |
| Worst visible hitch when a sector appears or disappears | | |
| Any visual artifact or unexpected collision | | |
| Which moment made you want to go farther? | | |

## Scope and reproduction

The geometry and mono source recordings are identical. The engines use their own fog, tone mapping, lights, collision and audio mixers. The scene uses authored Blender mesh groups and animated fins. It is a small art study with simplified materials. The two sector loaders exercise local loading and unloading. Godot requests native scenes on a background thread. Unreal builds procedural mesh sections from the Blender streams. This does not benchmark World Partition, Nanite, Lumen or a finished open world.

The editable scene is [Art/Europa.blend](Art/Europa.blend). [Art/forge.py](Art/forge.py) regenerates the scene, raw triangle streams, palette and sounds from scratch in Blender 5.2.5. Regeneration overwrites the generated art, so keep manual edits separately.

- Godot project — [Godot/project.godot](../Godot/project.godot). From the workspace root after regenerating assets, run the console version of Godot with `--headless --path Godot --import`, then `--headless --path Godot --script bake.gd`, then `--headless --path Godot --export-release Windows`. Generate engine notices with `--headless --path Godot --script notices.gd`.
- Unreal project — [Unreal/Europa.uproject](Unreal/Europa.uproject). [Build-Unreal.ps1](Build-Unreal.ps1) uses the tracked assets in Unreal/Content/Dive, compiles the module, generates the surface material if missing and packages the game. Set `-Engine` to a different UE 5.9 installation root if needed. The level is populated at runtime.
- Route test — launch Godot with `--max-fps 60 -- --test-route` or Unreal with `"/Engine/Maps/Entry?game=/Script/Europa.DiveMode" -DiveTest`. Both automatically return to the pod and exit after about a minute.
