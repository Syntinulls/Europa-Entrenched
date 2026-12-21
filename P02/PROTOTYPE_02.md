# Prototype 02 · The First Hour

**Plan approved by the director · 17 December 2026.** Windows PC, solo, Unreal 5.9. P02 establishes core survival during the first hour. Manage oxygen, temperature, health, hunger and hydration. Use the complete inventory foundation, gather, craft and explore a limited part of the Barrens. Restore oxygen filtration and replace the pod's failing power cells before shutdown. Saving and loading first enter scope in P03.

**Current responsibilities · 21 December 2026.** [GPT](../EUROPA_ENTRENCHED.md#project-responsibilities) owns all builds, testing, documentation and other work outside Unreal programming across every step. Fable’s deliverables below cover Unreal code and scripts only. Completed steps retain their historical credits.

## What the player should experience

The first thing the survivor sees is time running out. The cabin still has air, and the filter works on its last 20% of cassette capacity. The fabricator is broken. The player has enough equipment to leave and no certainty about finding home. The first return makes the next trip possible. The second takes them down the rock steps. The last leads them around a flooded bend and into their first pocket of breathable air. Even there the clock keeps running.

**Success requires both repairs.** Restore powered filtration and install the complete replacement cell set. Only installing the final cell ends the power countdown. A loose or crafted cell does nothing. Show the remaining fault if the order changes. An early finish counts immediately. Stop at the successful repair state, with a short opportunity to read the panels. No further objectives or required proving dive.

| Proposed time | Player action | What changes |
| --- | --- | --- |
| 0–5 min | Read the shutdown panel, check the filter and take supplies | The player has a reason to leave and can plan the first haul |
| 5–15 min | Gather under the ice, repair the fabricator, make water and fit the filter | Sustained refill restored. Power is still failing |
| 15–25 min | Provision, descend the rock steps, collect common cell materials and locate the cave approach | The recipe shows what is still missing |
| 25–40 min | Refill at home, take the spare, visit the air cave, collect the rare material and return | The player has the last ingredient and enough time to process it |
| 40–45 min | Assemble and install replacements | Permanent power, working filtration, shutdown warning cleared |
| 45–60 min | Margin for searching, retreat or an extra trip | No mandatory waiting or scripted delay |

Use a 60-minute active-play countdown for the first trial. These time windows are tuning targets. Let skilled players combine trips. Preserve the sparse approach and uncertain navigation. Test the route with real inventory, travel, eating, drinking, crafting and installation time included.

**Scope limits.** The air cave is empty apart from the placeholder rare resource. No predators, combat, ruins, biological research, construction, vehicles, specialized suits, additional biomes or mandatory climate-control repair. The fabricator is an enabling repair. Avoid adding another major objective. Defer the playable aftermath of shutdown, campaign death, persistent Trauma and the full injury catalogue. See [trial failure rules](FIRST_HOUR.md). The larger M2 vertical slice remains open.

## Steps and completion criteria

The [step register](STATUS.md) tracks each step. The [first haul](FIRST_HAUL.md) and [first-hour survival and cell plan](FIRST_HOUR.md) give provisional values. The [asset register](Art/README.md) identifies each creative delivery.

### 01 · Establish an independent P02 baseline

Carry the approved dive, pod and underwater atmosphere into a self-contained prototype and compare it against P01.

**Depends on** the confirmed scope above. **References** MOV-02, UX-02, WORLD-04.

- **GPT delivers** a carryover list of approved pod, diver, lamp, visor, motion, atmosphere, audio and type assets, including licenses, and a keyed comparison of the starting window, hatch underside, wrist and return view. Preserve the original materials and clips until an approved revision replaces them. Group new assets by function.
- **Fable delivers** a self-contained Unreal project and build script, a local copy of required baseline sources and import manifests, isolated P02 names for launcher, build output, saves and logs, and a Windows development package. Report any hard-coded P01 input paths and remove those dependencies inside P02. Start in P02 from the launcher and executable. Preserve the latest flashlight fog settings, 120 fps default and existing user preferences.
- **Pass when** the build succeeds from a separate work location without a sibling P01. Walk, swim, check the wrist and return. Repeated hatch inputs cannot interrupt or queue a crossing. The prompt returns after the plates close 0.4 s after arrival. Check upward swim entry, the 4.4 s bearing pulse and no visible pod lights at 35 m. Compare lamp sweeps at low frame rates. Record the build and unchanged P01 state.

### 02 · Make the first problem legible

Let the player discover the shutdown deadline, diagnose the pod and find the emergency supplies without a tutorial.

**Depends on** 01 for placement. **References** SUR-05, UX-03, UX-10, D47.

- **GPT delivers** a readable shutdown clock and cell bank, a measured interior layout and sightline sheet, industrial locker, broken fabricator and filter faces, fault icons, reachable service points, starting log and follow-up copy. Let the player discover the marked locker by turning around. Omit forward guidance. Preserve both windows and floor clearance. Supply quiet cabin faults distinguishable from oxygen alarms.
- **Fable delivers** a single active-play clock shared by all panels, filter and fabricator inspection, a passive cell bank, consistent panel state, prompt priority, full-screen personal log access and context-sensitive entries. Show the disconnected filter and the broken fabrication station as separate problems. The diagnostic reports facts. The character interprets them. Let the player open the locker or leave before inspecting anything. Recompute the next useful entry after out-of-order actions.
- **Pass when** the countdown is legible at wake-up and a new player can identify the problem, the locker and a source clue from the cabin. Inspect the filter first, fabricator first and neither. No duplicate prompts, contradictory entries, quest overlay, automatic door activation or forced tutorial. Verify normal seated viewing distance and 720p text.

### 03 · Prepare and carry equipment

Open the locker, pack the suit grid, equip tools and feel the cost of a heavy load in the water.

**Depends on** 01 and the interaction positions from 02. **References** CRAFT-01, CRAFT-01a, CRAFT-03a, D39, D45.

- **GPT delivers** locker interior and item representations, clean flat grid states with full-color 2D item textures pre-rendered from the actual 3D models, a single Hands slot, worn equipment placeholders, physical belt storage, radial swaps and stowing, focus and conflict cues, readouts for weight and space, and hand poses for taking, swapping and stowing. Keep the left wrist available. Use the [paired instruments and curved glass study](Art/Cabin/TerminalStudies/Instruments/Review.html). Show buttons for keyboard/mouse and controller. Supply messages for blocked actions.
- **Fable delivers** the complete grid foundation with worn slots, suit storage, hands, belt and adjacent container storage, item footprints, weight accounting, controller focus and cancel behavior, equipment transfers and persistent per-tank volume for the session. On radial release, exchange Hands with the selected belt position, including [holstering into an empty position](Art/Equipment/README.md#radial-belt). Require breathable air for life-support changes except direct tank exchange under the Step 06 revision. Stop active swim input before inventory opens. Preserve drift and vitals. Permit normal moving swaps, block sprint swaps. A held tool must actually occupy a hand. Integrate the [matched wrist and visor](Art/Cabin/TerminalStudies/Instruments/README.md) with shared glass curvature. Check flat and curved captures, fixed aim and hatch travel.
- **Pass when** every item has one owner and one weight contribution. Test an empty belt, full pack, cancelled transfer, wrong slot, underwater tank swap and exchanging Hands with a belt tool while suit cargo is full. Check that moving cargo to the belt frees its cells and keeps its weight. Compare the same course light and heavy. Excess load slows swimming, increases oxygen demand and produces warmth only through effort. Verify that leaving equipment in the locker changes what the diver can do.

### 04 · Find, scan and gather under the ice

Follow the underside of the ice, identify materials and return with the first haul using the pod signal.

**Depends on** 03 for tools and storage. **References** D32, D34, MOV-02a, WORLD-04.

- **GPT delivers** one authored ice route with a near practice seam, a distinctive split ridge, a dark outcrop beyond beacon range and a visible route back from either side. Deliver three resource families, loose and depleted states, scanner body, identification screen, mineral pickup and sound cues. Give each material a distinct silhouette under the flashlight. Verify that the projected HUD leaves scanner aim and pickup targeting aligned. Preserve the sparse water and absence of a direct predator.
- **Fable delivers** authored placements, targeting, scanner use on a source or carried item, shared discovery knowledge, quiet hand gathering during movement and reliable local depletion. The scanner reveals identity. Ordinary gathering supplies raw matter. Neither grants a research design.
- **Pass when** a player can make the required haul with starter gear and without regrowth, floor access or a fabricated tool. Test collecting before scanning, leaving a source behind, revisiting a depleted seam and approaching with a full pack. Check material recognition in fog, at low oxygen and with audio muted. Return using the trace before the lamps appear.

#### Mineral pickup

When the player presses **E**, check reach, free suit cargo cells and remaining weight allowance. If any check fails, leave the fragment in place. Otherwise move it into suit cargo immediately and deplete its source exactly once, even on repeated input. The hand animation confirms the pickup. Swimming out of reach or turning away after the press cannot interrupt the animation or undo the transfer.

#### Scanner feedback

Director direction, 18 December. Hold LMB on an unknown target for about two seconds on small pieces and up to four on large sources. Show progress and drain it quickly on release. Project a single bright cyan sweep from the center of the handle, locking the line to the advancing hologram edge for the full scan. Keep the cyan visible over the quieter teal work light. Reveal translucent holographic detail across the surface. Use soft high electronic pulses. Embed deposits in medium rock beds beneath the ice. Flash the whole item once on completion, sound confirmation and show **SCAN COMPLETE** with its icon and name. A known type gets one dim flash and **ALREADY DISCOVERED** with its name on acquisition. No hold or duplicate discovery. See the [creative study](Reports/Step-04/index.html#scan).

#### Pod displays and wrist controls

Before the first dive, let players read the fault, its consequence and the next action at the device. Keep the approved icons and fonts. GPT supplies the revised faces, physical damage cues, prompts and bottom control strip in the Step 04 study. Fable connects the displays to device states, inventory and active bindings.

| Where | What the player sees and can do |
| --- | --- |
| Shutdown clock | **POWER FAILURE IMMINENT** above the countdown. **POWER CELLS FAILING** explains why. Label the time **SHUTDOWN IN**. Keep the timer on the pod. |
| Cell bank | **POWER CELLS · DAMAGED** and **REPLACE POWER CELL**. Repair the fabricator, manufacture replacement cells, then install one whole cell per damaged socket. Raw materials cannot repair a cell directly. Reuse the existing sulfur-green hatch reticle with **[E] INTERACT** only. Omit quantities. After a failed attempt with no cell show **MISSING POWER CELLS** through the shared Belt empty notification. Keep the green interaction prompt separate. Show **POWER STABLE** only after both installations. |
| Fabricator | Make the damage visible even from a distance with a cracked casing around the service panel. Show **FABRICATOR · DAMAGED · OFFLINE** and **Repair by hand to enable crafting** above the existing material costs. Clear the fault when operational. |
| Filter and climate panels | Identify each system and its own fault. Explain that failed filtration prevents oxygen refills. Keep climate status informational. |
| Wrist | Mark **VITALS 1/2** and **LOG 2/2**. Show the other page by name on each face. Either LMB or RMB flips between them. |
| Bottom of screen | Use the current inventory’s outlined keycaps and gray action labels across all views. Keep the background fully transparent. Show hold X for Belt, Tab for Inventory and Q for Wrist monitor during play. Show **[LMB] Hold to scan** or **[LMB] Toggle flashlight** for the active tool. Replace tool actions with **[LMB] / [RMB] Flip page** on the wrist. Inventory shows its own controls in the same row. Keep oxygen alerts clear. |

Keep all interaction keys on the player reticle. Physical screens explain device state without keyboard prompts. Follow the [interface rule](../EUROPA_ENTRENCHED.md#interface-and-accessibility).

**Step 04 checks.** With sound muted and no coaching, a new player can explain the countdown, identify both damaged devices and their requirements, find the log and return with either mouse button. Check the bottom strip in the cabin, in water, in inventory and on both wrist pages. Preview short, ready and repaired states in the study. In play, never offer an enabled action before it works. Verify live fabricator repair in Step 05 and cell installation in Step 09 under the [first-hour rules](FIRST_HOUR.md).

### 05 · Repair the fabricator and make a useful part

Use hand-collected materials to restore fabrication, refine resources and assemble the first component.

**Depends on** 02–04. **References** D19a, SUR-05a, CRAFT-02, CRAFT-02a.

- **GPT delivers** material thumbnails and required/held counts, a physical manual repair interaction, input tray, operating state, recipe cards, progress and output states. Supply distinct service clunks, a short fabrication cycle and a quiet completion sound. Show the filter's empty socket and matching cassette profile.
- **Fable delivers** direct repair from raw resources, working recipe selection, immediate refining, one timed assembly and output collection. Show unmet requirements before spending items. Reserve materials and output space once. Prevent double spending, full-grid loss, menu cancellation exploits and repeated repair. A job may finish while the player checks their wrist.
- **Pass when** the offline machine can be restored by hand with the exact haul. Short a required fragment, inspect again, complete the repair and produce exactly one cassette. Repeat with a full pack and repeated input. The fabricator stays functional after leaving the panel. Filtration remains offline until installation.

**Fabricator output.** Grey out and lock all recipes while a job runs and until the player collects its output. Finish a job with a full pack, close the panel and reopen it. The output must still be there and the recipes must stay locked. Free space and collect the output, then check recipe availability against the remaining materials.

### 06 · Restore filtration and prepare for descent

Director revision · 21 December. Supersedes offline starting conditions in Steps 02 and 05 for new Step 06 sessions. Two full 200 L tanks, one connected and one stowed. Powered filtration starts online with the installed cassette at 20%. Only fitting the fabricated replacement satisfies the filtration objective.

**Install a cassette.** Open the filter and drag the replacement from suit cargo onto the cassette socket, or right-click the replacement and choose **Install**. A left-click alone never starts fitting. Check both installation methods and confirm that a plain click leaves the replacement in cargo and the installed cassette in service.

**Cassette life.** Show remaining life as a percentage and a segmented bar. The starter has 20% left and a fresh replacement starts at 100%. Drain the segments as the cassette produces oxygen. Both readings hold steady when storage is full and reach zero when the cassette is spent. Keep stored oxygen and tank fill separate from cassette life.

**Oxygen Tank · Exchange.** Use **Oxygen Tank** for both items wherever the player sees the item name. Show remaining litres separately. Right-click the spare in suit cargo and choose **Equip** to exchange tanks in air or underwater. An open locker can also supply the spare. The equipped tank takes the spare’s exact place. Keep **REFILL** separate. A tank docked in the filter is outside the suit and cannot be exchanged remotely.

**Drag an Oxygen Tank.** In breathable air, drag the worn tank from its equipment slot onto a free six-cell footprint in suit cargo or an open locker to unequip it. Drag a tank from either grid onto the equipment slot to equip it. If the slot is occupied, the tanks swap directly, even underwater. The outgoing tank takes the incoming tank’s exact cells. Each tank keeps its remaining oxygen. Check space and mass before moving either tank. A failed drop leaves both tanks in place.

**Inventory actions** · Lead with an available interaction, such as Scan. Follow with Equip or Unequip for tanks and Put in hands or Put on belt for portable tools. Use Stow to move outward to a locker and Take to bring an external item into cargo. Never offer both on the same item. Put in cargo moves a tool within the suit. Inspect comes last. Allow Unequip only in breathable air with room for the tank. Reserve Consume and changes to the fixed suit for their own steps.

**Check from the spare.** With a full pack, start at 40 L equipped and 80 L in cargo. Opening the menu and cancelling changes nothing. Exchange once and verify 80 L on the wrist and 40 L in the same cargo cells. Exchange again to restore the original readings. Repeat from the locker. Repeat underwater with a carried spare. Verify the suit slot, wrist and visor follow the new tank and breathing continues from it. The stowed tank stops draining. Check that two full tanks give visible confirmation even though both read 200 L. Keep the same cargo weight. Refuse removal without a replacement underwater.

**Depends on** 05. **References** D10–D12, UX-08, SUR-05a.

- **GPT delivers** the installed cassette state, startup animation, live status display, charging and ready indicators, motor start, air flow, stop and a restrained sound under the deck. Provide before/after audio and image comparisons with the wrist raised. Keep the bearing and urgent oxygen voice intelligible.
- **Fable delivers** installation, powered refill, independent tank volumes and clear interruption rules. Tie panel, wrist and actual reserve to the same reading. Cabin air alone never increases a tank. Clear the resolved log thought. Track a genuine refill and tank draw on the next expedition. Filtration alone leaves the power countdown and climate fault intact.
- **Pass when** the cassette passively produces 2 L/s into separate 1,000 L storage starting at 100 L. Starter yield remaining 200 L, fresh yield 1,000 L. Pause production at capacity without spending yield. Preserve storage across installation. Request a refill to transfer stored gas to the tank in the filter slot at the 4 L/s trial rate. Stored gas remains usable after exhaustion. On pod entry the independent emergency supply automatically tops up to 15% (30 L) inside the pod. Test 0, 29, 30 and 40 L. Never drain excess or add a bonus on re-entry. Only the wrist shows EMERGENCY SUPPLY below 30 L. Clear at 30 L. A fresh cassette restores production. Move a tank out of cargo or equipment, freeing its slot and carried load. Press REFILL, close the UI for five seconds and reopen. With room and gas available, verify about 20 L gained and the tank still docked. Check the other tank separately. No underwater refill of worn tanks. Repeat muted.
- **Balance** the 20% starter and 15% floor through measured novice trips. Log outbound, search, pickup, loaded return and remaining litres including a missed approach. At 24.8 L/min, 30 L gives 72.6 seconds before extra costs. Check copper at 10 m and separately iron at 41 m and carbon at 69 m. Flag unreachable missing ingredients or a narrow margin. Log time left after slow discovery and replacement against the 15-minute target and one-hour shutdown. Retain timer pending results.
- **Window controls** Press **Tab** or **Esc** once to close the inventory, storage, filter or fabricator window, even when a menu is open inside it.
- **Filter controls** Right-click an Oxygen Tank in suit cargo and choose **Insert**, or use the equipped tank shortcut. Press **REFILL** to start transfer. Closing the window leaves the tank docked and refill running. Removing the tank, pressing **STOP**, running out of stored oxygen or filling the tank stops transfer.
- **Retrieval** A plain click leaves the docked tank in place. Right-click it and choose **Equip** to wear it or **Take** to return it to cargo. You can also drag it to six free cargo cells. A blocked drop changes nothing. If you already wear a tank, **Equip** swaps the tanks and stops refill. The previously worn tank stays docked.
- **Refill audio** Play a compression burst and a loop of leaking air at the filter while transferring. The loop continues after closing the menu. A full tank triggers a metallic snap and a distinct chime. A manual stop, empty reserve, removal or swap ends flow without a completion signal.
- **Guidance** The wall normally shows cassette condition and reserve. During transfer show only REFILLING, reserve litres and docked tank progress in litres with a bar. Restore cassette status when transfer ends. Use merged cargo and filter UI without an equipment grid. Transfer cassette to socket for fitting. Show storage and generation per second. Keep separate readings. On inspection, “The filter is topping up its reservoir. I should make a spare cassette.” At depletion, “The cassette is spent. I need a replacement.” When carrying the cassette, “I can fit this under the filter display.” Clear on installation. Only after measured powered gain with the replacement, “The tank is filling. I can plan a longer dive.” Skip obsolete thoughts.

### 07 · Survive the full hour

Balance oxygen, temperature, health, food and water through repeated excursions and recovery.

**Depends on** 03 for consuming items and 05 for making water. Start the vitals work alongside 04. **References** D09, D10, D40–42, SUR-10.

- **GPT delivers** health, hunger and hydration dials, wrist equivalents, inventory condition details, ration and ice artwork, consumption gestures, warning states and restrained exertion sounds. Compare all five readings together under frost on the curved visor and flat wrist. Keep the oxygen voice distinct.
- **Fable delivers** continuous vital changes, feeding, drinking, carried consumable use, ice processing, escalating deprivation, conditional minor healing and readable impairments. Preserve the existing oxygen and thermal emergency sequence. Keep time and vital changes active during inventory, log and fabrication use. Make every ration single-use.
- **Pass when** a normal run benefits from two meals and two drinks before the target finish. Compare fed, hungry, thirsty, cold and oxygen-starved runs separately. Deprivation can drain health. Oxygen or temperature alone cannot. A player who takes time to read can still complete the repairs. Check the last-minute diversion for forgotten provisions.

### 08 · Descend the Barrens and enter breathable air

Follow the rock steps to a hidden air pocket, collect the rare material and bring it back under load.

**Depends on** 04, 06 and the load and exposure model from 07. **References** D22, D26, D28, D32, D34.

- **GPT delivers** an authored, identifiable rock staircase from the existing ice route toward the roughly 100 m floor, shallow common deposits, one cave entrance behind a bend, a flooded ascent, an air pocket and a single simple placeholder deposit above the waterline. Supply return silhouettes, a waterline study and cave acoustics. No other cave content.
- **Fable delivers** traversal, collision, breathable volume, surface transition, wet and dry camera and audio, safe change of equipment, and collection of the placeholder. Support direct swimming, retreat and re-entry. The air pocket supplies breath indefinitely. It cannot refill a tank. Preserve body temperature, other vitals, inventory and the clock.
- **Pass when** a starter-equipped diver can reach the pocket and return loaded with a measured oxygen reserve. Enter with a partially filled tank, stay, swap, submerge and check each tank. Verify the visor, wrist, gravity and seals without hatch controls. Check that the projected marks follow the glass through the entire lift. The resource remains collectible after a full-grid refusal. Run the return in poor visibility without a waypoint.

### 09 · Replace the cells before shutdown

Assemble and fit the replacement cells, resolve the remaining faults and test both success and shutdown.

**Depends on** 02, 05–08. **References** D11, D19a, SUR-05a–b, CRAFT-02a.

- **GPT delivers** a preloaded cell recipe, missing-ingredient imagery, finished cell, sockets, insertion pose, failing and stable panel states, countdown warning sequence, power recovery audio and a distinct timeout study. Make individual installations easy to count. Let machinery settling convey relief without a victory fanfare.
- **Fable delivers** the recipe, one-time consumption of the rare material for a complete set, individually tracked sockets, permanent power, independent filter and climate states, and a single authority for the timer. Keep the rare material safe from unrelated crafting. Implement the [outcome table](FIRST_HOUR.md#outcomes) including zero during assembly, travel and installation.
- **Pass when** having all components, finishing a job or installing only part of the set cannot stop the clock. The last timely installation permanently clears shutdown and never grants filtration. Both repairs must be confirmed before success. Verify the timer cannot roll negative, restart after crossing or resolve twice. Test either repair order, exact zero and a missed deadline in the cave.

### 10 · Test difficult routes and refine the experience

Stress the route with mistakes, unusual action orders and tight resources, then refine pacing and performance.

**Depends on** 09. **References** SUR-09, QA-05, UX-04, UX-05.

- **GPT delivers** a review of direction, resource recognition, cabin reach, frost readability, hand clearance and sound priorities. Compare the intended quiet first departure with the repaired return. Check visor curvature, motion comfort and warning clearance at 720p, 1080p and wider aspect ratios. Track problems by reproducible situation, propose the smallest change for each and update affected creative exports. Run the difficult routes, measure distance, oxygen spent, stage time, hand occupancy, materials and station state. Check focus changes and controller-only use. Report simulated and physical controller results separately.
- **Fable delivers** Unreal test scripts and measurement hooks for the direct route, early retreat, overloaded return, missed scanner, nearly empty spare, interrupted crafting, loss of consciousness and a missed cave pickup, interrupted cell installation and timeout.
- **Pass when** all required paths have a defined outcome. No missing tool, lost output, stuck prompt or silent oxygen dead end. Demonstrate the proposed trial reset separately from a successful return. Recheck only affected systems after revisions. Record anything requiring director judgment.

### 11 · First-hour playtest, approval and archive

Playtest the packaged hour, review player ratings and preserve the accepted build and evidence.

**Depends on** 10 and a packaged candidate. **References** QA-05, PLAN-04.

- **GPT delivers** the [numeric player test](Playtests/README.md), aggregated ratings with sample counts, a review of the hardest decisions, recommended fixes and an explicit recommendation to revise or close. Record asset effort, integration iterations and outstanding rights questions for M2 planning. Deliver the exact Windows candidate, controls, hardware and performance record, test results, known limits and any source/package differences. Repackage only for approved fixes. Identify the build the director actually played.
- **Fable delivers** any approved Unreal code fixes and identifies the revision ready for GPT to package.
- **Pass when** the director accepts a specific package. GPT updates the design register and handoff, verifies archive contents and hash, preserves current evidence and records exceptions. Keep build products out of Git. A completed P02 leaves the remaining M2 requirements visible.

## Sequencing

While Fable establishes 01, GPT can prepare the layout, item silhouettes and inventory studies. After reach points and grid sizes agree, the locker and resource artwork can proceed in parallel. GPT can test repair transactions with temporary inputs before route placement is final. Review the first haul before tuning recipes. Block out the descent early, then measure the fully loaded cave round trip before fixing travel distances or timing. Do not certify later steps from mockups.
