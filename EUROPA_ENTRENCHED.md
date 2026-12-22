# Europa: Entrenched

**Master design document and production checklist**

Revision 0.41 · 15 December 2026 · Prototype development

**Current engine** Unreal Engine 5.9 · PC · [Decision D08](#engine-comparison)

**Current milestone** M1 feasibility complete. The director approved [Prototype 01 · The return swim](P01/PROTOTYPE_01.md) on 17 December. [Prototype 02 · The First Hour](P02/PROTOTYPE_02.md) has reached Step 02 cabin review toward M2. [P01 closeout and carryover](P01/HANDOFF.md#prototype-01-closeout).

> You are the only person beneath Europa's ice. Your escape pod can keep you alive. Getting home means leaving its light behind.

## How to use this document

This is the source of truth for design decisions, outstanding work and release readiness. Start with the [design brief](#design-brief), review the [first decisions](#first-decisions), then work through the [milestones](#milestones). Use the [work register](#work-register) to track individual deliverables.

- **Confirmed** means the creative director has specified a direction. It says nothing about implementation progress.
- **Proposal** means a design or production suggestion awaiting review. All examples, targets and milestone boundaries below are proposals unless explicitly confirmed.
- **Open** means a decision is still needed. Record the answer and its consequences in the [decision log](#decision-log).
- An empty checkbox means outstanding work. Add **Active** or **Blocked** with a reason when appropriate. Check a box only when its acceptance condition has been met. Attach a link to the design, asset, build, test result or approval that demonstrates completion.
- Keep IDs stable. When a task grows, add child IDs such as SUR-02a. For deferred or cut work, record the decision and affected milestones so it cannot quietly disappear from scope.

### Project responsibilities

**The creative director** owns the vision and final design decisions, approves scope and release, and gives playtest feedback.

Use [Development → Team](ReviewDesk/README.md#configure-the-team) to identify each lead by name and responsibility. For shared work use the assignments and elected coordinator recorded when the request was sent. The roles below describe responsibilities that may be distributed across leads. A name, provider, model or coordinator designation grants no additional permissions. Existing tool permissions, Git authorization requirements and director approvals still apply.

- **Project management** is the director’s primary contact for planning, milestones, design, documentation, the register, ReviewDesk, project tools and explicitly authorized Git operations. The project owner evaluates new ideas against existing systems and recommends a direction to the director.
- **Art and design** covers every game asset, including Blender models, textures, materials, animation, environments, lighting, scene composition, effects, cinematics, UI, music and sound. The art owner presents creative deliveries in a [full webpage review](README.md#step-reports) for each new step and manages feature feedback. The director reviews engine work in the playable build. Leads assigned artwork or project organization may write, run, test and maintain code and scripts in any suitable language for those purposes.
- Only the **Unreal programming owner** writes and changes game and engine code, including Unreal C++, Blueprint logic, runtime shaders, gameplay scripts, plugins, import and integration code, build tools and build scripts. That owner reports code changes, dependencies and readiness to dependent owners through desk progress.

**[Unreal builds and packaging](README.md#unreal-builds-and-packaging).** The build owner runs existing tools for authorized builds. On shared work, the Unreal programming owner hands off the ready revision. The verification owner runs the packaged game, performs gameplay checks and records results and outstanding issues against the specific build. The verification owner sends failure evidence to the Unreal programming owner for code fixes and retests after a fresh handoff.

**Editor work.** The noncoding Unreal Editor owner may assemble scenes, configure Unreal settings and wire existing Blueprint components and exposed events to existing behavior in Unreal Editor. New or changed logic goes to the Unreal programming owner. All involved leads check the director’s approval and file hash for each new art revision before game use.

**Shared tasks.** The elected coordinator owns the shared parent task, agrees a plan with participants before edits and coordinates dependencies, integration and completion. Name one owner at a time for each deliverable, file and Unreal asset. Each participant coordinates their own subtask through completion, reports progress, asks the director their own questions and obtains approval for their contribution. Independent work can proceed in parallel. Wait for the owner’s handoff describing changes and readiness before making dependent edits or taking ownership.

Follow the desk’s [live status rules](ReviewDesk/README.md#live-status). Report progress and minutes remaining when scoping queued work and whenever it advances.

See [responsibilities and current work](HANDOFF.md) for examples and task status. Engine selection remains joint with the director. Supported PC operating systems, budget and release date remain open. Both technical trials are complete. Full production awaits scope review.

## Design brief

### Confirmed experience

*Europa: Entrenched* is a 3D, first-person, open-world underwater survival game with ambient horror. *Subnautica* is a reference for the relationship between exploration, discovery and survival. Europa's defining conditions are the ice overhead, the absence of daylight and the dependence on crude life support in a single surviving pod.

The player must survive long enough to find a way back through Europa's ice crust. The ocean is a fixed, hand-designed place. Its trenches, caves, crevasses and varied biomes should reward learning where things are and how they connect. The player gathers materials, crafts, builds, equips better gear, encounters alien flora and fauna, and must sometimes fight to survive.

### Opening and backstory

**The first image.** You wake battered and alone, crumpled on the floor of an escape pod. Alarms are blaring. Beyond the pod's lights, there is nothing to see.

**What happened before you woke up**

1. Humanity established a research station in orbit around Jupiter's moon Europa. Your scientific expedition was the first sent to breach the ice and enter the ocean below.
2. After weeks of drilling and constructing the scaffolding for an industrial elevator, the team broke through. The descent through the dark ice took hours.
3. At the bottom, the elevator stopped. Its lights swept out into open water. For a moment, your team saw what no human had ever seen.
4. The shaft creaked. Tremors shook the chamber. A strange, creature-like wail cut through the alarms.
5. You pried open the adjacent escape pod and turned to help the others. The main chamber ruptured and decompressed, sweeping the team and the contents of the room into the ocean. The pod doors slammed shut just in time to keep you inside.
6. The pod launched into the dark with you alone aboard. You are the expedition's sole survivor.

**Open narrative questions.** How much does the player remember at first? When do they experience the descent? What caused the tremors, and was the wail connected? What remains of the shaft? Can the orbital station hear you? The cause of the disaster and the fate of the station remain undecided.

### Design principles proposed for review

| Principle | Test during play |
| --- | --- |
| Darkness gives light meaning | The player can tell the pod's glow from living light and make a route choice before seeing the whole destination. |
| Survival changes the route | Cold and low oxygen sometimes call for different responses. The player can explain why they turned back. |
| Familiarity is a form of progress | On a second trip, the player recognizes a landmark, takes a shortcut or avoids a hazard through knowledge alone. |
| The ocean has a life of its own | An observed creature has a readable behavior even when it has no interest in the player. |
| Relief is temporary | Even when a shelter restores warmth and oxygen, the player still senses something beyond the walls. |
| Escape gives exploration direction | A major discovery changes what the player understands about reaching the ice or what they can do to get there. |

## First decisions

### Confirmed direction · 14 December 2026

| ID | Decision | Remaining design work |
| --- | --- | --- |
| D01 | Solo PC game with keyboard and mouse or controller. Multiplayer is outside this project’s launch scope. | Choose PC operating systems, hardware floor and storefronts. Revisit multiplayer only as a possible later update or separate game. |
| D02 | Required progression triggers a predetermined escape sequence through the ice layers. Sparse storytelling relies on what players see and hear. The ocean should feel larger than anything the story explains. | Explore the damaged shaft later. A separate discovery is the preferred escape route. Thermal vents and deep alien ruins are possible leads. Their role in the escape remains open. Decide the trigger, journey and final moment. |
| D03 | The first departure feels monumental through scale and implied proximity to something unseen. Very little happens. Relief upon return is brief. | Test how little sensory evidence is enough to make players wonder whether something is approaching. |
| D04 | Challenging from the outset, moderately punishing on standard difficulty. Death leaves no dropped inventory or corpse to loot. Plan additional difficulty modes later, potentially Hard and Ironman with permadeath. | See D43 for hybrid recovery. Set exact losses and save rules. A recurring gap in memory or perception, possibly connected to trauma, is an idea to explore. Keep its cause unresolved for now. |
| D05 | Survival depends equally on exploration, maintenance, building and combat. Neglect in each area has visible consequences that build over time. | Tune their importance over a series of trips. A quiet expedition can still be meaningful. |
| D06 | Target 15–20 hours for a fast first completion of required progression across roughly two weeks of repeat sessions. Optional routes and preparation can reduce difficulty. Aim for 5–30 minutes per expedition from the pod. | Measure direct and thorough playthroughs separately. Set the number of regions and trips from observed travel and preparation times. |
| D07 | Semi-realistic industrial science fiction. Advanced equipment shows crude construction and repairs. Bioluminescent flora and fauna, blind creatures and deep, distant wails define the ocean. | Use *After Earth*, *ARC Raiders* and *The Martian* as mood references. Approve original materials, silhouettes and sound studies. |

**D08 confirmed.** Use Unreal Engine 5.9 for ongoing development. See the [engine decision and comparison](#engine-comparison).

**D09 and D10 confirmed.** [Temperature and oxygen](#survival-and-the-escape-pod) interact through exertion. Sprinting can warm the player while consuming more of the oxygen needed to get home.

**D11–D13 confirmed.** [Restoring the pod](#restoring-the-pod) is the first objective. Internal panels count down to total shutdown. Later, small regional shelters extend the player’s reach.

### World scale and visibility

**Confirmed.** The handcrafted region extends from elevated shelves to the ocean floor, with caves, crevasses, trenches and heat vents. Full exploration requires progression through the game. Darkness dominates even late in the journey. New devices, vehicle capabilities, technologies, creatures and discoveries give the player ways to read or traverse parts of it. The art can imply detail beyond the light.

**D25–D29 confirmed.** The game takes place in [one isolated ocean basin](#d25--the-ocean-basin). Distance rewards vehicles, depth demands pressure protection, and travel across regions calls for different environmental specializations. The starting region deliberately reveals very little of the ocean’s biological and geological variety.

**D30 · Short sightlines — confirmed.** Visibility stays short throughout the game, even with the strongest late-game lights. Prioritize spatial streaming and close-range detail. Give distant levels of detail (LODs) a lower production priority.

**Proposed lighting test.** Sweep a vehicle lamp across a trench wall. The beam should reveal nearby surface detail while the bottom stays hidden. A luminous organism could trace a current without illuminating the space behind it. Repeat on every graphics preset to ensure lower settings preserve the same uncertainty.

### Survival dependencies to prototype

| Activity | Immediate benefit | Proposed consequence of repeated neglect |
| --- | --- | --- |
| Exploration | Locate new sources and safer passages | Nearby samples run low between replenishments. Familiar routes yield fewer materials per trip. |
| Maintenance | Repair damage and stock flashlight batteries | Unresolved damage reduces the number of usable shelters. A fading lamp makes the return harder. |
| Building | Establish recovery points beyond the pod | More of each distant trip goes to retracing the route and carrying supplies. |
| Combat | Drive persistent threats away from essential working areas | Repeatedly abandoning contested areas makes gathering and servicing remote sites riskier. |

Test a run that neglects each activity in turn. Players should notice the consequence, understand how to recover and have time to respond. Avoid a hidden neglect meter or a quota of fights. Check that pressure from one system cannot make the other three impossible to recover.

### Ordinary death and continuity

The [shutdown outcome](#shutdown-at-zero) follows its own difficulty rules, even if the player is away from the pod when time expires.

**D43 · Hybrid recovery — confirmed.** Every ordinary death increases Trauma, even if only slightly. After a blackout the player respawns with a mixture of retained and lost expedition progress. Some newly gathered items can disappear while injuries and other progress persist. Leave no drops or recoverable corpse. The player should notice the consequences yet question how much of the expedition happened.

**Proposed first test.** Wake at the last viable shelter. Preserve departure gear, completed repairs, discoveries and unresolved injuries. Keep spent supplies spent. Lose a predictable portion of newly gathered common cargo. Protect unique objectives and ensure lost repair materials can be reacquired before shutdown. Test a small increase to current Trauma on every death, reserving permanent increases for major events under D14. Avoid a second death immediately on waking.

**Open.** Set the loss rule, recovery vitals, elapsed time, shelter selection and save behavior. Decide what happens when a blackout coincides with shutdown. Test recoveries before the first filtration repair when both tanks may be empty.


## Play structure

### Proposed expedition loop

**Prepare → venture out → observe and gather → decide whether to push on → return or reach shelter → recover and improve → choose a new lead.**

The important decision happens on the outward trip. A player might have plenty of breathing time left but be too cold to cross a trench and swim back. They can mark the far wall, return to warm up, then come back prepared. If every trip ends because the same meter runs out first, revisit the costs and geography.

| Horizon | Player goal | Evidence of progress |
| --- | --- | --- |
| First minutes | Begin pod repairs | Read the shutdown countdown, identify the failing cells and find the supplies for The First Hour trip. |
| First outing | Explore the edge of the pod's light and bring something back | Recognize the return route and use a gathered material. |
| Opening expeditions | Prevent total shutdown | Restore fabrication, prepare for the descent and bring the last cell ingredient back from a Barrens cave. Fabricate and install the cells before time runs out. |
| Middle game | Connect biomes, develop shelter and investigate the disaster | Use a new route, piece of equipment or outpost to pursue a credible escape lead. |
| Late game | Assemble and execute an escape plan | Demonstrate mastery of survival, navigation, construction and encounters on the way through the ice. |

### Proposed first playable expedition

This is a small experiment to evaluate the premise. Its locations, mechanics and rewards are provisional.

1. Wake in the damaged pod. Check the failing cells and available air. Retrieve the scanner and flashlight and prepare the spare tank before departure. Look through the floor window.
2. Leave the hatch facing open ocean. Catch a single glimpse of a rock shelf falling away into darkness. Keep the true floor out of sight. Swim along the underside of the ice and leave space to look back at the shrinking pod.
3. Place a loose mineral sample within easy reach beneath the ice. On the way back, a low sound seems closer the second time. No visible source, pursuit, combat or explanatory dialogue.
4. Close the hatch. For a moment only breathing is audible. A faint vibration passes through the hull. The filtration panel is still dark. Use the recovered material for The First Hour.
5. On a later outing, compare the same cold passage before and after crafting insulation. Keep oxygen capacity fixed so the benefit is legible. Save the shaft investigation for later progression.
6. Repeat the crossing at a sprint. Compare the warmth gained and oxygen remaining at the far side. Place one oxygen-producing organism on a short detour and watch whether the player judges the return trip differently.

**Playtest questions.** Can players leave and return without coaching? Where did they hesitate? Ask what they thought happened before mentioning a creature. When did they feel safe, and how long did it last? On the later outing, can they explain why they reached farther?


## Milestones

The following gates are proposed. A milestone passes when its evidence has been reviewed. Dates and content counts follow a measured production estimate.

| Gate | Deliverable | Exit evidence |
| --- | --- | --- |
| M0 — Design agreement | Brief, audience, scope, survival rules, ending direction and production constraints | D01–D07 reviewed, minimum scope recorded, key risks named and permission to begin technical trials recorded. |
| M1 — Feasibility | Small playable expedition in Unreal | Engine selection is complete. Demonstrate swimming, dark-water visibility, pod recovery and two distinct survival pressures in a packaged Unreal build on target hardware. |
| M2 — Vertical slice | One short, representative region at intended quality | A fresh player can explore, gather, craft, build, face a predator, recover from failure and reload. Original final-quality art and audio demonstrate the production workflow. Measure time and cost per asset and region. |
| M3 — Production and alpha | Entire escape route playable | All required systems work together. Every planned region connects, critical resources are obtainable and a fresh save can reach the ending. Placeholders are inventoried. |
| M4 — Content complete and beta | All launch content integrated | Approved art, audio, story, settings and accessibility features are present. External playtest findings are triaged and remaining work is bounded. |
| M5 — Release candidate | Versioned distribution build | Release checklist passes on each supported configuration. Known issues, recovery plan and director approval are recorded against the exact build. |
| M6 — Launch and support | Published build and support process | Live install verified, support routes active, first issues triaged and project archived for patching. |

## Work register

Each entry describes work to finish and the evidence expected. The milestones above define when a representative implementation and full coverage are due.

### Planning and production

- [x] PLAN-01 — Record the director’s first seven decisions. See [D01–D07](#first-decisions).
- [ ] PLAN-06 — Confirm operating systems, hardware floor, session structure, content boundaries and which difficulty modes ship at launch.
- [ ] PLAN-02 — Set available hours, budget, tools, review cadence, hardware access and any outside needs such as voice talent, localization or test coverage. Identify who can supply each.
- [ ] PLAN-03 — Draw the minimum start-to-escape route. Classify features and content as launch essentials, optional within budget or deferred. Keep every confirmed pillar represented unless changed by the director.
- [ ] PLAN-04 — Estimate work by discipline and dependency. Reforecast after M2 using measured throughput, integration costs, testing and contingency. Set dates only after this review.
- [ ] PLAN-05 — Establish version control, large-file handling, naming, backup restoration, issue tracking and build numbering. Recover a working copy including Blender and audio sources from backup.

### Story, world logic and objectives

- [ ] NAR-01 — Storyboard waking, the earlier descent, rupture and launch. Decide which moments are playable, recalled or inferred. Verify the chronology remains clear when optional content is skipped.
- [ ] NAR-02 — Draw the station, bore, shaft, elevator chamber, pod and surrounding ocean in section. Explain the pressure transition, launch, survivable exit and reason immediate rescue is unavailable within the fiction.
- [ ] NAR-03 — Define the research mission, protagonist, lost team and station status. Decide what evidence survives, who made it and whether the player hears voices.
- [ ] NAR-04 — Decide what the wail means and what remains ambiguous. Map each reveal to a place, prerequisite and consequence. Avoid promising a creature encounter through sound unless intended.
- [ ] NAR-05 — Specify the escape method, required discoveries, final sequence, failure and retry, ending, credits and post-completion save behavior. Validate the story with discoveries made out of order.

### First-person movement and interaction

#### D37 · Swimming and exertion

**Confirmed.** Accelerate gradually, coast briefly on release and slow through water resistance. Follow the viewing direction when swimming forward. Keep a consistent sense of up with subtle banking through turns. Both ascent and descent are slower and more demanding than level swimming. Apply that cost consistently when looking up or down as well as when using dedicated vertical controls.

| Keyboard and mouse | Action |
| --- | --- |
| Mouse | Look and aim the swim direction |
| W / A / S / D | Forward, strafe left, backward, strafe right |
| Space / Ctrl | Ascend / descend independently of gaze |
| Shift | Accelerated swimming |

Support equivalent controller actions. The suit maintains neutral buoyancy at ordinary loads. Excess weight and suit type can change buoyancy. Leave the effect of damage open. Neutral buoyancy alone does not stop current drift.

Sustained exertion increases oxygen demand, body heat and breathing rate. Swimming efficiency gradually falls and takes a short time to recover. Convey effort through breathing and performance without a stamina bar. Keep routine exertion distinguishable from panic.

#### D38 · Body, visor and transitions

**Confirmed.** Model the full first-person body, including equipped suit, legs, fins, swimming arms, interacting hands and shadows. In water, frame the view with helmet edges. Limit persistent visor effects to frost, scratches, damage and displays integrated into the visor. Water runs off briefly during exit.

Use E or X to leave the pod through the bottom hatch. Return by interacting with the hatch or swimming up into the opening. Once a crossing begins, it always finishes. Hide the prompt and ignore additional hatch presses until the plates close 0.4 seconds after arrival. Never queue a second crossing. Upward swim entry remains available during plate closure. Change acoustics as the player emerges. Keep the diving helmet on during transitions. One tinted window carries the HUD. Give the projected markings and glass textures a shared, subtle concave curve concentrated near the corners. Keep the world view and central aim steady. Match the visor and wrist with green Panel Meter lettering, the oxygen arc and a continuous numberless bulb thermometer. Keep trend arrows fixed between the heat and snowflake symbols on the left. See the [P02 lens study](P02/Art/Cabin/TerminalStudies/Instruments/Review.html). In breathable air, including air caves, it slides along the inside of the shell and disappears into the crown. The frame stays fixed. The interior remains dark and the diver anonymous. The visor closes before submersion. Anchor the helmet to the collar through walking, crouching and swimming. Skip a separate chamber or pressure cycle. In dry spaces allow walking, sprinting, crouching, stepping over small obstacles, mantling and ladder climbing. The hatch animation needs no general jump action. Leave jumping out for now.

**Proposed interpretation of D22.** Keep the helmet assigned to its equipment slot during the animation so a full inventory cannot strand the player. Keep it sealed if the air is unsafe. Plan how to communicate critical warnings while the visor is off.

#### D39 · Underwater interactions

| Action | Confirmed behavior |
| --- | --- |
| Open inventory | Stop active swimming first. Residual movement and currents can still carry the player. The world, exposure and countdown continue while managing items. |
| Eat or take medication | Allowed underwater. |
| Swap handheld items | Allowed during ordinary movement. Block swapping during sprinting. |
| Gather resources | Allowed while moving. |

**D49 · First-person sway.** The visible body and held equipment respond to mouse movement. For Prototype 01, test the same response to controller look input. Let the hands and lamp trail a turn slightly and settle smoothly when it ends. Keep the camera, visor markings, targeting and interaction point steady relative to the player's aim. Try less movement during wrist checks and precise interactions. Offer reduced or disabled sway alongside motion comfort settings.

**Movement tests**

**15 December · Partial evidence.** The [first traversal report](P01/HANDOFF.md#mov-01-mov-02-and-mov-05--first-technical-delivery) supports continuing to SUR-09. All 58 scripted checks passed with temporary geometry and muted audio. Keep movement work open through uncoached play, physical controller checks, load and current tests and a visible body in the hatch. The [review](P01/HANDOFF.md#gpt-review-and-next-delivery) sets trial defaults.

- [ ] MOV-01 — Tune acceleration, braking, banking, vertical effort and recovery. Compare equal-distance level, vertical and steeply pitched swims on both input types. Test ordinary and excessive loads in still water and currents.
- [ ] MOV-02 — Test the bottom hatch and air cave transitions in both directions with a full pack and low oxygen. Check hands, visible body, visor, sound and breathing source. For the hatch, repeat single presses and bursts of E or X during transit and plate closure. Verify one completed crossing, no queued action or premature prompt, a sealed visor underwater and prompt recovery after closure. Check upward swim entry during closure separately.
- [ ] MOV-02a — Release swim input, open inventory while coasting and confirm drift and vitals continue. Test gathering in motion, underwater consumables and handheld swaps at normal and accelerated speeds.
- [ ] MOV-03 — Specify reach, selection, pickup, inspection, harvesting, tool use and feedback for failed interactions. A player can distinguish unreachable, unavailable and already collected objects.
- [ ] MOV-04 — Resolve disorientation, stuck positions, camera clipping, forced motion and interaction interruptions. Verify a safe recovery path after collisions and interrupted transitions.
- [ ] MOV-05 — Compare slow pans, quick reversals and abrupt stops with normal and reduced sway. Check aim, lamp alignment, wrist readability and clipping at the hatch with both inputs.

### Survival and the escape pod

#### D09 · Temperature

**Confirmed**

- Show body temperature on a continuous, numberless vertical thermometer. As hypothermia sets in, frost develops around the edges of the player's view.
- Each underwater region has a base temperature. The basin has distinct colder and warmer directions that continue underground. Caves, trenches and vent tunnels inherit the local baseline and can add local variations. Cold is the dominant threat. Rare hot passages require cooling.
- Suit insulation contributes an additive adjustment to the region's temperature. Its rating determines how much cold and heat it can protect against. Activities can raise or lower body temperature. Sprinting gradually warms the player.
- A makeshift warmer or heat shield can provide temporary protection using fuel gathered from seabed deposits or the ice. Sulfur is a candidate fuel. The resource, recipe and duration remain open.

- Body temperature gradually approaches a target. Insulation affects both the target temperature and the rate at which the body warms or cools. Other factors also modify that rate.

**Proposed model for the first test.** Calculate the target from local temperature, suit protection, activity and active devices. Apply the suit's cold or heat rating toward the comfortable range without overshooting it. Calculate the rate separately. Start by testing whether stronger insulation slows heat loss in cold water and heat gain in hot water.

**Open.** Which other factors affect the rate? Should insulation also slow recovery in warmer water? How should a suit heater affect recovery? What penalties follow the first frost warning? How does the player actively cool down, and what signals overheating? How cold does the damaged cabin get before repairs?

#### D10 · Oxygen

**Confirmed**

- Replenishing tank reserves requires a powered, functional oxygen filtration system. The pod cannot refill tanks until filtration is repaired. Power loss interrupts replenishment.
- Certain flora and fauna supply oxygen directly in small amounts. These encounters prolong an expedition. A player out in the ocean should still need to return to shelter for a full refill.
- Physical exertion increases oxygen use. Sprinting trades breathing reserves for gradual warmth. Larger tanks, improved equipment and vehicles extend the time a player can stay out.
- **Helmet warnings.** A robotic female voice announces “Oxygen low”, “Oxygen critical” and “Oxygen depleted”. A descending warning precedes low oxygen and a longer, more urgent sequence precedes critical oxygen. Preserve the visual equivalents for muted play. [P01 audio review](P01/HANDOFF.md#helmet-warning-studies) tracks the proposed timing.

**Proposed distinction for testing.** Treat entering a powered shelter as ending the current expedition. A vehicle can conserve tank oxygen while occupied or contribute a finite onboard reserve. Test how either option affects the need for remote shelters. Decide which constructed interiors qualify for full recovery and how vehicle reserves recharge.

**Open.** How does the player recognize and draw oxygen from a living source? What limits repeat use? How does a player judge the oxygen cost of returning through a cold passage? Does a powered interior fill the tank immediately or over time?

#### Restoring the pod

**D11 · Opening repairs and power — confirmed**

**Pod repair is the first objective.** The pod's internal panels display a live countdown to total shutdown. The player must restore the fabricator, craft replacement power cells and install them before the timer reaches zero. Installing the cells ends the countdown permanently. Temperature control and oxygen filtration each require their own repair.

**First playtest — 60 minutes.** The duration is provisional. Try a panel reading `TOTAL SHUTDOWN IN  01:00:00` beside the damaged cell status. After installation, replace it with `POWER STABLE` and keep any unresolved faults visible. Test whether players can recognize the deadline from the waking position and check it on every return.

**Proposed pacing.** Aim for a first-time player to secure power in 40–45 minutes across several short gathering trips. That leaves 15–20 minutes for orientation, a missed resource or an early retreat. Preserve time to stop and look into the depths on the first outing.

| System | At wake-up | After repair |
| --- | --- | --- |
| Power cells | Damaged cells provide temporary power. | Craft replacement cells at the fabricator and install them. The pod then has permanent power without routine refueling. |
| Fabricator | Broken. Supply the required hand-gathered materials directly to the unit for a manual repair. | The player operates it to craft cells, tools and supplies from gathered materials. |
| Environmental control | The cabin cannot maintain a neutral temperature. | A powered, functional system automatically maintains a neutral cabin temperature. Body temperature recovers gradually under D09. |
| Oxygen filtration | Tank refilling is unavailable. | Powered filtration replenishes oxygen tanks. The refill rate remains open. |

**D12 · Starting equipment and location — confirmed**

Only the starting suit is equipped. The emergency container holds food rations, water rations, one extra oxygen tank, a medical kit, a flashlight and a scanner. Flashlight batteries need replacement over time. The player gathers materials in the field and fabricates additional equipment.

The pod floats against the underside of the ice crust and cannot move. Ice blocks the space overhead. The player can leave laterally or descend into open water. There is very little walking room, with windows to the sides and beneath the player's feet. Keep the downward view clear when placing equipment.

**D13 · Shelters and lasting unease — confirmed**

The pod is the safest place available at the start. The player eventually outgrows it and establishes limited structures in distant regions for recovery and access to objectives. Building matters because of where the player can operate. Keep construction focused on escaping through the ice.

Structures and vehicles use self-replenishing cells. Damage can impair or destroy those cells, requiring the player to craft and install replacements. Working environmental systems automatically maintain neutral interior temperatures. Avoid a permanent power gauge or routine charging chores.

No refuge should feel completely safe. Carry the suggestion of an unknown presence into later shelters and vehicles. **Proposed cue:** after the filter restarts, the player hears a slower sound beneath the floor. When the filter cycles off, the second sound continues. Keep actual damage warnings distinct from these moments of uncertainty.

#### Proposed repair sequence

1. **Repair the fabricator manually.** Gather the required raw materials by hand and supply them directly to the damaged unit. Test a panel that shows materials held and required, with a **Manual Repair** action when the player has enough. Preview the replacement cell recipe so the player can plan the next trip.
2. **Restore filtration.** Use the working fabricator to repair the filter. Test the first swim on one tank. Repeat with a carried spare and exchange tanks underwater before filtration is restored.
3. **Prepare for the cave.** Descend the rock shelves, restore temperature control and prepare the common cell components. Reveal the cave entrance on this trip so the player can plan the return. The order of life-support repairs is provisional.
4. **Make the final repair expedition.** The last cell ingredient is a rare natural material found in a Barrens cave. Return with enough for the full set of replacement cells. The cave trip must precede successful power restoration. This is the player's first breathable air pocket. Its exact location remains open.
5. **Stabilize the pod.** Refine the material, fabricate the cells and install them before shutdown. Include the return swim, processing and installation in the 40–45 minute target. Let the power warning disappear permanently.

**Open decisions.** How much oxygen is in the starting suit? Which raw materials and quantities does manual repair require? Decide how the deadline behaves across pauses, saves, ordinary death and reloads.

**Proposed timing test.** Allow 5 minutes for orientation, 10 for the ice swim and initial repairs, 10 for the descent and preparation, 15 for the cave round trip and 5 for final fabrication and installation. Test with first-time players. If they rush past the first view or repeatedly run out of time finding the cave, revisit sightlines and clues before extending the timer.

#### Shutdown at zero

**D11b · Confirmed.** If the player misses the power-cell deadline, the outcome depends on difficulty.

| Difficulty | What happens at zero | Lasting consequence |
| --- | --- | --- |
| Standard | A gap in the player's awareness ends with them back inside the pod. Power has somehow been restored. They can continue the same playthrough without repeating the opening hour. | Shutdown causes [Trauma](#trauma). Installing the cells in time prevents this particular increase. |
| Harder modes | Total shutdown triggers game over. | Retry and save rules depend on the mode. Permanent save loss is a separate decision for Ironman. |

**D11c · The missing time — confirmed.** On Standard, the player wakes in the powered pod with acute hypothermia and unexplained injuries that require their only emergency medkit. Warming up and treating the injuries are immediate, short-lived objectives. The experience leaves a minor to moderate permanent increase in base Trauma. Treating the injuries does not remove it.

Show the current clock and elapsed time since shutdown together on screen. The player should understand that time passed, they were hurt and power is back. Leave room to wonder whether someone or something helped them, whether the same presence hurt them, or whether the cells were ever damaged. The injuries are physical evidence that something happened during the gap. Avoid identifying an operator or confirming a cell replacement.

**Proposed panel readout.** These times are illustrative. Use the same clock before and after the blackout so the player can compare them.

```text
POD CLOCK                 04:36:52
TIME SINCE SHUTDOWN       03:47:19
POWER                     STABLE
POWER CELL INTEGRITY      100%
```

Keep the readout available after the player deals with the immediate danger. Show the complete interval from shutdown to awakening even if the power came back earlier.

**D11d · Recovery — confirmed.** The missing hours consume no food, water or oxygen. If the emergency medkit was already used, the injuries persist until the player fabricates and uses a replacement. Apply a manageable movement or exertion penalty until treatment. The player must still be able to gather supplies and repair the fabricator while injured.

**Proposed recovery rules.** Restore permanent power only. Preserve completed repairs, gathered items and discoveries. Leave any unfinished fabrication, filtration or temperature repairs for the player. Restored power makes cabin air available even with an empty tank and broken filtration. Waiting out the clock should never grant a fully restored pod by itself.

#### Trauma

**D14 · Confirmed direction.** Trauma has multiple severity levels. Mild incidents can cause symptoms from the first outing. Every ordinary death raises current severity while leaving the permanent minimum unchanged. From the first level, hyperventilation and panic increase oxygen consumption. Hallucinations remain optional ideas for later development.

**D14d · First major event.** On Standard, pod shutdown is the first opportunity for a permanent increase. Until then, the minimum stays at zero and full recovery is possible. Timely repairs prevent that increase while preserving any existing symptoms. Later major events can still establish a permanent minimum.

**D14a · Severity and treatment — confirmed**

- **Base severity** is the minimum trauma response for the rest of the playthrough. Only major events can raise it. Some may be avoidable and others unavoidable. Neither treatment can lower the response below it.
- **Current severity** can rise above that minimum in response to events. Smaller incidents can cause milder, short-lived increases.
- **Short-term treatment** uses medication or another consumable. It temporarily suppresses the response. Relief gradually wears off, revealing whatever severity remains at that point.
- **Long-term treatment** permanently removes some severity above the minimum. The removed amount stays gone when medication wears off. New events can still raise severity again.

The minimum determines how strongly the player responds when symptoms occur. A player can regain steady breathing between episodes even with a high minimum.

**D14b · Isolation as a theme — confirmed.** The psychological consequences of surviving alone beneath the ice are central to the story. Convey isolation through the environment, sound and the aftermath of what happens to the player. Time spent exploring, resting in shelter or completing the game never adds trauma. Only vitals create ongoing time pressure during ordinary exploration.

**Example for testing, using internal values only.** A major event raises the minimum to 2 and current severity to 5. A consumable suppresses 2 points, so the player experiences 3. Long-term treatment during that relief permanently removes 2 points from the underlying 5. The response settles at the minimum of 2 while the consumable is strong, then gradually rises to 3 as it fades. It never returns to 5 unless another incident raises it again.

**Proposed symptom triggers**

| Symptom | Trigger | What the player can do |
| --- | --- | --- |
| Hyperventilation | Sustained sprinting leaves oxygen use elevated after the player slows down. | Swim steadily between bursts. Allow time for breathing to settle before the next push. |
| Panic response | A close encounter with an active threat causes an immediate spike in oxygen use. | Break contact or reach cover. Listen for breathing to settle and watch the oxygen-use indicator. |

**D14c · Long-term pacing — confirmed.** The first symptoms affect oxygen use when triggered, yet players may need hours across several expeditions to recognize how their response has changed. Let the spacing of major events and the situations players encounter determine when the difference becomes apparent. There is no minimum playtime before symptoms can occur.

**Proposed severity progression**

| Level | Change to play |
| --- | --- |
| I | Both symptoms are active. A sprint across cold water costs oxygen during the crossing and into recovery. |
| II | Breathing takes longer to settle. Consecutive sprints leave less oxygen for the return trip. |
| III | Panic raises demand more sharply. Planning a retreat before approaching a threat becomes especially important. |

**Escalation proposal.** Count the missing-time incident once, regardless of the length of the blackout. A routine chase could briefly raise current severity and trigger panic. When sprinting and panic overlap, apply the stronger extra drain with a cap. Low oxygen alone should never keep panic active indefinitely.

**Open.** Which major events raise the minimum, which can the player avoid and how much does each change the response? What enables long-term treatment? How should players recognize when they have reached their minimum without another permanent HUD gauge?

#### Proposed survival tests

| Situation | Decision to observe | Failure to watch for |
| --- | --- | --- |
| Cold trench with a warmer cave nearby | Take a direct sprint, spend warmer fuel or detour through the cave. | Sprinting shortens the trip so much that it saves oxygen as well as providing warmth. Compare oxygen per metre at both speeds. |
| Cluster of oxygen-producing organisms | Take a small boost or keep swimming home. | Circling the cluster permits unlimited travel or a complete refill. Test repeated visits and the richest route, including a nearly full tank. |
| Hot vent tunnel | Cool down, slow down or retreat before overheating. | Cold protection accidentally makes heat exposure worse, or the strongest suit removes the need for cooling everywhere. |
| Last cell expires before fabrication | On Standard, resume in the powered pod and finish outstanding repairs. On harder modes, verify game over. | Waiting grants every repair, or the player wakes without a viable next action. |
| First return with a spent spare tank | Restore filtration using the first haul. | The player needs a fabricated tool or unreachable seabed deposit before they can breathe again. |
| Damaged remote shelter | Identify the failed cell and reach a replacement source. | The only usable fabricator is inside the disabled shelter. |

#### D40 · Health and conditions

**Confirmed.** Track a general health pool and individual conditions, including Trauma. Minor damage recovers over time when the player is fed, hydrated, warm and oxygenated. Major injuries require treatment. Each condition has its own treatment options, with some overlap. A medkit can resolve selected injuries. Medication can temporarily suppress penalties while the underlying condition persists. Trauma treatment follows D14.

Introduce the seven physical conditions across Erebus through distinct encounters. The examples below are proposed game effects and item roles. They do not define the scope of Prototype 01.

| Condition | Example encounter and consequence | Proposed treatment in game |
| --- | --- | --- |
| Bleeding | A predator strike starts ongoing health loss | Emergency medkit |
| Laceration | A scrape through a narrow fissure reduces stroke efficiency | Medkit or wound dressing |
| Fracture | A current drives the player into rock, limiting movement | Stabilization kit |
| Burns | A vent encounter leaves lasting sensitivity to heat | Burn dressing |
| Poisoning | Contact with toxic flora causes progressive weakness | Researched antidote |
| Infection | Exposure to a contaminated habitat slows recovery | Targeted medicine |
| Concussion | A collision briefly disrupts orientation | Medical care at a shelter |

#### D41 · Oxygen and thermal emergencies

**Confirmed.** Oxygen deprivation, hypothermia and overheating never deduct health directly. Escalating complications can impair movement, cause injury or reduce health. Severe exposure can cause unconsciousness even with health remaining. Resolve that blackout through D43, including the Trauma increase.

- At empty oxygen, allow a brief rescue window. Breathing becomes frantic, strokes weaken and peripheral vision darkens before unconsciousness. Test last-second returns to breathable air.
- For cold and heat, escalate impairment before collapse. Returning to a neutral environment starts recovery. Existing injuries still require treatment. Set warning stages and timing during testing.

#### D42 · Food and drinking water

**Confirmed.** During the first hour players should need to eat at least twice and drink at least twice. Use the first expeditions to teach provisioning alongside repair. Starvation and dehydration each gradually drain health and cause increasingly severe limitations. Tune warning times, portions and consumption rates together.

**Food.** Start with emergency rations. For an edible local species, scan it, obtain a valid sample with the universal sampler and analyze it to unlock the recipe. A captured organism supplies the raw ingredient for each meal. Research is a one-time discovery per species. Cultivation and synthetic rations can expand supply later. Leave extraction from toxic organisms outside the initial food plan.

**Water.** Collect loose preserved ice and feed it to the fabricator to make drinking rations. In the game's fiction, lethal viral organisms make untreated ocean water unsafe. Ocean-water processing becomes available no earlier than mid-game. A proposed suspended collector passively produces drinking rations in open water. Keep it distinct from tank oxygen filtration.

**Proposed first-hour test.** Use emergency provisions first. Collect ice on the ceiling swim and fabricate water alongside the filter repair. On the descent, scan and sample an abundant edible organism, then return with a captured specimen for the next meal. Make the sampler accessible before that trip. Allow a reserve ration if the first sampling attempt fails. Measure whether this leaves time for the cave and installation by minute 45. Keep the existing 60-minute deadline provisional.

#### Survival work

- [ ] SUR-01 — Specify units, rates, thresholds, warnings, penalties, recovery, death and difficulty options for each need. Model a short trip, a long trip and a failed return before tuning in play.
- [ ] SUR-02 — Tune the target temperature and rate of change separately. Hold starting and target temperatures fixed to isolate how insulation affects warming and cooling times. Then compare complete suit profiles on the same cold crossing, hot passage and recovery stop.
- [ ] SUR-03 — Tune exertion costs, tank sizes, biological boosts, vehicle endurance and powered interior refills. Verify the return cost after a detour or chase and test repeated oxygen harvesting.
- [ ] SUR-04 — Specify initial provisions, renewable sources, processing and storage. Measure how often eating and drinking interrupt exploration.
- [ ] SUR-05 — Draw the cramped pod against the ice. Validate container access, side and floor sightlines, hatch clearance and reach to all four systems.
- [ ] SUR-05a — Map every repair to its materials, tools, power requirements and source locations. Test the first trip without a working fabricator, heater or tank refill.
- [ ] SUR-05b — Test the 60-minute countdown without coaching. Record when players notice it, each trip duration, time remaining at installation and whether urgency cuts short the first swim. Test shutdown before and after fabrication and reload a save near zero. Verify all panels agree and the countdown stays cleared after replacement.
- [ ] SUR-05c — Trigger shutdown inside and outside the pod on each difficulty. Test installation at the deadline, an empty tank, incomplete repairs and reloads on both sides of zero. Verify shutdown applies Trauma once on Standard. Timely repair must prevent this trigger while leaving later triggers available.
- [ ] SUR-05d — Compare timely repair, accidental failure and deliberate waiting. Verify players understand the stakes before zero, can recognize the penalty afterward and can still complete the required escape route.
- [ ] SUR-05e — Test awakening with the medkit in storage, carried or already used. Verify food, water and oxygen are unchanged across the gap. With broken environmental controls and no kit, verify the player can warm up, restore fabrication and obtain a replacement kit while injured.
- [ ] NAR-06 — Test the clock and elapsed-time display across midnight and reloads. Ask players what they know happened and what they suspect. Verify they recognize the time gap, injuries and restored power without assuming the interface confirmed who intervened.
- [ ] SUR-08 — Test first onset, escalation, persistence through saves and ordinary deaths, and the severity ceiling. Compare oxygen use on the same cold crossing and predator retreat at every level, including an unaffected baseline. Verify players can tell when breathing recovers with sound muted and can finish required routes at maximum severity.
- [ ] SUR-08a — Test both treatments separately and together, at the minimum and above it. Save and reload during fading relief. Verify temporary effects never undo long-term treatment and a new minimum takes effect during either treatment.
- [ ] SUR-08b — Compare a direct route and a leisurely one with identical events, stable vitals and no active treatment. After temporary symptoms pass, verify identical base and current severity. Repeat during a long shelter stay. Confirm repeated minor incidents never raise the minimum.
- [ ] SUR-08c — Run a multi-session playtest over several hours. Revisit a familiar swim before and after a major event with the same gear and pace. Measure oxygen use and breathing recovery. Record when players first notice a difference without prompting, and whether it changes how they plan later dives.
- [ ] SUR-06 — Test hybrid recovery, including retained injuries, cargo loss, spent items and saved progress. Verify each ordinary death raises Trauma once, with no duplicated items, drops or permanent loss of required progression.
- [x] SUR-09 — Test cold, heat and exhausted oxygen separately with full health. Verify complications precede collapse, exposure causes no direct health loss and rescue remains possible before blackout. [Packaged scripted verification](P01/HANDOFF.md#sur-09--survival-verification) passed twice. Hands-on balance and readability remain open under QA-05.
- [ ] SUR-10 — Observe two meals and two drinks during the first hour. Test a missed sample and a late cave return. Record time spent provisioning, ration reserves and time left on the panel. Verify both deprivation effects worsen if ignored.
- [ ] SUR-11 — Verify temporary relief wears off without erasing the injury, effective treatment resolves the correct condition and minor recovery never cures major injuries.
- [ ] SUR-07 — Define cell damage, failure warnings and replacement for structures and vehicles. Test recovery without routine recharging. Define pressure limits, suit damage consequences and recovery options at depth. Decide separately whether fatigue needs a mechanic.

### Depth, exposure and currents

#### D21 · Depth and pressure

**Confirmed.** Track depth continuously for swimmers and vehicles. Advanced helmets show numerical depth on the HUD. Suits and vehicles have operating depth limits. Crossing a limit triggers a warning. Continued exposure beyond the limit makes a damage event increasingly likely. Players with basic helmets still receive the warning.

Pressure can cause an eligible item to switch from functional to damaged under D19. The risk rises gradually while the damage itself remains a discrete event. Pressure does not wear down degradation-class items, drain batteries or consume tool durability.

**Proposed first test.** Measure depth below a fixed reference at the starting pod. Travelling horizontally under uneven ice should leave the reading unchanged. Warn immediately on crossing the operating limit, then increase risk with time exposed and distance beyond the limit. Test how quickly risk subsides after ascent so repeatedly crossing the boundary cannot reset it for free. Decide which exposed items can be affected and how a vehicle protects its occupants.

#### D22 · Breathable air and equipment changes

**Confirmed · revised 21 December 2026.** A diver can exchange oxygen tanks underwater. Carrying a spare extends the dive at the cost of cargo space, weight and increased oxygen demand.

In the equipment screen, right-click a stored **Oxygen Tank** and choose **Exchange**. Equip the selected tank and put the previous one in the exact space the selected tank occupied. This works with full cargo. Each tank keeps its own remaining litres. Update both readings immediately. The wrist and visor follow the newly equipped tank. Breathing continues during inventory use.

Removing a tank without replacing it still requires breathable air, as do changes to the helmet, base suit and breathing apparatus. Block unsafe moves, including indirect transfers, leave the loadout intact and explain the restriction on the HUD. Other equipment remains swappable in the field.

An air cave supplies breathable air indefinitely and permits equipment changes. Tank reserves remain unchanged while breathing cave air. Recharging tanks requires a working oxygen filtration system. The damaged pod retains breathable cabin air while emergency power lasts, even with filtration offline. The player can remove the helmet and breathe without drawing on the tank.

#### D23 · Changing ocean currents

**Confirmed.** A shared current changes direction over time and influences both swimmers and vehicles. Movement with, against and across the flow should feel different. Only advanced helmets display current information on the HUD.

**Proposed first test.** Vary a global flow vector smoothly with game time and noise. Display flow relative to the direction the player faces. Let drifting particles convey movement when the HUD lacks instrumentation. Test sheltered pockets around the pod and inside enclosed caves. A favorable outward current can turn into a difficult return even if the player follows the same route.

#### D24 · Regional hazards and objectives

**Confirmed.** Include biological hazards alongside temperature and pressure. Toxic substances, radiation and electrical hazards are candidates. Players can briefly enter dangerous regions without the appropriate protection, accepting substantial risk. Completing each region's required objectives demands specialized equipment.

**Proposed example.** A diver can descend far enough to see a research site and retreat on the first warning. At the site, collecting an intact specimen requires a pressure-rated version of the universal sampler. Players can scout ahead while completing the objective still requires preparation, even if they avoid every pressure damage event.

### Handcrafted world and navigation

#### D25 · The ocean basin

**Confirmed world premise.** In the game's fiction, immense sediment walls meet the underside of Europa's ice, dividing the water beneath it into a honeycomb of isolated oceans. The entire underwater journey takes place in Europa's largest ocean. Its enclosing walls form the map boundary. Erebus is the working name.

Keep the basin sparse overall, with denser pockets and long distances between major discoveries. Vehicles are necessary for practical travel across the full map. A crossing with the fastest late-game vehicle should take at most about **30 minutes**. This is a travel target for the whole basin. The 5–30 minute expedition target still applies to individual outings.

**Sizing proposal.** Time the longest traversable edge-to-edge route without stops. At a sustained 5 m/s, 30 minutes covers 9 km. At 8 m/s it covers 14.4 km. At 10 m/s it covers 18 km. These are route lengths, not chosen map dimensions. Measure travel through passes and around terrain with changing currents before fixing the basin footprint.

#### D26 · Terrain and starting waters

**Confirmed.** At the start, roughly **100 m of water** separates the ice ceiling from the ordinary seabed. The pod floats against the ceiling. The seabed is the local ground level. Keep the starting terrain broadly uniform with a gentle directional slope. Higher ground to the west and deeper water to the east is an example. Compass orientation remains open.

Across the basin, hills and mountains rise into the ice and form internal walls. The seabed also descends into lower plains and breaks into trenches and crevasses. Only trenches, crevasses and selected caves reach the deepest regions, **more than 1,000 m** below the ice. Exploring those depths requires advanced pressure-rated vehicles and suits.

**Conceptual cross-section — proposed, compressed horizontally and vertically**

```text
                Ice ceiling
       =======================================================
       |       [pod]           /\                            |
       |                      /  \       open water          |
~100 m |___________          /    \                          |
       |           \________/      \_____       _____________|
       |   rock                            \   /              |
       |                                    | |   rock       |
       |                                    |  \__ cave      |
>1 km  |                                    \___/            |
       |                                  deep trench        |
```

The ridge touches the ceiling. A route around it lies outside this section. The diagram uses the ice as a visual reference. The HUD depth datum remains a separate design choice.

**Opening route.** Keep The First Hour swim along the underside of the ice. A trip straight to the seabed and back already covers roughly 200 m before any search or current drift. See [the Barrens](#d32--the-barrens) for the later descent.

#### D27 · Biomes and progression

**D31 · Thermal geography — confirmed.** Players can learn which direction leads toward colder or warmer water even below the seabed. Apply the same geographic trend at each point along an underground route, including where tunnels cross regional boundaries. Local exceptions such as vents should have recognizable cues.

**First concept.** See the [basin chart](Maps/Erebus-Basin.png) and [underground chart](Maps/Erebus-Underground.png). The working name, compass directions, distances and placements are provisional. Cold north and warm south cross the west-to-east descent, allowing both cold and warm routes at similar depths.

**Map review.** Preserve the basin outline, trench network, warm and cold regions and seafloor relief for the next pass. Open the marked Wonderdraft copies for the [basin](Maps/Marked-Basin.wonderdraft_map) and [underground](Maps/Marked-Underground.wonderdraft_map). Both use the same grid and include their labels in the trace layer. Run `python Maps/chart.py --marked` to regenerate the marked PNGs from the clean terrain sheets. Existing Wonderdraft saves are unaffected by that command.

**Approved working layout.** Keep all current placements on both marked sheets as the baseline for local design. Refine them as needed during playtesting. The gold crosshair in the Barrens marks the pod against the ice. The crossed square approximately 3.35 km east-southeast marks the elevator. Both appear on the underground sheet for orientation.

**Confirmed.** Greater depth requires increasingly capable pressure equipment. Travelling outward reveals different environments demanding specialized suits, devices and research. Regions at similar depths should offer different challenges. Some designs may require a brief, dangerous sampling trip into the very region they help the player survive. Each region should offer distinctive resources.

| Biome direction | Defining terrain and life | Proposed field research or route decision |
| --- | --- | --- |
| Starting plain | Mostly sand and rocks. Sparse bioluminescent flora and fauna, a few narrow branching caves and occasional open chambers. | Follow the slope back to familiar shelves. Keep the first collection route quiet. |
| Volcanic region | Numerous thermal vents and hot passages. | Sample a cooled vent rim before attempting a hotter crossing. |
| Frigid pillar fields | Massive ice pillars extend to the crust. | Trace a sheltered path between pillars and locate cold-resistant tissue. |
| Warm waters | Abundant plant and animal life. | Observe which organisms feed around a useful source before approaching it. |
| Alien forests | Towering growth spans much of the water column. | Compare a quick route above the canopy with a sheltered passage through it. |
| Toxic open water | No solid ground within the region. | Gather a suspended specimen at the margin and plan a return without a seafloor landmark. |
| Electrically hazardous waters | Dangerous electrical currents, distinct from the flow that moves swimmers. | Observe a discharge pattern before entering to collect a sample. |

These are biome directions, with counts, locations and final boundaries open. Plant-filled caverns and isolated underwater oases can add local variety. Preserve stretches of quiet water between discoveries.

**Research access test.** The basic sampler and existing protection must allow the qualifying sample to be collected and brought back for analysis. Finishing the regional objective should require the resulting equipment. Avoid a recipe that demands a resource obtainable only with the finished item.

#### D28 · Hidden air caves

**Confirmed.** Air caves are rare. Hide the air pocket a short exploration away from the exposed ocean floor, such as around a bend and up a narrow flooded passage. The player can breathe indefinitely and change life-support gear inside. A tank taken in half full leaves half full unless the player changes tanks or uses a filtration system.

Air caves offer temporary refuge from environmental exposure. Some contain unique resources formed through exposure to oxygen. Predators can inhabit them too. Give the player a reason to look and listen before surfacing.

**First discovery in the Barrens — proposed staging.** Beyond a flooded bend, the flashlight catches the underside of a rippling surface. A dark mineral seam climbs the wall through the waterline. Following it brings the player into air. Let the shift in breathing and the stationary tank gauge communicate the relief. Put the loose mineral within reach from the surface. Check that players plan for the swim home with the air they brought in, even as the shutdown clock continues.

#### D29 · Evidence of intelligence

**Confirmed.** Suggest possible agency from the opening onward. Restored pod power after shutdown is one conditional clue. Even players who prevent shutdown should have an opportunity to wonder whether they are alone. Keep any starting-area evidence exceptionally rare and ambiguous.

As depth progression advances, hints become more frequent. Reserve unmistakable alien ruins, structures and remnants of broken technology for extreme-depth trenches. Some remains provide scenery. Others offer indirect clues through their placement, condition or relationship to the surroundings. Leave unresolved whether intelligent life is present on Europa today.

**Proposed early clue.** On a quiet first return, a sequence of knocks from the cooling hull repeats faintly under the ice after the hull falls silent. The player could reasonably suspect an echo. Keep this separate from the shutdown branch and avoid revealing a visible structure.

#### D32 · The Barrens

**Confirmed route and ecology.** Use sparse, distinctive rock and ice formations to help players recognize where they are. The Barrens supplies basic survival, pod repairs and the first exploration equipment. Further technological progress requires travel beyond the region.

| Expedition | What the player discovers | Design constraint |
| --- | --- | --- |
| First swim | Open ocean and one glimpse of apparent ground dropping away. Loose resources cling to the ice overhead. | Let players hand-gather the fabricator repair materials and return without descending. No direct predator encounter. |
| Later descent | Following the ice leads to a rock formation that steps down to the sandy floor about 100 m below. | Give the ledges distinct silhouettes players can recognize on the way back. Preserve the option to swim directly into open water. |
| First required cave | The final expedition before cell replacement supplies a rare natural ingredient. | Keep the cave reachable on starter equipment. Lead the player to their first hidden air pocket. Preserve a reason to visit after a Standard shutdown. |
| Deep return | Better pressure protection opens a deeper part of the starting region. | Give the player a new reason to read familiar terrain. See D33 for the escape objective. |

Very few harmless critters scurry over the sand. A blind fish or drifting organism occasionally crosses open water. Consider a sparse growth or small organism on the underside of the ice. Rare solitary predators hunt nearby prey only on the seabed or inside caves. A distant sound can suggest something larger without revealing its source.

**Starting navigation.** The visor visualizes the direction of the pod's acoustic signal. Both exterior recovery lamps flash together at the onset of each acoustic ping and guide the final approach. Preserve the rhythm when audio is muted. Test whether players can recover their heading after turning away to gather, even with sound muted or currents pushing them off course. Persistent waypoints arrive later under D48.

#### D33 · Regional escape items

**Confirmed.** Every region, including the Barrens, contains a required item that contributes to escape through the ice. Increasing pressure tolerance opens new areas within familiar regions. Ancient alien origins are likely. The items, their functions, collection order and final interaction remain open.

**Confirmed discovery.** Keep the regional items unknown until later in the game. Even the first recovery leaves the object's purpose unexplained. Let practical needs and discoveries draw players along the required route without revealing the collection objective in advance.

**Proposed reveal.** Reserve the Barrens escape item for a later return through a deep passage. A familiar landmark above the descent can help players remember where to return. Keep the natural cave ingredient separate from this discovery. Record the first object by appearance and location. Defer any escape label, regional checklist or collection counter until the player can understand the connection.

#### D50 · Surface-anchored transit lines

**Later traversal concept.** Players attach tethers between surfaces to create fast, repeatable routes. A line across a crevasse could connect two ledges. A vertical run from the underside of the ice to a staging shelf could shorten repeated descents.

**Design proposal.** The glider helps discover a route. Building a line rewards repeat visits to a place the player already knows. Vehicles retain their role in long unsupported crossings. Try two endpoints placed in person, a clear span and a powered grip that travels either way. Preserve pressure exposure, thermal effects and breathing throughout the ride. A fast descent still demands the appropriate suit.

**Questions for later.** Choose anchor surfaces, maximum span, installation cost, safe dismount behavior and whether a surveyed line appears on the holographic map. Test whether travel across a streaming boundary remains smooth and whether lines make regional shelters unnecessary. Keep this feature outside Prototype 01.

#### World design work

- [ ] WORLD-15 — Compare the same route by fins, glider and installed line. Test a loaded return, midspan release, a blocked endpoint, pressure warnings, saved anchors and re-entry after streaming.

- [ ] WORLD-01 — Draw the world in plan and vertical section. Mark the underside of the ice, depth bands, pod, shaft, seafloor, landmarks, biome boundaries, shortcuts and playable limits. Establish scale from measured swim and vehicle travel times.
- [ ] WORLD-02 — Create a card for every biome with ecological purpose, silhouette, local light, acoustics, temperature, resources, hazards, discoveries, entrances and return routes.
- [ ] WORLD-13 — Compare temperature along parallel open-water and underground routes. Check that moving toward the colder or warmer end of the basin produces the expected trend and that local exceptions are legible.
- [ ] WORLD-03 — Block out trenches, crevasses, caves and open water by hand. Test each major route in both directions with early and late equipment. Keep authored terrain fixed across saves.
- [ ] WORLD-04 — Test each D48 navigation tier on the same return route. Check bearing cues from above, below and behind. Verify that surveyed caves at different depths remain distinguishable and that unexplored chambers stay unknown.
- [ ] WORLD-05 — Map loose samples, tool and vehicle deposits, biological sources and research discoveries. Test slow replenishment, including travel between unloaded regions. Verify the opening repairs can be completed without waiting for regrowth.
- [ ] WORLD-06 — Audit seams, collision, inaccessible pockets, streaming boundaries, map edges and unintended shortcuts. Confirm intended sequence breaks still lead to a finishable game.
- [ ] WORLD-07 — Test shallow and deep over-limit excursions, repeated crossings and ascent in a suit and vehicle. Verify warnings precede damage, the risk rises independently of frame rate and degradation items remain unaffected.
- [ ] WORLD-08 — Test current shifts during loaded return swims and vehicle travel. Check for unavoidable stranding, abrupt changes at streaming boundaries and continuity across saves.
- [ ] WORLD-09 — Map each region's hazards, warning signs, retreat routes, required equipment and source of that equipment. Verify a brief scouting trip is possible and the required objective cannot be completed unprepared.
- [ ] WORLD-10 — Time the longest practical crossing in both directions with the fastest vehicle under favorable, neutral and adverse flow. Record distance, detours and streaming stalls. Test whether a 30-minute crossing leaves room for useful regional trips.
- [ ] WORLD-11 — Block out the 100 m starting water column, a ridge meeting the ice and an isolated descent beyond 1,000 m. Verify The First Hour swim, directional terrain cues and the need for advanced suits and vehicles at depth.
- [ ] WORLD-12 — Test finding a hidden air pocket without a marker. Verify indefinite breathing, tank exchanges, unchanged stored oxygen and a viable exit. Check resource and predator placement.
- [ ] WORLD-13 — Test the ice route, terraced descent and cave separately. Compare starter navigation options and record when players lose the pod, recover their heading or run out of air.
- [ ] WORLD-14 — Verify a first-time player can find the cave, gather enough for all cells and return before shutdown without waiting for regrowth. Test a missed deposit, an early discovery, a full pack and a retreat. After Standard shutdown, ensure the cave still matters without requiring a second power repair.
- [ ] NAR-07 — Map clues by depth and story branch. Test both pod outcomes for early ambiguity. Check that no recognizable ruin is visible from shallow routes and that later discoveries leave the intelligence's present status unresolved.
- [ ] NAR-08 — List each region's required item, access conditions, clues and contribution to escape. Verify collection survives saving and loading, and that both pod outcomes permit completion. Keep optional routes distinct from required visits.

### Light, ecology and combat

- [ ] ECO-01 — Establish where energy enters the ecosystem, which organisms depend on it and how bioluminescence functions. Diagram food relationships and habitat limits for each region.
- [ ] ECO-02 — Define each species' scale, movement, life cycle, senses, routine, reactions, sounds, habitat, resource value and role in encounters. Give passive life observable behaviors.
- [ ] ECO-03 — Establish visibility around the pod, living lights and any player-carried lights. Decide whether light attracts, repels or has no effect on each species. Test silhouettes at different display settings.
- [ ] ECO-04 — Define predator awareness, investigation, pursuit, attack warning, disengagement and recovery. Test caves, shelter, long chases and multiple creatures without trapping the player at spawn.
- [ ] ECO-05 — Define required combat encounters, available player actions, underwater movement costs, hit feedback, escape windows, rewards and consequences. Test victories, retreats and retries with limited resources.
- [ ] ECO-06 — Plan quiet stretches, distant sightings, close encounters and aftermath. Check whether repeated visits preserve uncertainty without constant attacks or audio stingers.

### Gathering, equipment, crafting and construction

#### D15 · Resources and extraction

**Confirmed.** Early mineral resources are based on real-world materials. Alien life can supply distinctive biological components. Reserve other extraterrestrial materials for advanced technology late in the game. This is the first human expedition beneath the ice. The accident can leave evidence of what happened. Players cannot gather materials or unlock recipes from human wreckage.

| Source | Method | Reward and risk |
| --- | --- | --- |
| Loose samples | Gather by hand from the start | Small quantities. Picking them up creates no extraction noise that attracts predators. |
| Smaller deposits | Use specialized handheld equipment | Higher yields and access to previously inaccessible materials. Powered extraction can draw predators. |
| Largest deposits | Use vehicle-mounted equipment | Bulk yields and additional materials. Extraction noise can bring predators to the work site. |
| Flora and fauna | Collect substances an organism produces or stores, or harvest material from a killed creature | Biological components. Define the available method for each species. |

Resources replenish slowly. **Proposed test values** are 30 and 60 minutes. Compare whether players discover new routes or simply wait for nearby sources. Decide how replenishment behaves after leaving a region or loading a save. Only equipment or vehicle extraction at deposits creates the gathering noise that can attract predators.

#### D34 · Resource geography and identification

**Confirmed.** Place resources by recognizable geological features so players can predict where to search. Prioritize progression and readable terrain over strict geological accuracy. These examples are starting points for placement.

**Confirmed scope.** Aim for 8–12 fundamental raw materials in the Barrens. Refined components and research specimens are counted separately.

**First catalogue proposal · 10 materials.** These names, placements and recipes are gameplay proposals. Use loose fragments along the first route and larger deposits at recognizable geological sources.

| Raw material | Where to look | Proposed component or use |
| --- | --- | --- |
| Copper ore | Loose inclusions under the ice, richer veins on cave walls | Raw input for manual repair, then conductive wire |
| Iron ore | Rock fragments frozen into the ice, exposed cave walls | Raw input for manual repair, then structural plates |
| Carbon-rich rock | Black bands trapped in the ice near the pod | Filter media for oxygen filtration |
| Sulfur | Yellow crusts in seabed hollows | Heater consumables |
| Silicon-rich sediment | Pale patches on the sandy floor | Electronics substrates |
| Lithium-bearing mineral | Loose nodules at the foot of the rock steps | Cell components and portable batteries |
| Quartz | Crystals on vertical sediment faces | Optical glass for lights and instruments |
| Magnesium-bearing rock | Exposed layers along the terraced descent | Lightweight frames for fins and the glider |
| Fibrous algae | Small colonies on the underside of the ice | Flexible seals and glider membranes |
| Pyrolusite | Dark seam at the first air pocket, with loose pieces above the waterline | Refined manganese oxide for the final cell component and later exploration gear |

**Proposed first hauls.** The ice route supplies copper and iron for direct manual repair, plus carbon for the filter. The descent supplies electronics and cell materials. Reserve the cave trip for pyrolusite. Let the player see the required quantity before departure. Test that one hand-gathered haul covers each stage, including all cell replacements, without regrowth or powered extraction.

**Identification.** Store the scanner in the emergency locker. Start natural resources unidentified and remember each discovery. Let the player scan a source in place or identify a loose piece after pickup. The scanner reveals material identity. Developing equipment still requires a valid physical sample and analysis. Test showing an image of the required material on the repair panel so players can search before they know its name.

#### D16 · Fabrication and research

**Confirmed.** Refining is an ordinary recipe at the standard fabricator. It turns raw resources directly into refined components and assembles components into finished items. Every personal item should eventually be craftable there. Only structures and vehicles require an additional fabrication station. Trivial operations can finish instantly. More involved jobs take time.

**D16a · Field sampling — confirmed.** Research requires a valid physical sample. Scanning can reveal what to investigate, but a scan alone cannot unlock a design. Loose materials collected by hand still work for ordinary crafting and repairs. To obtain a research sample, the player must operate sampling equipment and interact with the source.

**D16b · Research equipment — confirmed.** Carry a scanner for observation and one universal sampler for all research targets. Sampling uses one inventory item regardless of the target. Each attempt yields a valid or invalid result, with no quality tiers. The player must physically transport a valid sample to a research station in the pod or another equipped shelter for analysis.

**D16c · Specimen storage — confirmed.** The sampler stores collected specimens in integrated cartridges. Every cartridge accepts any sample type. Players can inspect each cartridge’s contents through a tooltip. Capacity remains open.

**Proposed interaction.** The sampler selects a built-in mode when aimed at a suitable target. The player still controls the extraction. Keep all modes inside the device so attachments take no inventory or belt space. An invalid attempt gives immediate feedback and leaves no unusable item in the grid.

**Proposed research example — insulating membranes**

1. **Observe.** An organism thrives in a trench where the player's suit struggles. A scan highlights its insulating membrane and identifies the tool required.
2. **Collect.** Equip the sampler and align it with the exposed membrane. Follow the organism's movement as it opens, then close the sampler around the tissue. Closing on the outer shell yields no usable tissue. The tool shows what went wrong and lets the player try again.
3. **Analyze.** Bring the sealed sample to the pod. Analysis reveals how the membrane traps heat and unlocks a lining design. The fabricator lists the components and compatible equipment.
4. **Verify.** Return to the same trench wearing the lining and observe how the thermometer responds.

For a geological sample, align the same sampler with a visible vein and adjust feed pressure to extract an intact core. This yields a research specimen. Bulk mineral extraction still requires the tools or vehicles in D15. Whether the broken technology in extreme-depth ruins can be researched remains open.

**Proposed dismantling.** Let the standard fabricator return equipment to base resources. Show the recovery yield before confirmation. Decide which items qualify and how much is recovered. Test repeated crafting and dismantling for resource duplication.

#### D17 · Inventory, hands and weight

**Confirmed.** Items occupy differently sized footprints on a grid and have weight. The inventory shows the main inventory grid, equipment belt, hands and the grid of any open container. Tools must be in hand to use them.

**Inventory visual direction · 18 December 2026.** Use a clean, neutral grid. Show the actual 3D assets as pre-rendered, full-color 2D textures. Keep the semi-realistic materials and wear on each item. The inventory has no CRT or visor treatment. Use Escape from Tarkov as a reference for worn gear, carried storage, open containers and item manipulation. See the [Step 03 study and proposed controls](P02/Art/Equipment/README.md).

**D17a · Equipment belt — confirmed.** The belt provides physical storage for quick access. Each tool occupies one location and contributes its mass once. Putting a tool on the belt moves it out of its previous location. A single Hands slot represents the right hand. Reserve the left for interactions and wrist movements.

**Belt placement · director direction.** On the held tool, show Put on belt and Stow. On a belt tool, show Equip and Stow. Put on belt opens a radial placement wheel. Selecting a belt tool for use exchanges it with Hands. An empty hand leaves the selected belt position free. Show the full worn layout and “None” for empty conditions.

**Proposed controls.** Hold quick swap, point at a belt position and release to equip. Cancel to leave both items where they are. Stow uses the first valid space in suit cargo. If no footprint fits, retain the tool and explain the conflict.

Carried weight affects swimming speed, oxygen demand and heat generated through movement. The escape pod also has a weight limit and a large storage grid sized for comfortable use during the first several hours.

**Proposed first test.** A heavily loaded swimmer moves more slowly, consumes more oxygen and generates more heat while swimming. Resting with a heavy pack should not supply free warmth. Compare the same return swim empty and loaded, recording both oxygen per metre and total heat gained. Check that players can decide whether to leave a heavy sample behind before committing to the return trip.

**Open.** Set grid dimensions, weight limits, stacking, rotation, belt capacity, eligible item sizes and the number of usable hands. Decide how to handle a held item without a belt slot when the main grid is full. Show whether weight or physical space prevents a transfer.

#### D18 · Base suits, modules and equipment

**Confirmed.** The suit consists of a base suit and transferable modules. Base suits specialize in different environments. A high-pressure suit enables travel at extreme depth. Other suits should remain useful elsewhere. Module slot counts may vary by suit. A shield is one candidate module. Whether extreme temperatures require a specialized suit or can be handled by the thermal lining alone remains open.

Modules and handheld equipment progress through increasingly capable versions. **No item can be upgraded in place.** To obtain the benefits of a better version, fabricate a distinct item. Changing modules alters the loadout. Repairs restore the existing version's function.

**Oxygen Tank · director decision, 21 December 2026.** Both 200 L tanks share the name **Oxygen Tank**. Show the remaining litres with each tank. Its location tells the player which one is equipped. Keep letters, numbers and tier labels out of the item name. Reserve descriptive modifiers for later models the player can fabricate.

| Equipment slot | Gameplay role |
| --- | --- |
| Helmet | Visibility, HUD and environmental information |
| Base suit | Environmental protection, carrying capacity and module slots |
| Thermal lining | Insulation against cold or heat |
| Fins | Swimming speed and efficiency |
| Oxygen tank | Breathing supply capacity |
| Breathing apparatus | Oxygen consumption efficiency |
| Equipment belt | Quick access to handheld items |
| Auxiliary device | Specialized utility |

Module sockets belong to the equipped base suit. The auxiliary device has its own equipment slot.

**D18a · Eight equipment slots — confirmed.** Gloves and carrying capacity are integrated into the base suit.

- **Carrying capacity.** Each base suit has its own weight threshold. The main grid dimensions stay fixed so changing suits in breathable air never displaces cargo. Preview the change before equipping. Above the new suit's rating, increase swimming and oxygen costs until the player reduces their load.
- **Gloves.** Each suit includes gloves in its first-person model. Handheld tools determine what the player can extract or sample.

**Proposed test.** Compare two suits on the same gathering trip. Give the general expedition suit a higher cargo allowance and the deep suit greater pressure tolerance. Check whether both remain useful after the player gains access to deeper regions. Test a lower carrying threshold without a suit.

**Swapping equipment.** Players can equip items from the main inventory or an open container, subject to D22. In breathable air they can remove the base suit and store it in the main grid. The grid must remain accessible without a suit. Belt placement is optional and determines quick access to handheld items.

**Proposed swap rule.** Let the player choose which modules to transfer if the destination suit has fewer sockets. Leave the rest installed in the stored suit and inactive. Preview lost protection and any capacity changes before the swap. Never discard items implicitly.

#### D19 · Durability and repairs

**Confirmed.** Assign each item subject to wear or damage one of two durability classes.

| Class | What changes | Restoration |
| --- | --- | --- |
| Damage events | A suit, helmet or oxygen tank is either functional or damaged. A specific incident can cause substantial impairment. There are no intermediate wear levels. | Repair the item at a fabricator. |
| Degradation | Active use wears down an item or a component, such as a mining tool's bit or a flashlight battery. | Replace a depleted component in inventory, replace the item, or perform a repair at the fabricator. |

**D19a · Manual fabricator repair — confirmed.** The pod fabricator itself can be repaired directly with the required hand-gathered resources. No crafted starter part, special tool or research unlock is required. Ordinary equipment repairs still require a working fabricator. Players can swap replaceable components in inventory.

#### D20 · Portable power

**Confirmed.** Generic batteries are the first tier of portable power. Multiple devices share the same battery type. Keep the number of power types small, make batteries long-lasting and drain them only while a device is operating. An idle tool in hand or in storage consumes no charge. Suits require no batteries. Modules are self-sustaining. Their power sources need no further design for now. The self-replenishing cells used in shelters and vehicles remain separate under D13.

#### Proposed opening dependencies

| Step | Action | Result |
| --- | --- | --- |
| Diagnose | Read the pod's maintenance panels | Find the first loose resources using the emergency scanner and visual clues. |
| Manual repair | Gather raw materials by hand and supply them directly to the pod fabricator | Restore fabrication and equipment repair services. |
| Prepare | Restore filtration and warmth, gather common components and check the emergency cell recipe | Leave for the cave knowing what remains and how much to bring back. |
| Stabilize | Bring back the rare cave material and finish the preloaded cell recipe | Install all replacement cells before shutdown. |
| Research | Fabricate the universal sampler from a preloaded design and pair it with the emergency scanner | Return a valid specimen to the pod for analysis and develop a new design. |

Fabricate the universal sampler locally. Keep opening repairs and the first research tools accessible with hand-gathered materials and no prior research. Verify the replacement medkit is obtainable while injured using early resources.

**Standard shutdown proposal.** If the player misses the deadline, permanent power returns under D11b. Use the same cave material in an early exploration recipe so survivors still need to discover the cave. Preserve previously collected material. Test a later use that both routes need and allow enough material on the first trip for players who complete the repairs.

#### D35 · Barrens equipment and gathering pace

**Confirmed direction.** Local materials support better oxygen tanks, fins, early combat equipment and a two-handed powered travel tool. Save vehicles for later regions and greater depths. Specialized suits require travel to the environment they address, followed by local research. The first scouting trip must be possible with equipment the player already owns.

Target roughly one focused gathering expedition per significant early item. Shared hauls should bring the average slightly below one trip per item across several crafts. Measure this after pod stabilization with the starter inventory, weight and return oxygen limits in effect.

**D36 · Powered glider — confirmed.** Research a local ray-like swimmer to develop a two-handed motorized glider. The player should recognize the animal's movement in the machine. Articulated wings drive a strong stroke, fold back and carry the swimmer into a long glide. Build it from Barrens materials.

**Proposed research encounter**

1. On a later visit to the rock steps, a solitary swimmer crosses the player's light. Its wings sweep once, then it coasts past several ledges. Let it return along a predictable route reachable with basic fins.
2. Scan a full stroke and glide. The scan records the movement and highlights flexible tissue along the trailing edge. Preserve the record if the creature leaves.
3. Follow the swimmer to a resting ledge. Use the universal sampler to collect a sliver of shed membrane as it lifts away. A missed attempt can be repeated without harming the animal.
4. Analyze the specimen and motion record at the pod. A short side-by-side replay shows how the wing folds translate into motorized hinges. Unlock the design permanently. Fabricate replacements from local materials without repeating the encounter.

**Handling tests.** Draw battery power during the stroke. Give the player steering and braking during the quiet glide. Test a short-range frame light, since both hands are occupied. Compare travel time, oxygen use and heat loss against swimming with improved fins. Check that players can stow the glider safely before gathering.

#### Crafting and inventory work

- [ ] CRAFT-01 — Prototype the main grid, equipment slots, belt, hands and adjacent container grids. Test belt-only quick swaps, cancellation, full grids, transfers and controller navigation. Verify each item has one location and contributes its weight once.
- [ ] CRAFT-01a — Tune loaded swimming against sprinting, cold exposure and panic. Verify items held in the hands count once and stored pod cargo does not affect the swimmer. Test pod capacity over the first several hours.
- [ ] CRAFT-01b — Define each resource's source, extraction method, yield, noise and replenishment interval. Test predator reactions to nearby extraction and quiet hand gathering.
- [ ] CRAFT-01c — Use the same sampler for biological and geological interactions on one dive. Test invalid attempts, retries, interruption and a full inventory. Verify the sample survives save and reload, and that unlocking a design requires returning a valid specimen for analysis.
- [ ] CRAFT-01d — Test mixed specimen types, empty and full cartridges, and transfer to the research station. Verify tooltips show current contents on mouse hover and controller focus, including after reloading a save.
- [ ] CRAFT-02 — Create an item and recipe dependency chart from starting supplies to escape. Include sources, yields, costs, unlocks, stations and substitutes. Check for circular dependencies.
- [ ] CRAFT-02a — Specify instant and timed jobs, interruption by power loss, output space and any dismantling refunds. Test the cell deadline with fabrication time included.
- [ ] CRAFT-03 — Define environmental strengths, module slot counts and tradeoffs for each suit. Test whether the starting suit still has a useful role after obtaining a pressure suit. Map each module and handheld variant to a separate recipe.
- [ ] CRAFT-03a — Exchange a carried tank underwater with full cargo. Verify both readings, continued draw and unchanged weight. Attempt to leave the tank slot empty or remove other protected equipment underwater, including by transfer or drop. Verify a warning and no movement on refusal. Repeat in breathable air, including caves and vehicles. Test fewer module slots, a full grid, inventory weight and save continuity.
- [ ] CRAFT-03b — Assign durability classes, damage triggers, impaired effects, wear rates and repair costs. Test a damaged tank or suit far from the fabricator and verify a viable return route.
- [ ] CRAFT-03c — Test battery sharing, replacement and partially used components. Compare charge spent during active use, idle time and storage across a full expedition. Verify suit modules never drain portable batteries.
- [ ] CRAFT-04 — Define a limited set of regional shelter components. Verify each required shelter supports an escape objective. Specify placement, previews, collision, connection, environmental limits, dismantling and refunds.
- [ ] CRAFT-05 — Define how built shelters provide light, heat, oxygen, storage and any power. Test relocation, loss of services, blocked exits, saving and reloading.
- [ ] CRAFT-06 — Balance gathering time against exploration. Run a minimum-resource playthrough and a builder-heavy one. Verify optional construction cannot consume the only path to escape.
- [ ] CRAFT-07 — Design vehicle progression, handling, access limits, lighting, maintenance and recovery. Test its effects on streaming, survival range, navigation and predator behavior. Remote devices and fast travel remain open.
- [ ] CRAFT-08 — Verify first-time players find the scanner, identify loose materials after pickup and retain discoveries through save and reload. Check recovery from a depleted battery before fabricator repair.
- [ ] CRAFT-09 — Price the first equipment recipes against measured hauls. Track trips per item, shared materials, forced repeat visits and whether a two-handed travel tool remains useful in darkness.

- [ ] CRAFT-10 — Test the full glider research sequence with starter gear. Verify missed scans and missed samples are recoverable, and that observation alone cannot unlock the recipe.

### Interface and accessibility

**Director rule for all future UI · 19 December 2026.** Let visuals communicate state and progress. Limit visible text to section labels, essential control and item names, warnings and important narrative or gameplay details. Avoid narrating individual steps or repeating what a button, item, highlight or progress bar already shows. Keep accessible names and announcements available to assistive technology.

#### Choosing the UI style

**Keybinds** · Show only the keycaps and action labels over the scene, with full transparency behind them in every context. The separate player error notification retains its dark backing.

**Director decision · 18 December 2026.** Ask who could see the information and what produced it. Keep the distinction consistent across prototypes.

| Source | Presentation | Examples |
| --- | --- | --- |
| A device or instrument in the story | Use its own physical surface and established typography. Keep it self-contained. Show faults, readings and consequences without input keys or menu graphics. | The bank says REPLACE POWER CELL. The clock warns of shutdown. The wrist displays the diver’s log. |
| A reachable object under the player’s aim | Use the existing sulfur-green reticle, key glyph and short interaction verb. Keep availability counts and error messages out of the prompt. | A damaged socket offers [E] INTERACT in the same position as the hatch and locker offers. |
| The player managing information or controls | Use the clean inventory layout, plain sans text and outlined keycaps. Inventory represents the diver mentally taking stock of carried objects. It has no physical computer screen. | Inventory, options, other menus and the contextual bottom controls share this style. |
| The game explaining a refused player action | Use the same temporary clean notification as Belt empty. Give the reason once, after the attempt. Keep the underlying interaction available when appropriate. | MISSING POWER CELLS when the diver tries installing a cell without carrying one. |

The same situation can involve several surfaces. A failing cell is a condition the bank can report. The diver’s lack of a spare is a reason the player cannot complete an action. The bank never reports the contents of the inventory. Keep alarms produced by equipment in the fiction, even when urgent.

**Universal error presentation.** Reuse the belt refusal notification for player errors. On the 1600 × 900 reference frame, center a 300 × 32 dark translucent strip at (800, 536) under the aim. Use the existing bold 18 px sans error color and 2.5 second refusal lifetime. No key, instrument glow or duplicate device message. Use active input mappings in prompts and controls. See the [comparison](P02/Reports/Step-04/index.html#alerts).

**Director rule · 18 December 2026.** Reserve instrument lettering, glow and scan lines for physical screens. Match the current inventory footer with white outlined keycaps, paired caps for chords and bold gray action labels. Keep the same bottom row inside and outside inventory, changing its actions with context. Preserve the sulfur-green hatch reticle and its key and verb layout. The interaction key stays beside the reticle. Use LMB for a held tool’s primary action, including flashlight toggle and hold to scan. The raised wrist and open inventory take input priority.

#### D44 · Visor instruments

**Confirmed.** Anchor the interface in physical equipment. Use the lettering, dials and signal traces of 1980s computer consoles. The starting helmet displays only vital dials, the directional pod signal, warning symbols and contextual interaction prompts. Keep the center clear. Place charge indicators on the held device where possible. Advanced helmets can add instrumentation.

Use dials for health, food, hydration and oxygen. A single center reading can show the current value. Show oxygen as remaining volume so players can learn their consumption rate. Use the [vertical thermometer](P01/Art/P01-Instruments.md#step-4--body-temperature) on visor and wrist. Its cap shows current body temperature and one to three chevrons show the direction and rate of change. Reassess the shape in P02 if needed. Removing the helmet removes the entire visor display. A dedicated control raises a wrist monitor for checking vitals at any time, underwater or in air.

**Approved aesthetic.** [Starter visor study](P01/Art/Visor-P01-v01.png). Early technology from a near-future civilization. All in-world electronic displays use [monochrome green phosphor](P01/Art/P01-Instruments.md) with strong stationary scanlines and soft CRT bleed around every bright mark. Warnings use symbols, wording and brightness. Place oxygen and temperature low left, three smaller dials low right, directional waveform above. Example readings are illustrative. Keep critical readings legible through frost.

**D44a · Approved wrist monitor.** The [wrist study](P01/Art/Wrist-P01-v01.png) establishes a substantial forearm-mounted instrument with a worn ochre housing, recessed physical controls and a phosphor screen. The player lifts the device into view to read it. Fallout is a reference for the physical presence of a wearable computer. Keep Europa's own marine instruments and suit design.

Show a single rate on the [wrist monitor](P01/Art/Instruments/Wrist-review.html). Place tank depletion in L/min directly below remaining volume. Display 0.0 L/min whenever the player breathes independently of the tank. Omit the air-source label and use the upper screen space for the oxygen dial and thermometer.

#### D45 · Equipment and conditions

Use the left column for worn equipment, carry weight, then injuries and conditions. Place personal storage in the middle with hands and belt below. Show an open container on the right. Omit the rotating character preview. Follow D39 for inventory movement and time.

Show observable symptoms and treatment effects. Keep Trauma's underlying severity, minimum and unexplained causes hidden. A player may read about abnormal respiration long before understanding what provoked it. Distinguish temporary relief from a resolved condition.

#### D46 · Interaction

Change the reticle on a valid target and show a short contextual prompt. Use no object outlines. Keep first-person actions short and responsive, including significant interactions. Replace disposable components in inventory. A brief hand animation can play behind the interface. Keep equipment status on physical panels. The input glyph and action stay below the reticle in water and air. In the pod, show them once the visor opens fully.

#### D47 · Personal log

The protagonist interprets discoveries and records predetermined thoughts and intentions as evidence appears. Pod diagnostics report facts. The log gives the player a reason to act. Avoid permanent task lists and revealing undiscovered objectives. Check both timely repairs and the shutdown branch for stale or contradictory entries.

**Example after inspecting the failed filter.** “I can breathe in here. The tank gauge hasn't moved since I came through the hatch. I need to get the filter running before I go any deeper.”

#### D48 · Mapping progression

**P01 close-range target.** The player should lose sight of home shortly after leaving its immediate surroundings. Keep the strobe at full strength through 12 m and fade it out by 35 m. Beyond that, the acoustic signal and matching visor trace guide the return. Keep player guidance about expedition objectives for P02.

| Stage | What the player can learn |
| --- | --- |
| Starting helmet | Follow the pod's acoustic bearing and close-range strobe. No world map or persistent waypoint. |
| Improved equipment | Use a compass, persistent waypoints and depth readings. |
| Deployed devices | Place beacons and survey local terrain. Return trips build knowledge of the region. |
| Advanced structures | Display large holographic 3D maps of surveyed geometry, including vertically overlapping routes. |

Mapping is a major exploration activity. Link each step to devices and structures the player builds. Decide survey range, coverage sharing, persistence and how lost devices affect previously collected data during the mapping design pass.

#### Interface work

- [ ] UX-01 — Map every screen and transition from first boot to credits, including new game, continue, save selection, pause, options, inventory, crafting, building, journal and game over.
- [ ] UX-02 — The P01 thermometer, frost and heat warnings are integrated. Verify players can tell warming from cooling in darkness and still read oxygen warnings and navigate at maximum frost.
- [ ] UX-03 — Design onboarding and returning-player reminders. Verify players can recover their current objective and location after a long break without spoiling new discoveries.
- [ ] UX-04 — Provide remapping, sensitivity, inversion, hold/toggle choices, focus navigation and correct input prompts. Check every menu and action with controller alone and with keyboard and mouse.
- [ ] UX-05 — Test adjustable text and interface scale, contrast, color-independent cues, captioned critical sounds, subtitle readability, volume groups and reduced flashing. Preserve navigation for players who cannot rely on stereo sound.
- [ ] UX-06 — Test field of view, head motion, roll, camera shake, brightness calibration and motion options. Decide pause behavior and assist settings for survival and combat.
- [ ] UX-07 — Decide launch languages, units and fonts. Externalize strings, test expanded text and verify translations in context, including warnings and tutorials.
- [ ] UX-08 — Verify complete visor removal in air, wrist access in both environments and legible charge on a held device. Compare wrist and visor readings through a hatch crossing.
- [ ] UX-09 — Check that condition details support treatment without revealing hidden Trauma values. Test short interactions, no outlines and inventory component swaps on both inputs.
- [ ] UX-10 — Follow the opening log from fresh and interrupted saves. Check early discoveries, out-of-order repairs and shutdown recovery. Confirm the protagonist only knows what the player has encountered.

### Art and animation

**D07a · Game-wide visual target.** Follow the approved [visor and wrist references](P01/Art/ART-DIRECTION.md) throughout the game. Use semi-realistic modeling and textured materials, near-black water, blue-grey light scattered through underwater fog, warm cabin lighting and restrained instrument glow. First Sound established feasibility. Its geometry, textures, lighting colors and water clarity do not set the production standard.

The [v02 industrial studies](P01/Art/P01-Gallery.html) are the approved reference for player technology throughout the game, including vehicles and structures. Shape equipment around gloved operation, impact protection and field repairs. Show moderate wear where hands, boots and tools make contact. Follow the [industrial construction guidance](P01/Art/ART-DIRECTION.md#industrial-construction). Terrain models, surface textures and living organisms remain open for separate refinement.

**Confirmed.** The art owner creates all visual assets, using Blender for 3D models. Keep editable source files alongside game exports. Record export requirements with the Unreal programming owner before integration.

- [ ] ART-01 — Approve a visual guide with scale references, shape language, materials, color, lighting and example views inside the pod, at its light boundary and in a living biome.
- [ ] ART-02 — Prove the Blender workflow with a pod component and animated organism. Verify units, axes, pivots, UVs, textures, materials, rig, animation, collision, detail levels and reimport in the selected engine.
- [ ] ART-03 — Inventory and create the station and expedition assets visible in the approved story, elevator, shaft, wreckage, escape pod exterior and interior, hatch, fixtures and working devices.
- [ ] ART-04 — Build environment kits for ice, rock, caves, seabed, trenches, deposits and unique landmarks. Check repetition, seams, navigation silhouettes and collision at player scale.
- [ ] ART-05 — Model, texture, rig and animate flora, fauna and predators. Verify scale, locomotion, turns, transitions, emissions and interaction cues in their habitats.
- [ ] ART-06 — Produce first-person body parts, suit, handheld objects, equipment, pickups, crafted items, construction pieces and animations for approved actions.
- [ ] ART-07 — Produce water rendering, suspended particles, bubbles, light attenuation, bioluminescence, impact effects and damage cues. Test readability, flashing and performance in the busiest scene.
- [ ] ART-08 — Complete interface art, icons, type treatment, title screen, ending, credits and store imagery. Review at supported aspect ratios and resolutions.

### Sound and music

**D07b · Open water.** Build an immense, dark space through very low, slowly shifting water rumble, soft currents and rare distant movements of uncertain origin. Keep the acoustic environment natural and detailed even when the equipment looks retro. See the [sound guide and original listening study](P01/Art/Audio/SOUND-DIRECTION.md).

**Confirmed.** The art owner creates all music and sound effects. The opening requires alarms, stressed machinery, tremors, the unexplained wail and the violent transition to isolation.

- [x] AUD-01 — [Sound guide](P01/Art/Audio/SOUND-DIRECTION.md) defines pod air, suit interior, open water, distance, direction, obstruction and changes of space.
- [ ] AUD-02 — Create and integrate loops and variations for machinery, hatches, breathing, movement, life support, alarms, equipment, gathering, crafting, building, combat and interface feedback. [First prototype mix](P01/Art/Audio/P01-Listening.html) integrated with eight offline checks passed. Listening approval and live device testing remain open.
- [ ] AUD-03 — Create biome beds, ice movement, creature calls, predator cues and the opening sequence. Verify useful sounds remain intelligible when alarms, music and threats overlap.
- [ ] AUD-04 — Compose original music for approved narrative beats and exploration states. Define where silence belongs. Test transitions, looping, interruption, death and reload.
- [ ] AUD-05 — Decide whether dialogue or recordings are voiced. If approved, plan scripts, performance rights, editing, localization, subtitles and integration.
- [ ] AUD-06 — Archive editable sessions, stems and masters. Check loudness, dynamic range, clipping, repetition, spatial mix and independent volume controls on headphones and speakers.

### Engineering and tools

- [x] TECH-01 — Compare the [First Sound demos](P01/FIRST_SOUND.md) and record the director’s engine choice in [D08](#engine-comparison). Performance and production workflow tests remain under TECH-02, TECH-04 and ART-02.
- [ ] TECH-02 — Set measurable budgets for frame time, memory, loading, install size, active creatures, lights and geometry on named minimum and recommended hardware. Capture baseline profiles.
- [ ] TECH-03 — Define ownership of player, world, simulation, UI and save state. Create editable data for items, recipes, habitats, encounters and story triggers. Validate missing references automatically.
- [ ] TECH-04 — Evaluate Unreal World Partition with vertically stacked caves and a trench. Verify loading, distant simulation, creature movement, collision and persistence across boundaries. Measure stalls and memory at the fastest approved travel speed.
- [ ] TECH-04a — Measure the farthest visible cue under the strongest lights. Load terrain and collision beyond it with enough margin for the fastest vehicle, a favorable current and slow storage. Test sudden turns, reversals and vertical dives for pop-in and stalls. Keep offscreen sounds and threats continuous across boundaries.
- [ ] TECH-04b — Profile what the GPU still draws beyond visible range. Cull hidden geometry where safe. Prioritize LOD work where measured costs or visible transitions justify it, especially in dense forests and creature groups.
- [ ] TECH-05 — Specify save slots, checkpoints, autosaves, backups, schema versions and migration. Persist player, inventory, structures, harvested resources, objective flags and relevant creature state. Test interrupted writes and incompatible saves.
- [ ] TECH-06 — Provide development tools for teleporting, inspecting survival rates, displaying AI state, validating routes, spawning test items and reproducing defects. Disable development controls in shipping builds.
- [ ] TECH-07 — Automate clean imports, validation, smoke tests, versioned packaging and artifact storage. Verify another clean workspace can produce a playable build from archived sources.

## Production inventories

Create linked registers as soon as their first entries are approved. Keep the master tasks open until every required member passes review. Use one ID across design notes, source filenames, engine data and test reports.

| Register | Fields to capture for each entry |
| --- | --- |
| Locations and routes | ID, map position, depth, currents, breathable air, entry and exit, swim time, light, temperature, landmarks, required equipment, resources, encounters, story beat, test status |
| Species | ID, habitat, ecological role, behavior, sensory cues, interactions, model, animation set, sounds, performance cost, approval |
| Items and structures | ID, purpose, source, weight, grid footprint, stack limit, equipment slot, variant, durability class, replaceable component, power type, research, components, station, fabrication time, use, recovery, model, icon, audio, save behavior, tests |
| Story and objectives | ID, trigger, prerequisites, content, delivery, journal update, alternate order, localization, completion flag |
| Art and audio | ID, brief, owner, estimate, source path, authorship and rights, export settings, game reference, variants, budget, review, integration test |
| Test and issue log | ID, build, hardware, save, reproduction steps, expected and observed results, severity, owner, fix, retest evidence |

## Engine comparison

**D08 · Unreal Engine 5.9 selected.** The director found the [First Sound demos](P01/FIRST_SOUND.md) closely matched overall and preferred Unreal’s lighting. Both used the same Blender models and sound assets. World streaming remains a reason to explore Unreal further. The demos used custom sector loading, so World Partition still needs testing under TECH-04.

Use Unreal for new work. Keep the Godot demo as a reference and preserve the original Blender and audio sources. Revisit a port only if a concrete blocker justifies the cost of rebuilding engine-specific systems and content.

The critical view is a light sweeping across a nearby, finely textured ice wall while something luminous passes behind it and the ocean disappears into black. Most of our time is spent submerged. Surface waves and coastline tools have little weight here. We need convincing light falloff, legible motion in murky water, precise spatial sound and smooth movement across vertically stacked regions.

### Original shortlist · historical rationale

**1. Godot 4 — best starting fit for ownership and distribution**

- **Advantages.** No seat fees, revenue threshold or engine royalties. Keep editable Blender sources and use [glTF/GLB imports](https://docs.godotengine.org/en/stable/tutorials/assets_pipeline/importing_3d_scenes/available_formats.html). The [Windows export](https://docs.godotengine.org/en/stable/tutorials/export/exporting_for_windows.html) can ship as an executable and data pack. Text scenes and scripts make changes easy to inspect. Include the [MIT notice](https://godotengine.org/license/) and applicable third-party notices.
- **Costs.** Plan for custom region loading, persistence and creature paths through open water. [Built-in volumetric fog](https://docs.godotengine.org/en/stable/tutorials/3d/volumetric_fog.html) requires Forward+. Budget a cheaper water effect for low settings. Test fast flashlight turns for smearing and thin ice walls for light leaks.
- **Decision rule.** Prefer Godot if the same encounter stays readable on the minimum PC and the time to author and stream one representative region is affordable across the full map.

**2. Unreal Engine 5 — strongest alternative for visual and world-building tools**

- **Advantages.** [World Partition](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-in-unreal-engine) supplies automatic distance-based streaming. [Volumetric fog](https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-fog-in-unreal-engine) offers adjustable lighting quality. These could save substantial authoring time. Test stacked caves sharing the same horizontal coordinates.
- **Costs.** Budget for a heavier development workflow, packaging and shader compilation. Test conventional lighting alongside higher-end effects so entry-level players retain the same navigational clues. World streaming still needs integration with persistent shelters and creatures.
- **Terms.** Under Epic’s [game license](https://www.unrealengine.com/license), development of this public game is free without paid engine seats. Standard royalty is 5% of eligible worldwide gross revenue above the first $1 million lifetime per product, subject to exclusions. Epic Games Store sales are exempt. The [royalty addendum](https://www.unrealengine.com/eula/unreal) covers release notices, quarterly exclusions and the qualifying 3.5% Launch Everywhere rate. Model these against planned stores before committing.
- **Decision rule.** Favor Unreal if it materially reduces region production time or delivers a critical visual effect Godot cannot sustain within budget on the same hardware.

**3. Unity 6 — flexible C# production option**

- **Advantages.** C# tooling and a choice of rendering pipelines. The Universal Render Pipeline (URP) is the first candidate for a wide hardware range. The High Definition Render Pipeline (HDRP) includes richer fog controls. See the [pipeline comparison](https://docs.unity3d.com/6000.0/Documentation/Manual/render-pipelines-feature-comparison.html).
- **Costs.** Budget custom scattering and local beam effects for URP, or validate HDRP on minimum hardware early. Maintaining both would duplicate shader and graphics testing. Check dependency licenses and upgrade costs for any third-party tools.
- **Terms.** [Personal eligibility](https://unity.com/pages/license-compliance) uses a $200,000 total-finances threshold over the preceding 12 months, with rules for funding and client work. [Pro](https://unity.com/products) starts at US$2,310 per seat annually. Unity [cancelled the Runtime Fee](https://unity.com/blog/unity-is-canceling-the-runtime-fee). Budget for subscription changes if funding rises before launch.
- **Decision rule.** Move Unity up if a tested C# workflow or specific tool cuts enough production time to justify subscription exposure and water rendering work.

### Other viable PC engines

| Engine and terms | Potential advantage | Reason for lower priority |
| --- | --- | --- |
| [Stride](https://www.stride3d.net/download/) · MIT | Royalty-free C# development with a 3D editor. | Verify the whole rigged-creature, lighting and region workflow before relying on it. Limited reason to switch from Godot unless the C# workflow wins. |
| [O3DE](https://github.com/o3de/o3de) · Apache 2.0 | Open source with extensive rendering and engine customization. | Building and maintaining a modular engine toolchain could divert time from the world and survival systems. |
| [Bevy](https://github.com/bevyengine/bevy) · MIT or Apache 2.0 | Rust and data-driven simulation suit a large ecology. | A code-first workflow would need an efficient visual process for placing and revising thousands of authored details. |
| [Flax](https://flaxengine.com/licensing/) · free development, 4% above $250,000 per calendar quarter | Attractive commercial threshold for slower sales. | A concentrated launch quarter can incur royalties early. Verify tooling and plugin support against the shortlist. |
| [CRYENGINE](https://www.cryengine.com/support/view/licensing) · 5% after the first $5,000 annually per project | Worth considering for richly lit natural environments. | Low royalty threshold and advance release notification. Surface terrain strengths matter less in submerged caves. |
| [UNIGINE Community](https://unigine.com/products/community/licensing) · commercial use below $100,000 revenue or funding in the previous 12 months | Interesting for large environments and simulation. | Resolve paid licensing early if funding grows. Validate game-specific tools and distribution before investing. |

Terms reviewed 14 December 2026. Recheck the applicable agreement at adoption, funding changes and release. Store commissions, signing, hardware, middleware and third-party assets are separate costs.

### Follow-up validation in Unreal

1. **Agree on hardware.** Name a minimum PC and a mainstream PC. Start with Windows x64 as a test target only. Proposed targets are 1080p at 30 fps on low and 60 fps on mainstream hardware, approximately 33.3 and 16.7 milliseconds per frame. Record internal resolution and any upscaling. These are targets, not published requirements.
2. **Use identical content.** Export a Blender pod, a shelf above a cave, a detailed wall, a rigged swimmer and glowing organisms. Match light reach, apparent water density, camera path and sound cues. Keep the predator stress test separate from the quiet narrative opening.
3. **Stress visibility.** Sweep a vehicle lamp across particles and a nearby base. Compare depth-based absorption and limited beam effects on low with local volumetrics on high. Reduce shadowed lights and particles first. Neither setting should reveal a hidden route or obscure a critical warning. Darkness alone does not stop the GPU drawing objects.
4. **Stress traversal.** Cross region boundaries at vehicle speed, descend through stacked spaces, turn back abruptly, then save and reload beside a built shelter. Test swimming creatures moving above and below obstacles. Record loading stalls, peak RAM and VRAM, and state errors.
5. **Measure distribution and iteration.** Time a model revision through reimport and packaging. Install the build on a clean PC without the editor, test both input schemes, patch it and reload an old save. Record download size, prerequisites, first launch, median and 99th-percentile frame time over repeated runs.
6. **Review feasibility.** Record build captures, authoring hours, performance and costs against the agreed targets. If a target is missed, profile the cause and test adjustments in Unreal before considering a port.

## Verification and release checklist

### Quality assurance

- [ ] QA-01 — Agree on supported hardware, operating systems, displays, input devices, audio configurations and quality presets. Assign coverage and pass thresholds before beta.
- [ ] QA-02 — Test a fresh start through escape on each supported platform. Include minimum gear, heavy building, early discoveries, missed clues, exhausted resources and repeated deaths.
- [ ] QA-03 — Test saving and quitting during critical transitions, near hazards, after building and before the ending. Verify old saves, corrupt data recovery, storage exhaustion and cloud conflicts if applicable.
- [ ] QA-04 — Profile dense biomes, long sessions, rapid traversal and large bases. Compare worst-case frame times, memory growth and loads with TECH-02 budgets.
- [ ] QA-05 — M1 closed with [one player response](P01/Playtests/P01/Results.csv). Continue uncoached tests at M2 and beta. Record first safe return, reasons for deaths, navigation failures, fear versus frustration, downtime and objective comprehension. Retest changes.
- [ ] QA-08 — Time a fast first clear and an optional-content run. Log pod departures, returns, maintenance time, session breaks and late-game travel. Check D06 without introducing real-time gates or padding.
- [ ] QA-09 — Test each D05 dependency across multiple outings and verify the ending still works when optional aids are skipped.
- [ ] QA-06 — Complete accessibility, localization, audio, display and controller passes on packaged builds. Verify settings persist across restarts.
- [ ] QA-07 — Define defect severity and release thresholds. Proposed minimum is zero known blockers, save-loss defects or progression dead ends. Document accepted lower-severity issues and regression results.

### Distribution, launch and support

- [ ] REL-01 — Decide storefronts, business model, price, regions, launch languages, release timing, demo or early access strategy and support commitments. Identify account owners and submission lead times.
- [ ] REL-02 — Review title availability, authorship and licenses for assets, fonts, tools, libraries and any performances. Prepare credits, notices and applicable platform disclosures, ratings, privacy and data-handling materials.
- [ ] REL-03 — Decide achievements, cloud saves, offline behavior, crash reports and analytics. Verify approved integrations, consent where applicable and behavior during service outages.
- [ ] REL-04 — Prepare accurate store copy, screenshots, trailer, capsule art, requirements, content advisories, accessibility information, support contact and launch notes.
- [ ] REL-05 — Validate packaging, signing where needed, prerequisites, platform checks, installation, update, rollback, uninstall and save preservation on clean machines. Record build ID and artifact checksum.
- [ ] REL-06 — Record final QA results, known issues, submission status, rollback owner and director sign-off. Obtain explicit authorization before any external publication.
- [ ] REL-07 — After authorized launch, verify the public download and first run, monitor reports, triage critical issues and test the patch process. Archive source, releases, symbols, asset masters and recovery instructions.

## Change review

For each new idea, state the player problem or opportunity first. Trace its consequences through the game before adding it to the launch scope.

| Review question | Example if portable oxygen refills are proposed |
| --- | --- |
| What new choice does it create? | Carry extra oxygen or leave enough space and weight capacity to bring more samples home. |
| Which existing limits change? | Cold may become the only reason to turn back. The pod and outposts may lose value. |
| What else must change? | Recheck distances, cave exits, refill materials, warning cues, item persistence and escape shortcuts. |
| What does it cost to deliver? | Item model, animation, icon, sound, recipe, inventory behavior, tuning and regression tests. |
| What is the smallest useful test? | Compare the same cave trip with and without one refill. Watch whether route planning still matters. |
| How do we decide? | Record the result, production cost, displaced work and director decision to accept, revise, defer or reject. |

### Initial risks

| Risk | Early warning | First response |
| --- | --- | --- |
| Darkness obscures the game | Players navigate by staring at the HUD or maximizing brightness. | Test landmark contrast, light falloff and acoustic cues before increasing overall brightness. |
| Survival becomes repetitive | Every outing ends for the same reason or requires long chores. | Compare trip logs and separate the timescales of heat, breathing and provisions. |
| Handcrafted space exceeds capacity | One finished region takes longer than the production estimate allows. | Measure M2 throughput and reduce repeated space before cutting unique discoveries. |
| Bases undermine danger or block progress | Players bypass every threat or trap themselves with construction. | Test placement rules, supply costs, recovery and alternate routes. |
| The open world breaks story order | A player finds the final site early and loses the objective chain. | Test early arrival and make essential clues recoverable. |
| The opening promises more than the ending delivers | Players finish without understanding what their investigation resolved. | Review the opening and ending together at storyboard and alpha stages. |

## Decision log

| ID | Date | Status | Decision and implications |
| --- | --- | --- | --- |
| BASE-01 | 2026-12-14 | Confirmed | *Europa: Entrenched* is a first-person 3D survival game with ambient horror, a sole survivor, an escape pod and an escape objective through Europa's ice. |
| BASE-02 | 2026-12-14 | Confirmed | The open world uses fixed, hand-designed terrain. Plan authored routes, biomes and landmarks. |
| BASE-03 | 2026-12-14 | Confirmed | Temperature, oxygen, food, water, darkness, alien life, predators, gathering, crafting, building, equipment and underwater combat belong in the design. |
| BASE-04 | 2026-12-14 | Revised by BASE-05 | The creator directs and designs. Engine selection is joint. Planning precedes implementation. |
| BASE-05 | 2026-12-15 | Confirmed | GPT manages the project, evaluates ideas, maintains design documentation and creates all game assets, including Python scripts for art production. Claude Fable 5.2 owns Unreal code and scripts only. See [project responsibilities](#project-responsibilities) for the 21 December decisions on delegated editor work, Unreal builds, packaging, gameplay verification and coordination on shared tasks. |
| REV-02 | 2026-12-14 | Confirmed | [D01–D07](#first-decisions) establish PC solo scope, story direction, opening mood, failure constraints, survival balance, pacing and art direction. |
| D08 | 2026-12-14 | Confirmed | The director selected Unreal Engine 5.9 after preferring its lighting in First Sound. Keep Godot as a reference. Reconsider a port only if necessary. |
| D09 | 2026-12-14 | Confirmed | Regional temperatures, additive suit protection, activity and temporary fueled devices affect body temperature. Show it on a numberless dial with frost during hypothermia. |
| D10 | 2026-12-14 | Confirmed | Powered interiors replenish oxygen automatically. Living sources provide small boosts. Exertion costs oxygen and equipment extends endurance. |
| D09a | 2026-12-15 | Confirmed | Insulation influences both target body temperature and how quickly the body approaches it. Additional rate modifiers and their values remain open. |
| D11 | 2026-12-15 | Confirmed | Restore four damaged pod systems. Fabricate and install replacement cells before shutdown for permanent pod power. |
| D11a | 2026-12-15 | Confirmed | Pod repair comes first. Internal panels count down to total shutdown. Test 60 minutes before settling on the duration. |
| D11b | 2026-12-15 | Confirmed | Shutdown ends the game on harder difficulties. On Standard, the player returns to the powered pod after a gap in awareness. |
| D11c | 2026-12-15 | Confirmed | Display the clock and time since shutdown. Acute hypothermia and injuries requiring the sole medkit create immediate costs. The missing-time incident leaves a minor to moderate permanent trauma increase. |
| D11d | 2026-12-15 | Confirmed | The blackout preserves food, water and oxygen. If the kit is spent, the player carries a manageable injury penalty until they fabricate and use a replacement. |
| D12 | 2026-12-15 | Confirmed | Start in suit only. Emergency supplies are stored in the cramped, stationary pod pressed against the ice, with windows to the sides and below. |
| D13 | 2026-12-15 | Confirmed | Regional shelters extend exploration. Functional environmental systems maintain neutral temperatures. Structures and vehicles use self-replenishing, damageable cells. Unease persists inside. |
| D14 | 2026-12-15 | Confirmed | Trauma can develop or worsen throughout the game. Hyperventilation and panic increase oxygen use from the first severity level. |
| D14a | 2026-12-15 | Confirmed | Mild spikes can pass. Consumables provide fading relief, while long-term treatment permanently reduces severity above the minimum. |
| D14b | 2026-12-15 | Confirmed | Isolation is a narrative theme. Elapsed time never adds trauma. Only major events, avoidable or unavoidable, can raise the permanent minimum. |
| D14c | 2026-12-15 | Confirmed | Trauma has mechanical effects from onset. Its cumulative impact may take hours to recognize across expeditions. |
| D14d | 2026-12-15 | Confirmed | Mild Trauma can precede shutdown. Ordinary deaths raise current severity only. Pod shutdown is the first possible major Trauma event on Standard. |
| D15 | 2026-12-15 | Confirmed | Gather loose samples by hand, use tools and vehicles for deposits, and harvest biological materials. Resources slowly replenish. Powered extraction can attract predators. |
| D16 | 2026-12-15 | Confirmed | Scanning natural sources informs new designs. Fabricate components and finished items at the standard unit. Only structures and vehicles need an additional station. |
| D16a | 2026-12-15 | Confirmed | Research requires a valid physical sample obtained through interactive use of equipment. |
| D16b | 2026-12-15 | Confirmed | A separate scanner and one universal sampler cover field research. Samples are valid or invalid. Bring valid specimens back to a shelter for analysis. |
| D16c | 2026-12-15 | Confirmed | Integrated universal cartridges hold specimens. Tooltips show their contents. |
| D17 | 2026-12-15 | Confirmed | Weight and grid space constrain suit and pod storage. Load affects swimming, oxygen and heat. Swap items into hands without a hotbar. |
| D17a | 2026-12-18 | Confirmed | Two physical belt positions for P02 and a single Hands slot. Radial selection exchanges the held and selected tools. |
| D18 | 2026-12-15 | Confirmed | Environmental base suits accept transferable modules. Equipment can be swapped in the field. Better modules and handheld devices are separate items. No in-place upgrades. |
| D18a | 2026-12-15 | Confirmed | Eight equipment slots. Base suits include gloves and determine carrying capacity. Main grid dimensions stay fixed. |
| D19 | 2026-12-15 | Confirmed | Equipment uses event damage or use-based degradation. Repair at the fabricator and swap replacement components in inventory. |
| D19a | 2026-12-15 | Confirmed | Supply hand-gathered materials directly to the broken pod fabricator for manual repair. |
| D20 | 2026-12-15 | Confirmed | Shared long-lasting portable batteries drain during active use only. Suits need no batteries and modules are self-sustaining. |
| D21 | 2026-12-15 | Confirmed | Depth limits trigger warnings and rising damage-event risk. Degradation items are unaffected. Advanced helmets display depth. |
| D22 | 2026-12-21 | Revised | Allow direct Oxygen Tank exchange underwater. Require breathable air to leave the tank slot empty or change the helmet, suit or breathing apparatus. |
| P02 Step 06 · Tank slot | 2026-12-21 | Director decision | [Docking a tank](P02/HANDOFF.md#persistent-filter-tank-slot) frees its cargo space or worn slot. A requested refill continues with the screen closed. Drag it back to cargo or right-click and choose Equip. With another tank worn, exchange them and stop transfer. |
| P02 · Inventory actions | 2026-12-21 | Director decision | Prioritize available interactions, then equipment or hand and belt placement, then movement. Stow goes out to storage. Take goes into suit cargo. Inspect comes last. Equip swaps tanks if one is already worn. |
| D23 | 2026-12-15 | Confirmed | Changing global currents affect swimming and vehicles. Advanced helmets display the flow. |
| D24 | 2026-12-15 | Confirmed | Include biological hazards. Allow risky scouting while requiring specialized equipment for regional objectives. |
| D25 | 2026-12-15 | Confirmed | One sediment-walled ocean basin. Target at most about 30 minutes to cross in the fastest late-game vehicle. |
| D26 | 2026-12-15 | Confirmed | Roughly 100 m of water above the starting plain. Only trenches, crevasses and selected caves lead beyond 1,000 m. |
| D27 | 2026-12-15 | Confirmed | Outward travel reveals more complex biomes and regional research. Deeper exploration demands advanced pressure protection. |
| D28 | 2026-12-15 | Confirmed | Rare hidden air caves allow unlimited breathing and gear changes without refilling tanks. They may hold predators and oxygen-dependent resources. |
| D29 | 2026-12-15 | Confirmed | Early hints of intelligence remain ambiguous. Recognizable ruins and broken alien technology appear only at extreme depths. |
| D30 | 2026-12-15 | Confirmed | Keep sightlines short at every progression tier. Prioritize spatial streaming and nearby detail over distant LOD production. |
| D31 | 2026-12-15 | Confirmed | Distinct cold and warm directions extend into underground regions. Compass orientation remains open. |
| D32 | 2026-12-15 | Confirmed | Follow the ice on the first swim. Descend terraced rock later. A Barrens cave material is required for progression. Predators are rare, solitary and confined to the floor and caves. |
| D33 | 2026-12-15 | Confirmed | Each region contains a required escape item. Greater pressure tolerance opens deeper areas in previously visited regions. |
| D33a | 2026-12-15 | Confirmed | Conceal the regional items until later progression. The first recovery leaves their purpose unknown. |
| D34 | 2026-12-15 | Confirmed | Terrain guides resource placement. Refining uses normal fabricator recipes. The final power repair trip requires a rare natural cave material. See D34a for identification. |
| D35 | 2026-12-15 | Confirmed | Target slightly under one expedition per significant Barrens item across several crafts. Keep vehicles for later and tie specialized suits to research in their respective regions. |
| D34a | 2026-12-15 | Confirmed | Include a scanner in emergency supplies. Target 8–12 basic materials. The required repair cave introduces the first breathable air pocket. |
| D36 | 2026-12-15 | Confirmed | Research a ray-like swimmer to develop a two-handed powered glider that mimics its wing stroke and extended glide. |
| D37 | 2026-12-15 | Confirmed | Semi-realistic swimming, upright orientation with banking, slower vertical travel, automatic buoyancy and exertion symptoms without a stamina bar. |
| D38 | 2026-12-15 | Confirmed | Full first-person body, restrained visor displays and quick automatic helmet transitions. Single bottom hatch. No general jump action for now. |
| D39 | 2026-12-15 | Confirmed | Stop swimming to open inventory. Drift and time continue. Allow underwater food and medication, gathering in motion and handheld swaps outside sprints. |
| D40 | 2026-12-15 | Confirmed | Combine health with seven physical conditions and Trauma. Distinguish natural recovery, temporary symptom relief and treatment. |
| D41 | 2026-12-15 | Confirmed | Thermal and oxygen emergencies cause complications and possible blackout. Powered cabin air works before tank filtration is repaired. |
| D42 | 2026-12-15 | Confirmed | Eat and drink multiple times in the first hour. Research edible species, capture ingredients and process ice until ocean filtration becomes available. |
| D43 | 2026-12-15 | Confirmed | Ordinary deaths increase Trauma and preserve some consequences while losing some expedition gains. Exact losses and severity increments remain open. |
| D44 | 2026-12-15 | Confirmed | Minimal 1980s visor instruments, oxygen volume and a wrist monitor available in air and water. |
| D45 | 2026-12-15 | Confirmed | Equipment inventory includes injuries and conditions. Keep Trauma partially concealed. Omit a character preview. |
| D46 | 2026-12-15 | Confirmed | Contextual reticle and prompts, no outlines, short physical actions and inventory component swaps. |
| D47 | 2026-12-15 | Confirmed | Predetermined personal log entries follow discoveries and express the protagonist's intentions. |
| D48 | 2026-12-15 | Confirmed | Devices and structures advance navigation from acoustic guidance to holographic 3D surveys of Europa's largest ocean. |
| D49 | 2026-12-15 | Confirmed | First-person model sway follows mouse movement. Test tuning and controller parity in Prototype 01. |
| D50 | 2026-12-15 | Future concept | Player-installed lines between surfaces enable high-speed transit. Scope and mechanics remain open. |
| P01 | 2026-12-15 | Approved | Begin The Return Swim under the approved prototype scope and starter visor aesthetic. |
| P02 | 2026-12-17 | Step 02 review | [The First Hour](P02/PROTOTYPE_02.md) covers all five vitals, the full inventory foundation, gathering, crafting and limited Barrens exploration. Restore filtration and replace the power cells using a required placeholder from an otherwise empty air cave. Saving and loading move to P03. |
| P01 Step 4 | 2026-12-17 | Complete | Director fully approved the 10:22 build after the flashlight, hatch rim and repeated-input fixes. [Closeout](P01/HANDOFF.md#prototype-01-closeout). |
| P01 Step 3 | 2026-12-16 | Complete | Director approved the 21:23 build with reticle prompts in both environments. [Report and review](P01/HANDOFF.md#step-3--fable-report). QA-05 remains open. |
| D44a | 2026-12-15 | Approved | Wrist monitor v01 establishes the physical design for Prototype 01. Fit and readability remain to be tested. |
| D07a | 2026-12-15 | Confirmed | The approved instrument concepts set the overall visual fidelity, color and industrial design of the game. Prioritize underwater fog, light falloff and material response in the first comparison. |
| D07b | 2026-12-15 | Approved | [Erebus Open Water v01](P01/Art/Audio/P01/Erebus-Open-Water-v01.wav) establishes the scale and unease of the ocean. Verify both qualities in the gameplay mix. |

### Next review

Review the [P02 cabin revision](P02/HANDOFF.md) before advancing to equipment. The [first-hour test](P02/FIRST_HOUR.md) ends at shutdown or after both repairs. The wider M2 requirements remain open.
