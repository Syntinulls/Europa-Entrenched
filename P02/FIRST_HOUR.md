# The first hour · Survival, cave and power

**Director scope.** The two repair goals, full inventory foundation, five vitals, gathering, crafting, limited exploration, empty air cave and required placeholder are confirmed. Saving and loading belong to P03. The director approved these trial rules and starting values. Tune quantities and timings against observed play.

## One clock

Start the internal panel at **07 SHUTDOWN 01:00:00** when control begins. Run it while swimming, in the air pocket, in the inventory, in the log and during repairs. Freeze simulation and clock together only on explicit pause. Use one time source for displays, audio and outcomes. Keep the clock on the pod. No permanent visor timer, waypoints or objective list.

Show damaged cells, failed fabricator, low or exhausted cassette and failed climate control separately. Let a working fabricator preview the full cell recipe even before cassette replacement. Keep the emergency supply sufficient to run the fabricator and filter until zero. Sound a single warning at each of 15 and five minutes remaining. Flash the clock silently during the last five minutes. Keep the cell bank read-only until real installation is possible. Preserve oxygen warning priority.

## Five vitals

| Vital | Player information and response | Verification |
| --- | --- | --- |
| Oxygen | Litres, reserve warnings, exertion and tank draw. Refill at the pod with a 30 L emergency floor after exhaustion. Exchange a carried spare in air or underwater. The extra mass increases oxygen use. | Compare idle, loaded ascent and sprint. Retain the rescue window before blackout. |
| Temperature | Numberless thermometer, directional arrows, frost and heat response. Shelter and reduced exposure aid recovery. | A starter suit can complete each leg. A damaged cabin offers slow recovery without granting a repaired heater. |
| Health | General pool, condition detail and minor recovery when fed, hydrated, warm and breathing. | Starvation and dehydration can reduce health. Cold, heat and exhausted air first cause complications, never direct health loss. |
| Hunger | Eat stored food from inventory, including underwater. Low food increases exertion before starvation. | Use one ration at a time. Eating cannot replace air or heal a temperature emergency. |
| Hydration | Drink a ration. Fabricate more from preserved ice. Increasing thirst reduces swimming efficiency. | Untreated ocean water is unusable. Filter repairs affect breathing gas only. |

Use all five readings on the visor and wrist. Preserve the clean view in breathable air and put details in inventory. Use warning symbols and short labels. Keep the clock off the vitals display.

**Provisioning trial.** Start with three emergency food portions and one drinking ration. Place four loose ice samples beside the near seam. One preserved ice sample yields one drinking ration. Reserve enough locker space for an extra trip. Keep meals simple for this prototype. Biological cooking, sampling and creature capture remain later systems.

Aim for the first drink around minutes 8–12 and first meal around 12–16. Aim for another drink around 24–29 and meal around 30–35. Give enough warning to finish a pickup and find shelter. Tune rates against a full hour and a fast finish. Never force consumption by locking a recipe. Keep a viable food and water budget through minute 60. Test the last 15 minutes under actual movement load.

## Inventory foundation

Use [the inventory layout and first haul](FIRST_HAUL.md). Implement equipment slots for helmet, suit, lining, fins, tank, breathing apparatus, belt and auxiliary equipment. The suit owns capacity and module slots. Leave unused slots empty. Use two physical belt positions and a single Hands slot. The left hand performs interactions. Swap Hands with the selected belt tool. Stow moves the tool to suit cargo. No permanent hotbar.

Support moving, combining or separating identical items where enabled, swapping, inspecting, using, dropping eligible items and retrieving them. Use mouse and controller focus with explicit cancel. Display why an item will not fit. Start with fixed orientation and single units for the trial. Test both grid and weight limits separately. Block unsafe life-support removal, including indirect moves. Prevent suit changes that would overflow storage. Keep a recoverable location for required items. No disk persistence, save menu, checkpoints or profile progression in P02.

## Three trips

1. **Ice ceiling.** Follow the [first haul recipe](FIRST_HAUL.md#transactions-and-expected-result). Bring back two copper, two iron and two carbon. Collect ice for water. Repair the machine, produce the cassette, install it and refill. The cell timer keeps running.
2. **Rock steps.** Follow the ice to the shelf. Collect two loose lithium-bearing nodules and two silicon-rich fragments in one distinctive shallow pocket on the descent. Reveal the approach to the cave without a marker. Return, process the common inputs, eat, drink and refill. Stow the intermediate at the pod.
3. **Air cave.** Follow familiar silhouettes to the lower ledge, round the flooded bend and swim up. The tank gauge holds steady in air. Swap to a full spare if needed. Collect one placeholder from the dry side, then return by the same route. Leave the rest of the chamber empty.

The second and third trips may be combined. Keep the route hand-authored. Add no artificial barrier to entering the cave early. The spare is an option for a safe return, never a remote refill.

**Route budget.** Start with a 150–200 m swimming path each way including the vertical segment. At P01's unloaded cruise rates, 100 m vertical and 100 m level cost about 61 L before searching, cold or load. A 200 L tank supports about eight minutes of continuous level cruise. Time spent in breathable air does not fund the return. Measure each leg with the actual load, including the spare and the rare sample. Aim for at least 20% of the departing tank's capacity on reaching the next air source during an ordinary run. Measure the descent trip separately because it has no air stop. Shorten the path or adjust the route before raising capacity. Never stretch a swim just to fill the hour.

## Proposed cell recipe

| Input | Source or operation | Result |
| --- | --- | --- |
| 2 lithium-bearing nodules and 2 silicon-rich fragments | Hand gather on the rock steps. Place at least three of each within reach. Each takes 1 × 1, 1 kg. | Refine at the working fabricator into one prepared cell core set, 2 × 1, 3 kg |
| 1 rare mineral placeholder | One removable piece in the air pocket, 1 × 1, 0.5 kg | Enough for the entire bank. The placeholder has no other recipe or lore function. |
| 1 core set + 1 rare mineral | Fabricator, proposed 12 s batch | Two replacement cells, each 1 × 2, 1.5 kg. Hold both outputs until collected. |
| 1 replacement per socket | Two service positions, proposed 3 s each | Show 1/2 then 2/2. Only the second completed installation stabilizes power. |

Reserve sufficient tray space for the entire set before crafting. Do not consume the rare piece if the job cannot start. On a blocked pickup, leave it in place. Protect the unique piece and finished cells from accidental destruction. Repeated interaction cannot duplicate a pickup or spend a second cell on an occupied socket. The placeholder has no final scientific name.

## Outcomes

| Condition | What the player sees | Trial result |
| --- | --- | --- |
| Fresh cassette fitted first | Sustained refill available, cell fault and countdown remain | Continue to the cave and cell bank |
| Cells installed first with positive time left | POWER STABLE, cassette replacement remains | No shutdown. Finish the filter to satisfy both goals. Record time to each goal separately. |
| Both repairs completed | Stable power, functioning filter, unresolved climate fault still visible | Success. No additional dive, further task or routine power drain. |
| Clock reaches zero before the last installation finishes | Power cuts out wherever the player is. Distinct sound and brief trial result. | Approved P02 boundary. Record timeout and offer an explicit restart. A tie goes to shutdown. |
| Health reaches zero or the diver blacks out | Cause-specific warning and trial result | Approved P02 restart. Do not award a repair or refill. |

The prototype timeout is a testing boundary. The confirmed Standard campaign still resumes after missing time with restored power, injuries, hypothermia and Trauma. Keep that aftermath out of this trial. Do not represent shutdown as a canonical death, a free repair or a successful run.
