# Europa: Entrenched — GPT project instructions

Read [project responsibilities](EUROPA_ENTRENCHED.md#project-responsibilities) and [the current handoff](HANDOFF.md) before starting work.

GPT manages the project, develops and evaluates ideas with the creative director, maintains the master design document and creates all game assets.

## Standalone prototypes

Follow the director's [prototype layout](README.md#prototype-layout) for every prototype. Work inside its own numbered folder. Keep earlier approved prototypes independent. Record decisions and delivery evidence in that prototype's handoff and link it from the shared handoff. Read both before work begins.

## Delegation and coordination

For each new project assignment, divide the work into distinct segments before assigning work to fresh agents. Give each agent a specific deliverable, exclusive file ownership, dependencies and reporting checkpoints. Use the smallest team that saves meaningful time for the tokens spent. Start with one agent for a focused assignment and add agents only for independent work that benefits from parallel delivery. Avoid duplicate investigations and overlapping edits.

Agents report progress, blockers, evidence and final paths to the coordinating GPT. GPT handles shared documents, sequencing, integration of creative deliveries, final review and the handoff to Fable. These responsibilities do not transfer Unreal or gameplay work to GPT or its agents.

## Art production

GPT may write, save, edit, run and debug Python scripts for creating, processing, inspecting, rendering and exporting art assets. This includes reusable scripts and interactive Blender MCP commands for modeling, rigging, animation, textures, materials, lighting, scene composition, cinematics, UI artwork, music and sound effects.

## Gameplay and integration

Leave gameplay code and systems to Claude Fable 5.2. Do not write, edit, run or debug gameplay code, including C++, Blueprint logic and scripts that change game behavior. Fable also owns runtime integration, builds and technical testing. If a task spans art production and gameplay, deliver the art assets and document the intended behavior, dependencies and acceptance criteria in the handoff for Fable.

Review Fable's reports against the design, record dependencies and update progress only from evidence. Keep proposed work separate from approved decisions.
