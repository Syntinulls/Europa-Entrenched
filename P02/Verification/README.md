# P02 · Verification plan

**Step 01 results:** [baseline report](Step-01/Baseline-report.md). **Step 02 results:** [direction report](Step-02/Direction-report.md). [GPT review and subsequent changes](../Art/Cabin/README.md). GPT runs and documents all technical and gameplay checks, reviews the creative result against the brief and sends reproducible Unreal code failures to Fable. Only the director approves a package.

## Routine for each package

Keep the existing roughly five-minute routine. Verify launch and idle, crossing in both directions, and frame pacing. Report hardware, resolution, settings, frame rate and graphics time. Test only the affected features in addition to that routine. A check for a new feature retires from routine use after acceptance. Do not relaunch an unpacked archive just to repeat package checks.

## Evidence by step

| Step | Check | Evidence to return |
| --- | --- | --- |
| 01 | Build with sibling projects absent. Launch directly and through the launcher. Check hatch closure and upward entry, a fast lamp turn, wrist, visor and bearing. | Local paths, dependency check, input devices, matched views at 720p and timings. Include a low-frame-rate lamp sweep. |
| 02 | Inspect in both orders, skip the log and leave early. Repeat with collected items once Step 04 supplies them. | Panel and log text at each change. Identify any unavailable action or premature reveal. |
| 03 | Move locker → pack → belt → hand → locker. Try full storage, cancel, swap during sprint, open inventory while drifting and swap tanks underwater. | Item locations, masses, tank volumes and refusal messages. Compare light and loaded swim costs on the same route. |
| 04 | Pick up before scanning, scan the same type elsewhere, gather on the move, interrupt a pickup and try the same empty source twice. | Initial and final source counts, inventory delta, remaining oxygen at turn and arrival. Repeat with the sound muted beyond 35 m. |
| 05 | Attempt repair one item short. Submit exact recipe. Repeatedly interact during repair. Leave during assembly. Block collection with a full pack. | Before/after material ledger, elapsed time and one recoverable output. Confirm no charge on refusal. |
| 06 | Compare 10 s in the cabin before and after filtration. Swap tanks, exit halfway and return. Try full tank, empty active tank and interrupted supply. | Time series for both tanks, connected tank ID, body temperature, station state and actual draw. Confirm no gain before repair, no overfill and no transfer between tanks. |
| 07 | Run a normally provisioned hour and isolated hunger, thirst, cold, heat and oxygen tests. Eat and drink while submerged and in the cabin. | Health and impairment changes, time of each meal and drink, ice-to-water ledger and recovery conditions. |
| 08 | Reach the air cave with the starter suit and a spare. Surface on a partial tank, wait, swap, collect and return. Try full storage, early discovery and immediate resubmersion. | Both tank readings, time, other vitals, depth, reserve on return, one recoverable rare piece and no refill in the cave. |
| 09 | Repair in both orders. Test zero in open water, in cave air, during fabrication and during each insertion. Compare finishing just before zero, exactly at zero and just after it. | Clock, socket and filter state, inventory and outcome. No automatic success from elapsed time. A full bank clears only the power fault. |
| 10 | Test an early retreat, unnecessary cargo, heavy frost, near blackout, missing equipment, depleted spare and session reset. | Shortest reproducible cases, fixes, limitations and a comparison of the opening and repaired mixes. Verify the oxygen voice through operating machinery. |
| 11 | Run a complete first-hour attempt in real time from fresh state through both repairs. Include a controlled timeout separately. Check no extra items or debug aids are required. | Candidate ID, build time, inputs, actual outcomes, omissions, performance and director decision. |

For development use targeted state setup for deadline boundaries and isolated deprivation. Keep at least one uninterrupted, real-time success attempt in the final evidence. Confirm a fresh launch does not restore the prior run. Campaign save and reload tests belong to P03.

## Closeout record

Keep one approved build and its ZIP in the local Builds directory. Record the launch path, archive name, byte count, SHA-256, tested version, any untested changes, sign-off and open risks here. Put only the selected final references in `Approved/`. Keep required art inputs with their source assets. Do not infer a pass from a prior prototype.
