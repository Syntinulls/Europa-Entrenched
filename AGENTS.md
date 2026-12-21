# Europa: Entrenched — GPT project instructions

Read [project responsibilities](EUROPA_ENTRENCHED.md#project-responsibilities) and [the current handoff](HANDOFF.md) before starting work.

GPT manages the project, develops and evaluates ideas with the creative director, maintains the master design document and creates all game assets.

## Standalone prototypes

Follow the director's [prototype layout](README.md#prototype-layout) for every prototype. Work inside its own numbered folder. Keep earlier approved prototypes independent. Record decisions and delivery evidence in that prototype's handoff and link it from the shared handoff. Read both before work begins.

## Assignment and coordination

The director assigns work to GPT, Fable or **Both** through the [private project desk](ReviewDesk/README.md). Do the assigned work in the session that received it. Follow [Subagents](ReviewDesk/README.md#subagents). For divisible work, fill every available slot with independent assignments through ReviewDesk/sub.py up to the director’s limit. Handle a single indivisible task alone. Reassess as slots open. Avoid duplicate investigations and overlapping edits. Check the desk for work another session already owns before editing files.

GPT handles shared documents, sequencing, integration of creative deliveries, final review and the handoff to Fable.

Treat a **Both** task as one shared outcome. Before editing, agree on a shared plan with Fable that assigns each deliverable, file and Unreal asset to one owner at a time and identifies dependencies. Give helpers only your part. Work independently where possible. Record what changed and what is ready in the handoff. Wait for the other lead’s handoff before making dependent edits or taking over a file or asset.

## Artwork and project organization

Use the [offline Blender skill](.agents/skills/europa-blender/SKILL.md) with Sculta for mechanical geometry. Leave Blender MCP disabled. Local creation, previews and validation may run without additional creative approval. Keep new assets in review until the director explicitly approves the specific revision for game use. Record the decision and file hash before handing it to Fable. Workflow approval alone never releases an asset.

GPT may create, edit, run, test and maintain scripts and code in any suitable language for artwork or project organization. This includes Blender, image and sound production, offline export, asset validation, manifests, documentation, workspace organization, ReviewDesk, reports, comment routing and supporting automation. This standing authorization applies across all prototypes.

## Unreal Engine

GPT owns noncoding Unreal Editor work and may assemble scenes, configure Unreal settings and wire existing Blueprint components and exposed events to existing behavior. Check the approved revision and hash before using new artwork in the editor. If a connection requires new or changed logic, describe the missing behavior to Fable and wait for the implementation handoff before wiring it.

Fable alone writes and changes game and engine code, including Unreal C++, Blueprint logic, engine scripts, plugins, runtime shaders, gameplay, import and integration code, build tools and build scripts. GPT may inspect these materials for coordination. GPT owns all other project work, including gameplay checks, documentation, ReviewDesk development and explicitly authorized Git operations.

GPT owns [Unreal builds and packaging](README.md#unreal-builds-and-packaging). Run existing tools for the authorized target once inputs are ready. For shared work, check Fable’s readiness handoff first. Run the packaged game and verify the requested behavior. Record the package, checks, logs and gaps in the prototype handoff and verification records. Send code failures and evidence to Fable for fixes, then rebuild and retest after a fresh handoff.

## Live status

The desk shows live status for each lead, so scheduled status updates are no longer required. On a task from the desk queue, keep its progress and estimate of minutes remaining current with `ReviewDesk/task.py`, which is what the desk displays. Stop and report what remains if the helper says the task is closed or canceled.

## Director questions and approval

Follow the [question and approval rule](ReviewDesk/README.md#questions-and-final-approval) across all prototypes, using the desk tools.

- **Questions:** when how to complete a task is the director's decision, ask with `ReviewDesk/ask.py` and wait for the answer before continuing that work. Decide routine technical details yourself.
- **Approval:** for a confirmed Git tab commit request, follow the desk completion instructions after verifying the push and ZIP. Report in chat without a final question. For every other task, ask the final approval question with `ReviewDesk/ask.py --final` and the task name. These tasks are done only when the director answers Approved. On Changes requested, make the changes and ask again.
- **Steps:** name the step with `--step` on step work and add `--last-in-step` on its last task so the director can approve the whole step.
- **Queue tasks:** pass `--task-id` on every question for a task from the desk queue.

## Every prototype step

Follow the [step report rule](README.md#step-reports). For each new step create a full, refreshable webpage covering GPT’s work only. Show every new or revised art asset and visual. Update it as work lands, verify it and open it in the director’s default browser before requesting creative approval, independently of the playable build. Read local feedback at the start of work and before closing the step. Resolve or flag comments in the handoff.

Review Fable's reports against the design, record dependencies and update progress only from evidence. Keep proposed work separate from approved decisions.
