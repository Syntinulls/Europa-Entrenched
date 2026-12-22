# Europa: Entrenched

[Private project desk](http://127.0.0.1:48732/) · [Open Desk.cmd](ReviewDesk/Open%20Desk.cmd) · [Live status](ReviewDesk/README.md#live-status)

Use the names and responsibilities recorded for the assignment in [Team](ReviewDesk/README.md#configure-the-team). On shared work the elected coordinator manages the parent task. Each participant coordinates their own subtask through completion, asks the director questions about it and requests final approval for their contribution. See [project responsibilities](EUROPA_ENTRENCHED.md#project-responsibilities).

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
| `Reports/Step-NN/` | Refreshable art review for each step, with local feedback and review tools under `Reports/` |
| `Playtests/` | Player rubric and results |
| `Verification/Approved/` | Current reference evidence with a summary in `Verification/README.md` |
| `Builds/` | Local playable package and verified ZIP |

Include the assets and tools each prototype needs inside its own folder. Avoid dependencies on sibling prototypes. Keep temporary reports and generated files local. At closeout, retain the approved package, checksum, test scope, waivers, remaining issues and required production inputs. Retire superseded exports once their replacements are confirmed. Approval stays with the exact recorded version.

## Unreal builds and packaging

The build and verification owner handles Unreal builds, packaging, gameplay checks and verification records. Only the Unreal programming owner writes and changes game and engine code, build tools and build scripts.

1. On shared work, the Unreal programming owner identifies the revision and hands it off to the build owner as ready to build. A director request to build an existing revision can use its recorded handoff without starting another session.
2. The build owner runs the prototype’s existing tools for the authorized target once inputs are ready. The build owner checks the output and records the package identifier and logs.
3. The verification owner runs the game, verifies runtime behavior and records results against that artifact in the prototype handoff and verification records. For build or gameplay failures requiring code changes, send evidence to the Unreal programming owner and wait for the corrected revision before rebuilding and retesting.

## Step reports

**For every new step of every prototype, the art owner creates a full review webpage covering only the team’s creative deliveries.** The director reviews engine work in the playable build. No separate webpage or engine section is required. Keep package details, checks and issues in verification records and handoffs.

1. At step start the art owner creates `Pnn/Reports/Step-NN/index.html`, links it from the prototype handoff and keeps the address stable. Update the page as work lands. Label proposals separately from delivered work.
2. Show every new or revised art asset and visual directly on the page, grouped by feature. Include full-size views for detail, playable previews for animation and sound, and interactive studies where applicable. Give each feature a stable identifier, a short description of changes and a comment form with review history.
3. Submit saves the feature, revision and comment locally before immediately requesting a separate read-only Codex review. Show the response or a recoverable failure beside the feature. The art owner checks saved comments when resuming work and before closing the step. Route accepted changes to the appropriate owner. Comments and automated responses never grant approval.
4. When the creative work is ready, check the page against the step’s creative deliveries, test the previews and flag unresolved issues. Mark the revision awaiting director approval and open the live page in the director’s default browser before requesting creative approval. Do this for each revision, even if a draft was already opened. Proceed independently of the build schedule. If launch is blocked, provide the local link and reason.
5. Record creative approval against the reviewed revision. Only the director can approve the whole step. Keep the page and evidence with its prototype and private feedback outside Git by default. Follow the [local report workflow](P02/Reports/README.md).
