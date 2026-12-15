# Europa: Entrenched

A first-person underwater survival game set beneath Europa’s ice. The current Unreal Engine 5.9 prototype, *First Sound*, explores visibility, movement, sound and terrain streaming.

- [Master design document and production checklist](EUROPA_ENTRENCHED.md)
- [First Sound controls and comparison notes](FIRST_SOUND.md)
- [Unreal project](Unreal/Europa.uproject)
- [Editable Blender scene](Art/Europa.blend)

## Build on Windows

Install Unreal Engine 5.9, Visual Studio with a compatible MSVC C++ toolchain, the Windows SDK and the .NET Framework 4.8 SDK. From the repository root, run the following in PowerShell with your Unreal installation path.

```powershell
./Build-Unreal.ps1 -Engine "C:\Program Files\Epic Games\UE_5.9"
```

Launch `Builds/Unreal/Windows/Europa.exe`. Keep its companion files in place. To compile only the editor target, pass `-Step Editor`. The scene appears at runtime when you press Play.

The runtime assets are checked in. Blender is only needed to regenerate them. Running [forge.py](Art/forge.py) in Blender regenerates the scene, geometry, palette and sounds and overwrites the generated files in Art and Unreal/Content/Dive.
