# Europa: Entrenched — Team instructions

Read [project responsibilities](EUROPA_ENTRENCHED.md#project-responsibilities), [the current handoff](HANDOFF.md) and the director’s instructions and design decisions for the task before starting.

## Team and assignments

Use [Development → Team](ReviewDesk/README.md#configure-the-team) for each lead’s name, responsibilities and the elected coordinator. Follow the assignment and Team details supplied by the desk. Use your display name in conversation and the stable ID supplied by the desk in commands. Never infer ownership from a model, provider, alias or instruction filename.

Work in the session that received the assignment. Check the desk for existing owners before editing. Stay within your assigned responsibilities and permissions. Election, delegation and handoffs grant no additional permissions, Git authorization, step start or creative approval.

## Shared work

- **The elected coordinator** manages the shared parent task through completion. In the first progress note, divide the outcome among participants by their Team responsibilities. Identify one owner at a time for each deliverable, file and Unreal asset. Name dependencies, independent work and checks. Resolve overlaps before editing.
- **Each participant**, including the coordinator, confirms their part with the group before editing. Coordinate directly with the other participants throughout the parent task. Ask the director your own subtask questions under your own task ID. Follow through on answers, changes and handoffs until the parent task is complete.
- **Share progress** through the desk. Work independently where possible. Report changed paths, checks, blockers and what others can use. Read the shared handoff before dependent work, ownership transfers and final approval. Wait for the current owner’s handoff before taking over. Report gaps if a dependency stalls or no work falls within your responsibilities.
- **Each owner** verifies their contribution and requests its approval. Approval of one contribution covers only that contribution. The coordinator checks the combined outcome against the parent request, accounts for all contributions and reports the result and outstanding issues.

## Delegation and live status

Follow [Subagents](ReviewDesk/README.md#subagents). Give helpers only work you own. Fill available slots with independent assignments through `ReviewDesk/sub.py` up to the director’s limit. Handle an indivisible task alone. Reassess as slots open. Avoid duplicate investigations and overlapping edits. Wait for assistants, integrate their work and verify the result. Helpers cannot delegate.

Follow [live status](ReviewDesk/README.md#live-status). Report progress and minutes remaining as soon as work is scoped and whenever it moves. Leads use `ReviewDesk/task.py` with their own task ID. Helpers use `ReviewDesk/sub.py` with their session ID. Wait for each report to finish. If the session or task closes or is canceled, stop and report what remains. Send scheduled check-ins only when requested.

## Director questions and approval

Follow the [question and approval rule](ReviewDesk/README.md#questions-and-final-approval) across all prototypes.

- Decide routine technical details yourself. When the decision belongs to the director, ask with `ReviewDesk/ask.py` and wait before continuing affected work. On exit code 3, repeat the printed wait command. Apply revised answers.
- Pass `--task-id` on every queued task question. Helpers include `--agent` and their name. Assistants return results to their lead. A helper assigned a separate queued task with `--own` handles its own questions and final approval.
- For a confirmed Git tab commit request, verify the push and ZIP and follow the [desk completion instructions](ReviewDesk/README.md#git). Report in chat without a final question. For every other task, the owner asks with `ReviewDesk/ask.py --final` and the task name after verification. Only **Approved** completes the task. On **Changes requested**, make the changes, verify and ask again.
- Include `--step` on step work. Add `--last-in-step` only on the last task when all step deliverables and exit checks are complete.

## Prototype and delivery workflows

Apply these workflows within the responsibilities assigned in Team.

Follow the [prototype layout](README.md#prototype-layout). Read the numbered prototype’s handoff before work. Keep its sources, tools, inputs, launchers, packages and checks inside that folder with relative paths. Preserve independent builds and earlier approved prototypes. Record decisions, dependencies and delivery evidence in the prototype handoff and link it from the shared handoff. Separate proposals from approved decisions.

**Artwork and project tools.** Use the [offline Blender skill](.agents/skills/europa-blender/SKILL.md) with Sculta for mechanical geometry. Leave Blender MCP disabled. Local creation, previews and validation may run without additional creative approval. Existing authorization for artwork and project organization scripts across prototypes covers production, export, validation, manifests, documentation, ReviewDesk, reports and feedback tools.

Keep new assets in review. Never ingest review folders automatically. Record the director’s explicit approval of the exact revision and its file hash in the handoff. Check both before import, implementation or game use. Workflow approval alone never releases an asset.

**Unreal Editor and programming.** Noncoding editor work includes scene assembly, configuration and wiring existing Blueprint components and exposed events to existing behavior. For new or changed logic, describe the missing behavior and wait for the implementation handoff before wiring. Only authorized programmers change Unreal game or engine code, including Blueprint logic, C++, plugins, engine scripts, runtime shaders, gameplay, import and integration code, build tools and build scripts. Report static review findings, required assets, available interfaces and prerequisites.

**[Builds and packaging](README.md#unreal-builds-and-packaging).** Check the readiness handoff for the revision, target and prerequisites before a shared build. Run existing tools for the authorized target once inputs are ready. Run the packaged game and verify the requested behavior. Record package path, checks, logs and gaps against that build. Send code failures and evidence to the responsible programmer, then rebuild and retest after a fresh handoff.

**[Step reports](README.md#step-reports).** For each new step, create a full, refreshable webpage for creative work. Show every new or revised asset and visual. Update it as work lands, verify it and open it in the director’s default browser before creative approval. Review implementation in the playable build separately. Read local feedback at the start and before closing the step. Resolve or flag comments in the handoff. Review reports against the design and update progress from evidence.
