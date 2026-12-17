# Europa: Entrenched

[Prototype 01 · The return swim](P01/README.md) is the approved Windows prototype. Its source, artwork, build instructions, playtests and evidence live under `P01/`. The local build and ZIP travel with that folder and stay out of Git.

- [Play P01 locally](P01/Builds/Prototype01-Art/Windows/Play%20Prototype%2001.cmd)
- [Browse the art and sound gallery](P01/Art/P01-Review.html)
- [Read the shared design document](EUROPA_ENTRENCHED.md) or [view the world maps](Maps/)
- [Review the project handoff](HANDOFF.md)
- [Compare the original Godot test](FIRST_SOUND.md)

Open the [Unreal project](P01/Unreal/Europa.uproject) from its new location. Run prototype build commands from `P01/`. The Godot project and its local launcher retain their original paths.

## Prototype layout

**Director decision · 17 December 2026.** Give every prototype its own top-level folder, named `P01/`, `P02/` and so on. Create a folder when work on that prototype is authorized. Keep the shared design document, project instructions, handoff index, world maps and Godot comparison at workspace level.

| Inside each prototype | Contents |
| --- | --- |
| `README.md`, `PROTOTYPE_NN.md`, `HANDOFF.md` | Launch and build instructions, scope, decisions, results and open issues |
| `Unreal/`, `Build-Unreal.ps1` | Project and build tools |
| `Art/` | Editable sources, exports, manifests, licenses and reviews grouped by purpose |
| `Playtests/` | Player rubric and results |
| `Verification/Approved/` | Current reference evidence with a summary in `Verification/README.md` |
| `Builds/` | Local playable package and verified ZIP |

Include the assets and tools each prototype needs inside its own folder. Avoid dependencies on sibling prototypes. Keep temporary reports and generated files local. At closeout, retain the approved package, checksum, test scope, waivers, remaining issues and required production inputs. Retire superseded exports once their replacements are confirmed. Approval stays with the exact recorded version.
