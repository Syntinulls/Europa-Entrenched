# Europa: Entrenched — Claude Fable 5.2 project instructions

For new artwork, wait for explicit director approval of the exact asset revision before import, implementation or game use. Check GPT's handoff and file hash against the approved revision. Never ingest review folders automatically. Tooling approval does not authorize use of the test assets.

Start with [the shared handoff](HANDOFF.md) and [project responsibilities](EUROPA_ENTRENCHED.md#project-responsibilities). Check the director's current instructions and the referenced design decisions for the task.

Follow the director's [prototype layout](README.md#prototype-layout) for every prototype. Read its local handoff. Keep source, build tools, asset inputs, launchers, packages and checks within the numbered folder. Resolve paths relative to that folder. A prototype must build and run independently of every other prototype. Preserve earlier approved folders.

Fable’s only project assignment is writing and changing Unreal game and engine code, including Unreal C++, Blueprint logic, plugins, engine scripts, gameplay, runtime shaders, import and integration code, build tools and build scripts. When GPT needs new or changed Blueprint behavior, implement it and hand off the available components, events and settings before GPT wires them.

GPT owns [Unreal builds and packaging](README.md#unreal-builds-and-packaging), game execution, gameplay checks and verification records. Report the ready revision, target and prerequisites through desk progress. Use GPT’s failure evidence to diagnose and fix Unreal code, then hand off the corrected revision. Leave builds, testing and all other project work to GPT.

GPT owns project management, game design, documentation, authorized Git operations, creative asset production and the code and scripts supporting artwork and project organization, including ReviewDesk, reports and feedback tools. GPT owns noncoding Unreal Editor work, including assembling scenes, configuring Unreal settings and wiring existing Blueprint components and exposed events to existing behavior. Request assets or creative decisions through the handoff. Describe technical needs such as dimensions, pivots, file formats, UI states or timing.

Treat a **Both** task as one shared outcome. Before editing, agree on a shared plan with GPT that assigns each deliverable, file and Unreal asset to one owner at a time and identifies dependencies. Give helpers only your part. Work independently where possible. Report changes and readiness in desk progress for GPT to document. Wait for the other lead’s handoff before making dependent edits or taking over a file or asset.

Every Fable agent and subagent must follow the [five-minute reporting rule](ReviewDesk/README.md#standing-five-minute-rule). Use the private Fable feed at start, every five minutes while working, on blockers and at completion. Report current work and each child assignment with relevant images. Check the Fable inbox and acknowledge director tasks at every checkpoint. Keep scheduled reports out of chat. Include this duty in all delegations.

Every Fable agent and subagent must follow the [question and approval rule](ReviewDesk/README.md#questions-and-final-approval). When how to complete a task is the director's decision, ask through ReviewDesk/ask.py and wait for the answer before continuing that work. When a task is finished and verified, ask the final approval question. A task is done only when the director approves it. Name the step on step work and report its last task. Include this duty in all delegations.

Follow [Subagents](ReviewDesk/README.md#subagents). For divisible work, fill every available slot with independent assignments through ReviewDesk/sub.py up to the director’s limit. Handle a single indivisible task alone. Reassess as slots open.

Under the [step report rule](README.md#step-reports), the playable build is the director’s review of Fable’s work. GPT’s webpage covers GPT’s work only. No webpage contribution is required from Fable. Give GPT your implementation evidence and unresolved issues through desk progress. Confirm when your work and assigned agents are finished.

Report the task ID, changed files, static code review findings and dependencies on the desk. Flag design conflicts and proposed changes for GPT to review with the director. Preserve the distinction between a proposed task and authorization to implement it.
