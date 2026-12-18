# Europa: Entrenched

[Private project desk](http://127.0.0.1:48732/) · [Open Desk.cmd](ReviewDesk/Open%20Desk.cmd) · [Every agent's five-minute reporting rule](ReviewDesk/README.md#standing-five-minute-rule)

[Prototype 02 · The First Hour](P02/README.md) is in [Step 02 cabin review](P02/Reports/Step-02/index.html). [Review the eleven steps](P02/PROTOTYPE_02.md) and [owner assignments](P02/HANDOFF.md).

[Prototype 01 · The return swim](P01/README.md) is the approved Windows prototype. Its source, artwork, build instructions, playtests and evidence live under `P01/`. The local build and ZIP travel with that folder and stay out of Git.

- [Play P01 locally](P01/Builds/Prototype01-Hatch-Fix/Windows/Play%20Prototype%2001.cmd)
- [Browse the art and sound gallery](P01/Art/P01-Review.html)
- [Read the shared design document](EUROPA_ENTRENCHED.md) or [view the world maps](Maps/)
- [Review the project handoff](HANDOFF.md)
- [Compare the original Godot test](P01/FIRST_SOUND.md)

Open the [Unreal project](P01/Unreal/Europa.uproject) from its new location. Run prototype build commands from `P01/`. The Godot project and its local launcher retain their original paths.

## Prototype layout

**Director decision · 17 December 2026.** Give every prototype its own top-level folder, named `P01/`, `P02/` and so on. Create a folder when work on that prototype is authorized. Keep the private review desk, shared design document, project instructions, handoff index, world maps and Godot comparison at workspace level.

| Inside each prototype | Contents |
| --- | --- |
| `README.md`, `PROTOTYPE_NN.md`, `HANDOFF.md` | Launch and build instructions, scope, decisions, results and open issues |
| `Unreal/`, `Build-Unreal.ps1` | Project and build tools |
| `Art/` | Editable sources, exports, manifests, licenses and reviews grouped by purpose |
| `Reports/Step-NN/` | One refreshable feature report per step, with local feedback and review tools under `Reports/` |
| `Playtests/` | Player rubric and results |
| `Verification/Approved/` | Current reference evidence with a summary in `Verification/README.md` |
| `Builds/` | Local playable package and verified ZIP |

Include the assets and tools each prototype needs inside its own folder. Avoid dependencies on sibling prototypes. Keep temporary reports and generated files local. At closeout, retain the approved package, checksum, test scope, waivers, remaining issues and required production inputs. Retire superseded exports once their replacements are confirmed. Approval stays with the exact recorded version.

## Step reports

**Standing director rule for every step of every prototype.** The step report replaces the standalone gallery as the primary review surface. Keep existing galleries as supporting references.

1. At the start of each step GPT creates `Pnn/Reports/Step-NN/index.html`, links it from the prototype handoff and keeps the same address throughout revisions. Add work as it lands so refreshing the page shows the latest features. Distinguish proposals, delivered art, packaged behavior, verification and outstanding issues.
2. Give each feature a stable identifier, an explanation of what changed, a way to try it, available visual or audio evidence and a comment form with its review history. Fable and other agents supply their completion reports and evidence. GPT reconciles them with the design.
3. Submit saves the feature, revision and comment locally before immediately requesting a separate read-only Codex review. Show the response or a recoverable failure beside the feature. GPT checks saved comments when resuming work and before closing the step. Route accepted changes to the appropriate owner. Comments and automated responses never grant approval.
4. Once GPT, Fable and all assigned agents have finished their work, GPT verifies the page, marks the exact delivery as awaiting director approval and opens the live report in the director's default browser before approval, even if a draft was already opened. Report unresolved defects honestly. Repeat for revised deliveries. If browser launch is blocked, provide the local report link and reason.
5. Only the director accepts the step. Record that decision against the reviewed version. Keep the report and necessary evidence with its prototype. Keep private feedback outside Git by default. Use the [local report workflow](P02/Reports/README.md) as the pattern for future standalone prototypes.
