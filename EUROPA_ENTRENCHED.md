# Europa: Entrenched

**Master design document and production checklist**

Revision 0.5 · 15 December 2026 · Concept and preproduction

**Current engine** Unreal Engine 5.9 · PC · [Decision D08](#engine-comparison)

**Current milestone** M0 — Agree on the game we intend to build

> You are the only person beneath Europa's ice. Your escape pod can keep you alive. Getting home means leaving its light behind.

## How to use this document

This is the source of truth for design decisions, outstanding work and release readiness. Start with the [design brief](#design-brief), review the [first decisions](#first-decisions), then work through the [milestones](#milestones). Use the [work register](#work-register) to track individual deliverables.

- **Confirmed** means the creative director has specified a direction. It says nothing about implementation progress.
- **Proposal** means a design or production suggestion awaiting review. All examples, targets and milestone boundaries below are proposals unless explicitly confirmed.
- **Open** means a decision is still needed. Record the answer and its consequences in the [decision log](#decision-log).
- An empty checkbox means outstanding work. Add **Active** or **Blocked** with a reason when appropriate. Check a box only when its acceptance condition has been met. Attach a link to the design, asset, build, test result or approval that demonstrates completion.
- Keep IDs stable. When a task grows, add child IDs such as SUR-02a. For deferred or cut work, record the decision and affected milestones so it cannot quietly disappear from scope.

**Creative direction and game design** belong to the creator. **Codex** provides design analysis, implements approved designs, creates the Blender art, music and sound effects, integrates content and runs verification where supported. We choose the engine together. The creative director approves scope, creative changes and release. Supported PC operating systems, budget and release date remain open. Both technical trials are complete. Full production awaits scope review.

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
| Safety is earned | Building or upgrading changes where the player can recover. Returning to shelter still feels like relief. |
| Escape gives exploration direction | A major discovery changes what the player understands about reaching the ice or what they can do to get there. |

## First decisions

### Confirmed direction · 14 December 2026

| ID | Decision | Remaining design work |
| --- | --- | --- |
| D01 | Solo PC game with keyboard and mouse or controller. Multiplayer is outside this project’s launch scope. | Choose PC operating systems, hardware floor and storefronts. Revisit multiplayer only as a possible later update or separate game. |
| D02 | Required progression triggers a predetermined escape sequence through the ice layers. Sparse storytelling relies on what players see and hear. The ocean should feel larger than anything the story explains. | Explore the damaged shaft later. A separate discovery is the preferred escape route. Thermal vents and ancient alien structures are possibilities. Neither is established lore. Decide the trigger, journey and final moment. |
| D03 | The first departure feels monumental through scale and implied proximity to something unseen. Very little happens. Relief upon return is brief. | Test how little sensory evidence is enough to make players wonder whether something is approaching. |
| D04 | Challenging from the outset, moderately punishing on standard difficulty. Death leaves no dropped inventory or corpse to loot. Plan additional difficulty modes later, potentially Hard and Ironman with permadeath. | Choose the cost, save rules and in-world explanation. A recurring gap in memory or perception, possibly connected to trauma, is an idea to explore. Keep its cause unresolved for now. |
| D05 | Survival depends equally on exploration, maintenance, building and combat. Neglect in each area has visible consequences that build over time. | Tune their importance over a series of trips. A quiet expedition can still be meaningful. |
| D06 | Target 15–20 hours for a fast first completion of required progression across roughly two weeks of repeat sessions. Optional routes and preparation can reduce difficulty. Aim for 5–30 minutes per expedition from the pod. | Measure direct and thorough playthroughs separately. Set the number of regions and trips from observed travel and preparation times. |
| D07 | Semi-realistic industrial science fiction. Advanced equipment shows crude construction and repairs. Bioluminescent flora and fauna, blind creatures and deep, distant wails define the ocean. | Use *After Earth*, *ARC Raiders* and *The Martian* as mood references. Approve original materials, silhouettes and sound studies. |

**D08 confirmed.** Use Unreal Engine 5.9 for ongoing development. See the [engine decision and comparison](#engine-comparison).

**D09 and D10 confirmed.** [Temperature and oxygen](#survival-and-the-escape-pod) interact through exertion. Sprinting can warm the player while consuming more of the oxygen needed to get home.

### World scale and visibility

**Confirmed.** The handcrafted region extends from elevated shelves to the ocean floor, with caves, crevasses, trenches and heat vents. Full exploration requires progression through the game. Darkness dominates even late in the journey. New devices, vehicle capabilities, technologies, creatures and discoveries give the player ways to read or traverse parts of it. The art can imply detail beyond the light.

**Proposal.** Give each reach upgrade a specific limit. A vehicle light could reveal a trench wall while leaving the bottom invisible. A luminous organism could trace a current across an otherwise empty void. Spend detail on objects within reach, surfaces swept by lights and shapes seen against a glow. Check silhouettes on low settings and close surfaces under the strongest late-game light.

### Survival dependencies to prototype

| Activity | Immediate benefit | Proposed consequence of repeated neglect |
| --- | --- | --- |
| Exploration | Locate new sources and safer passages | Nearby salvage thins out and familiar trips cost more time and oxygen. |
| Maintenance | Keep life support and travel equipment dependable | A visible decline in efficiency eats into the return margin. |
| Building | Establish recovery points beyond the pod | More of each distant trip goes to retracing the route and carrying supplies. |
| Combat | Drive persistent threats away from essential working areas | Repeatedly abandoning contested areas makes gathering and servicing remote sites riskier. |

Test a run that neglects each activity in turn. Players should notice the consequence, understand how to recover and have time to respond. Avoid a hidden neglect meter or a quota of fights. Check that pressure from one system cannot make the other three impossible to recover.

### Failure and continuity proposal

Test a blackout followed by a return to the last safe departure state. Restore inventory, harvested resources, construction and progress together so nothing is duplicated or left behind. The cost is time and unsaved progress. A brief discontinuity in a familiar sound could recur during ordinary play, leaving the player unsure what happened. Keep save rules explicit even if the fiction is ambiguous. Compare losing a five-minute trip with losing a thirty-minute one before choosing checkpoint spacing. Decide separately how quitting, crashes and any future permadeath mode work.


## Play structure

### Proposed expedition loop

**Prepare → venture out → observe and gather → decide whether to push on → return or reach shelter → recover and improve → choose a new lead.**

The important decision happens on the outward trip. A player might have plenty of breathing time left but be too cold to cross a trench and swim back. They can mark the far wall, return to warm up, then come back prepared. If every trip ends because the same meter runs out first, revisit the costs and geography.

| Horizon | Player goal | Evidence of progress |
| --- | --- | --- |
| First minutes | Regain control, understand the alarm and locate life support | Identify how to recover heat and breathing supply before leaving. |
| First outing | Explore the edge of the pod's light and bring something back | Recognize the return route and use a gathered material. |
| Early game | Extend safe travel beyond the pod | Reach a known landmark that was previously too costly to visit. |
| Middle game | Connect biomes, develop shelter and investigate the disaster | Use a new route, piece of equipment or outpost to pursue a credible escape lead. |
| Late game | Assemble and execute an escape plan | Demonstrate mastery of survival, navigation, construction and encounters on the way through the ice. |

### Proposed first playable expedition

This is a small experiment to evaluate the premise. Its locations, mechanics and rewards are provisional.

1. Wake, orient yourself and use the pod’s basic life support. Let the alarms subside before opening the hatch.
2. Cross the edge of the pod light. A nearby shelf ends. Below it there is no visible floor. Leave space for the player to stop and look back at the shrinking pod.
3. Place a single useful piece of salvage within easy reach. On the way back, a low sound seems closer the second time. No visible source, pursuit, combat or explanatory dialogue.
4. Close the hatch. For a moment only breathing and the heater are audible. A faint vibration passes through the hull. End the first outing here.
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

- [ ] MOV-01 — Decide swimming orientation, vertical controls, roll, inertia, sprint cost, collision and braking. Test precise movement through tight caves and open-water turns with each input type.
- [ ] MOV-02 — Define movement inside dry or flooded spaces, hatch transitions, equipment handling, hands and body visibility. Test entry and exit with full inventory and low oxygen.
- [ ] MOV-03 — Specify reach, selection, pickup, inspection, harvesting, tool use and feedback for failed interactions. A player can distinguish unreachable, unavailable and already collected objects.
- [ ] MOV-04 — Resolve disorientation, stuck positions, camera clipping, forced motion and interaction interruptions. Verify a safe recovery path after collisions and interrupted transitions.

### Survival and the escape pod

#### D09 · Temperature

**Confirmed**

- Show body temperature on a continuous, numberless HUD dial. As hypothermia sets in, frost develops around the edges of the player's view.
- Each underwater region has a base temperature. Individual caves, trenches and vent tunnels can have their own local temperatures. Cold is the dominant threat. Rare hot passages require cooling.
- Suit insulation contributes an additive adjustment to the region's temperature. Its rating determines how much cold and heat it can protect against. Activities can raise or lower body temperature. Sprinting gradually warms the player.
- A makeshift warmer or heat shield can provide temporary protection using fuel gathered from seabed deposits or the ice. Sulfur is a candidate fuel. The resource, recipe and duration remain open.

- Body temperature gradually approaches a target. Insulation affects both the target temperature and the rate at which the body warms or cools. Other factors also modify that rate.

**Proposed model for the first test.** Calculate the target from local temperature, suit protection, activity and active devices. Apply the suit's cold or heat rating toward the comfortable range without overshooting it. Calculate the rate separately. Start by testing whether stronger insulation slows heat loss in cold water and heat gain in hot water.

**Open.** Which other factors affect the rate? Should insulation also slow recovery in warmer water? How should a suit heater affect recovery? What penalties follow the first frost warning? How does the player actively cool down, and what signals overheating? Can the player warm up inside the pod without spending gathered fuel?

#### D10 · Oxygen

**Confirmed**

- Powered interiors, including the escape pod, produce oxygen and automatically replenish the player's supply. Loss of power stops automatic replenishment.
- Certain flora and fauna supply oxygen directly in small amounts. These encounters prolong an expedition. A player out in the ocean should still need to return to shelter for a full refill.
- Physical exertion increases oxygen use. Sprinting trades breathing reserves for gradual warmth. Larger tanks, improved equipment and vehicles extend the time a player can stay out.

**Proposed distinction for testing.** Treat entering a powered shelter as ending the current expedition. A vehicle can conserve tank oxygen while occupied or contribute a finite onboard reserve. Test how either option affects the need for remote shelters. Decide which constructed interiors qualify for full recovery and how vehicle reserves recharge.

**Open.** How does the player recognize and draw oxygen from a living source? What limits repeat use? How does a player judge the oxygen cost of returning through a cold passage? Does a powered interior fill the tank immediately or over time?

#### Proposed survival tests

| Situation | Decision to observe | Failure to watch for |
| --- | --- | --- |
| Cold trench with a warmer cave nearby | Take a direct sprint, spend warmer fuel or detour through the cave. | Sprinting shortens the trip so much that it saves oxygen as well as providing warmth. Compare oxygen per metre at both speeds. |
| Cluster of oxygen-producing organisms | Take a small boost or keep swimming home. | Circling the cluster permits unlimited travel or a complete refill. Test repeated visits and the richest route, including a nearly full tank. |
| Hot vent tunnel | Cool down, slow down or retreat before overheating. | Cold protection accidentally makes heat exposure worse, or the strongest suit removes the need for cooling everywhere. |
| Return to an unpowered pod | Recognize the outage and restore life support on the remaining air. | Restoring power requires another dive that the player cannot survive. |

#### Food and water proposals

| Need | Proposed pressure | Proposed response | Question to settle |
| --- | --- | --- | --- |
| Food | Sustained expeditions consume provisions. | Start with rations and learn which local resources can be processed. | Is alien life edible, and how does the player learn this safely? |
| Water | Longer trips require a dependable source of drinking water. | Process available ice or water using suitable equipment. | What makes acquiring water different from acquiring food? |

#### Survival work

- [ ] SUR-01 — Specify units, rates, thresholds, warnings, penalties, recovery, death and difficulty options for each need. Model a short trip, a long trip and a failed return before tuning in play.
- [ ] SUR-02 — Tune the target temperature and rate of change separately. Hold starting and target temperatures fixed to isolate how insulation affects warming and cooling times. Then compare complete suit profiles on the same cold crossing, hot passage and recovery stop.
- [ ] SUR-03 — Tune exertion costs, tank sizes, biological boosts, vehicle endurance and powered interior refills. Verify the return cost after a detour or chase and test repeated oxygen harvesting.
- [ ] SUR-04 — Specify initial provisions, renewable sources, processing and storage. Measure how often eating and drinking interrupt exploration.
- [ ] SUR-05 — Draw the pod layout and define starting condition, device inputs, outputs, repair and status cues. Decide whether power is shared. Test recovery with exhausted supplies and damaged equipment.
- [ ] SUR-06 — Design injury, healing, failure cost, continuity and save timing. Test recovery without item drops, corpse retrieval, duplication or permanent loss of critical progression.
- [ ] SUR-07 — Decide how players manage life-support power and whether pressure, fatigue or suit damage deserve separate mechanics. Give each a distinct decision, readable feedback and a recovery path.

### Handcrafted world and navigation

- [ ] WORLD-01 — Draw the world in plan and vertical section. Mark the underside of the ice, depth bands, pod, shaft, seafloor, landmarks, biome boundaries, shortcuts and playable limits. Establish scale from measured swim times.
- [ ] WORLD-02 — Create a card for every biome with ecological purpose, silhouette, local light, acoustics, temperature, resources, hazards, discoveries, entrances and return routes.
- [ ] WORLD-03 — Block out trenches, crevasses, caves and open water by hand. Test each major route in both directions with early and late equipment. Keep authored terrain fixed across saves.
- [ ] WORLD-04 — Select navigation aids such as a compass, depth readout, beacons, mapping or acoustic cues. Test getting home after losing sight of the pod and after returning to an old save.
- [ ] WORLD-05 — Map the distribution of salvage, minerals, food sources and unique finds. Decide what can replenish or move. Verify critical progression survives depletion and missed pickups.
- [ ] WORLD-06 — Audit seams, collision, inaccessible pockets, streaming boundaries, map edges and unintended shortcuts. Confirm intended sequence breaks still lead to a finishable game.

### Light, ecology and combat

- [ ] ECO-01 — Establish where energy enters the ecosystem, which organisms depend on it and how bioluminescence functions. Diagram food relationships and habitat limits for each region.
- [ ] ECO-02 — Define each species' scale, movement, life cycle, senses, routine, reactions, sounds, habitat, resource value and role in encounters. Give passive life observable behaviors.
- [ ] ECO-03 — Establish visibility around the pod, living lights and any player-carried lights. Decide whether light attracts, repels or has no effect on each species. Test silhouettes at different display settings.
- [ ] ECO-04 — Define predator awareness, investigation, pursuit, attack warning, disengagement and recovery. Test caves, shelter, long chases and multiple creatures without trapping the player at spawn.
- [ ] ECO-05 — Define required combat encounters, available player actions, underwater movement costs, hit feedback, escape windows, rewards and consequences. Test victories, retreats and retries with limited resources.
- [ ] ECO-06 — Plan quiet stretches, distant sightings, close encounters and aftermath. Check whether repeated visits preserve uncertainty without constant attacks or audio stingers.

### Gathering, equipment, crafting and construction

- [ ] CRAFT-01 — Specify inventory capacity, stacking, storage, quick access, transfer, dropping and retrieval. Test full containers, dropped essentials and moving between shelters.
- [ ] CRAFT-02 — Create an item and recipe dependency chart from starting supplies to escape. Include sources, yields, costs, unlocks, stations and substitutes. Check for circular dependencies.
- [ ] CRAFT-03 — Define suit slots, tools, upgrades, tradeoffs, maintenance and replacement. Show which routes each upgrade opens and how the player learns that.
- [ ] CRAFT-04 — Decide the scale of building, from small survival stations to inhabited bases. Specify placement, previews, collision, connection, environmental limits, dismantling and refunds.
- [ ] CRAFT-05 — Define how built shelters provide light, heat, oxygen, storage and any power. Test relocation, loss of services, blocked exits, saving and reloading.
- [ ] CRAFT-06 — Balance gathering time against exploration. Run a minimum-resource playthrough and a builder-heavy one. Verify optional construction cannot consume the only path to escape.
- [ ] CRAFT-07 — Design vehicle progression, handling, access limits, lighting, maintenance and recovery. Test its effects on streaming, survival range, navigation and predator behavior. Remote devices and fast travel remain open.

### Interface and accessibility

- [ ] UX-01 — Map every screen and transition from first boot to credits, including new game, continue, save selection, pause, options, inventory, crafting, building, journal and game over.
- [ ] UX-02 — Prototype a continuous numberless temperature dial, edge frost and heat warnings. Verify players can tell warming from cooling in darkness and still read oxygen warnings and navigate at maximum frost.
- [ ] UX-03 — Design onboarding and returning-player reminders. Verify players can recover their current objective and location after a long break without spoiling new discoveries.
- [ ] UX-04 — Provide remapping, sensitivity, inversion, hold/toggle choices, focus navigation and correct input prompts. Check every menu and action with controller alone and with keyboard and mouse.
- [ ] UX-05 — Test adjustable text and interface scale, contrast, color-independent cues, captioned critical sounds, subtitle readability, volume groups and reduced flashing. Preserve navigation for players who cannot rely on stereo sound.
- [ ] UX-06 — Test field of view, head motion, roll, camera shake, brightness calibration and motion options. Decide pause behavior and assist settings for survival and combat.
- [ ] UX-07 — Decide launch languages, units and fonts. Externalize strings, test expanded text and verify translations in context, including warnings and tutorials.

### Art and animation

**Confirmed** Codex creates the game's art using Blender for 3D models. Keep editable source files alongside reproducible game exports. Decide how to produce interface graphics, textures, effects and promotional art as part of the art review.

- [ ] ART-01 — Approve a visual guide with scale references, shape language, materials, color, lighting and example views inside the pod, at its light boundary and in a living biome.
- [ ] ART-02 — Prove the Blender workflow with a pod component and animated organism. Verify units, axes, pivots, UVs, textures, materials, rig, animation, collision, detail levels and reimport in the selected engine.
- [ ] ART-03 — Inventory and create the station and expedition assets visible in the approved story, elevator, shaft, wreckage, escape pod exterior and interior, hatch, fixtures and working devices.
- [ ] ART-04 — Build environment kits for ice, rock, caves, seabed, trenches, deposits and unique landmarks. Check repetition, seams, navigation silhouettes and collision at player scale.
- [ ] ART-05 — Model, texture, rig and animate flora, fauna and predators. Verify scale, locomotion, turns, transitions, emissions and interaction cues in their habitats.
- [ ] ART-06 — Produce first-person body parts, suit, handheld objects, equipment, pickups, crafted items, construction pieces and animations for approved actions.
- [ ] ART-07 — Produce water rendering, suspended particles, bubbles, light attenuation, bioluminescence, impact effects and damage cues. Test readability, flashing and performance in the busiest scene.
- [ ] ART-08 — Complete interface art, icons, type treatment, title screen, ending, credits and store imagery. Review at supported aspect ratios and resolutions.

### Sound and music

**Confirmed** Codex creates the music and sound effects. The opening requires alarms, stressed machinery, tremors, the unexplained wail and the violent transition to isolation.

- [ ] AUD-01 — Write a sound guide distinguishing pod air, suit interior and open water. Establish how the player hears distance, direction, obstruction and changes of space.
- [ ] AUD-02 — Create and integrate loops and variations for machinery, hatches, breathing, movement, life support, alarms, equipment, gathering, crafting, building, combat and interface feedback.
- [ ] AUD-03 — Create biome beds, ice movement, creature calls, predator cues and the opening sequence. Verify useful sounds remain intelligible when alarms, music and threats overlap.
- [ ] AUD-04 — Compose original music for approved narrative beats and exploration states. Define where silence belongs. Test transitions, looping, interruption, death and reload.
- [ ] AUD-05 — Decide whether dialogue or recordings are voiced. If approved, plan scripts, performance rights, editing, localization, subtitles and integration.
- [ ] AUD-06 — Archive editable sessions, stems and masters. Check loudness, dynamic range, clipping, repetition, spatial mix and independent volume controls on headphones and speakers.

### Engineering and tools

- [x] TECH-01 — Compare the [First Sound demos](FIRST_SOUND.md) and record the director’s engine choice in [D08](#engine-comparison). Performance and production workflow tests remain under TECH-02, TECH-04 and ART-02.
- [ ] TECH-02 — Set measurable budgets for frame time, memory, loading, install size, active creatures, lights and geometry on named minimum and recommended hardware. Capture baseline profiles.
- [ ] TECH-03 — Define ownership of player, world, simulation, UI and save state. Create editable data for items, recipes, habitats, encounters and story triggers. Validate missing references automatically.
- [ ] TECH-04 — Evaluate Unreal World Partition with vertically stacked caves and a trench. Verify loading, distant simulation, creature movement, collision and persistence across boundaries. Measure stalls and memory at the fastest approved travel speed.
- [ ] TECH-05 — Specify save slots, checkpoints, autosaves, backups, schema versions and migration. Persist player, inventory, structures, harvested resources, objective flags and relevant creature state. Test interrupted writes and incompatible saves.
- [ ] TECH-06 — Provide development tools for teleporting, inspecting survival rates, displaying AI state, validating routes, spawning test items and reproducing defects. Disable development controls in shipping builds.
- [ ] TECH-07 — Automate clean imports, validation, smoke tests, versioned packaging and artifact storage. Verify another clean workspace can produce a playable build from archived sources.

## Production inventories

Create linked registers as soon as their first entries are approved. Keep the master tasks open until every required member passes review. Use one ID across design notes, source filenames, engine data and test reports.

| Register | Fields to capture for each entry |
| --- | --- |
| Locations and routes | ID, map position, entry and exit, swim time, light, temperature, landmarks, gated access, resources, encounters, story beat, test status |
| Species | ID, habitat, ecological role, behavior, sensory cues, interactions, model, animation set, sounds, performance cost, approval |
| Items and structures | ID, purpose, source, recipe, prerequisites, quantity, use, recovery, model, icon, audio, save behavior, tests |
| Story and objectives | ID, trigger, prerequisites, content, delivery, journal update, alternate order, localization, completion flag |
| Art and audio | ID, brief, owner, estimate, source path, authorship and rights, export settings, game reference, variants, budget, review, integration test |
| Test and issue log | ID, build, hardware, save, reproduction steps, expected and observed results, severity, owner, fix, retest evidence |

## Engine comparison

**D08 · Unreal Engine 5.9 selected.** The director found the [First Sound demos](FIRST_SOUND.md) closely matched overall and preferred Unreal’s lighting. Both used the same Blender models and sound assets. World streaming remains a reason to explore Unreal further. The demos used custom sector loading, so World Partition still needs testing under TECH-04.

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
- [ ] QA-05 — Run uncoached playtests at M1, M2 and beta. Record first safe return, reasons for deaths, navigation failures, fear versus frustration, downtime and objective comprehension. Retest changes.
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
| What new choice does it create? | Spend inventory space to extend a trip or bring more salvage home. |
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
| BASE-04 | 2026-12-14 | Confirmed | The creator directs and designs. Codex implements and creates Blender-based art, music and sound effects. Engine selection is joint. Planning precedes implementation. |
| REV-02 | 2026-12-14 | Confirmed | [D01–D07](#first-decisions) establish PC solo scope, story direction, opening mood, failure constraints, survival balance, pacing and art direction. |
| D08 | 2026-12-14 | Confirmed | The director selected Unreal Engine 5.9 after preferring its lighting in First Sound. Keep Godot as a reference. Reconsider a port only if necessary. |
| D09 | 2026-12-14 | Confirmed | Regional temperatures, additive suit protection, activity and temporary fueled devices affect body temperature. Show it on a numberless dial with frost during hypothermia. |
| D10 | 2026-12-14 | Confirmed | Powered interiors replenish oxygen automatically. Living sources provide small boosts. Exertion costs oxygen and equipment extends endurance. |
| D09a | 2026-12-15 | Confirmed | Insulation influences both target body temperature and how quickly the body approaches it. Additional rate modifiers and their values remain open. |

### Next review

Decide how the escape pod supplies power, warmth and oxygen on the first return. Define what the player can do if power fails with little air left. Then set the minimum PC target and sketch the required route through the ice, including optional safety improvements and recovery points.
