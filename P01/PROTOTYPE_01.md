# Prototype 01 — The return swim

**Scope approved 15 December 2026** · Design 0.41 · Unreal 5.9 · Windows x64 trial · [Master decisions](../EUROPA_ENTRENCHED.md) · [Shared handoff](HANDOFF.md)

**Final Windows build · 17 December 2026, 10:22.** [Local launcher](Builds/Prototype01-Hatch-Fix/Windows/Play%20Prototype%2001.cmd) · [Closeout](HANDOFF.md#prototype-01-closeout) · [Listening page](Art/Audio/P01-Listening.html).

**Can a new player leave the last visible light, recognize when to turn back and find the hatch using the helmet alone?** Aim for a 5–10 minute excursion. A successful return should bring relief, followed by the realization that breathing cabin air has left the tank nearly empty.

## Playable sequence

1. **Inside.** Start in a cramped, powered pod with side and floor windows. The visor is recessed inside the helmet. Raise the wrist to check vitals. A physical panel shows that the tank filter is offline. The bottom hatch is the way out.
2. **Crossing.** E or X starts one uninterrupted crossing. Further presses are ignored and the prompt stays hidden until the plates close 0.4 seconds after arrival. The transition seals the helmet, changes the sound and brings up the instruments. See a rock lip fall away into darkness. Place the seabed approximately 100 m down, invisible from the hatch.
3. **Outbound.** Follow fractured ice past the strobe's visible range. Sweep the lamp over one loose mineral. The reticle changes within reach. A brief inspection gives the player a reason to turn away from the pod. Let a distant call pass without a visible creature.
4. **Decision.** Coast, turn and try a faster swim. The oxygen reading drops faster during exertion. Temperature changes gradually. Test an optional short descent to feel the extra effort. Apply frost at the edges while preserving instrument readability.
5. **Return.** Turn until the acoustic pulse centers, then follow the exterior strobe to the hatch. The HUD clears as the tinted visor slides into the crown. The wrist still reports the remaining tank volume. Let the player inspect the filter again.
6. **Repeat.** Offer a test restart. Compare an easy swim, sustained exertion, cold exposure and an empty tank on separate runs. For this prototype only, a blackout can end the trial. Campaign recovery rules remain D43.

## Visual direction

Use the [game-wide art guide](Art/ART-DIRECTION.md) for models, textures, lighting and fog. Compare a small representative section of the ice route and cabin against the approved images. Geometry used to prove movement can remain provisional.

## Interface concept

![Starting visor with a directional pulse, oxygen volume, temperature needle and three vital dials](Art/Visor-P01-v01.png)

**Approved art direction.** Thin phosphor marks sit just inside the curved glass. Keep black water visible between instruments. Use fixed-width numerals so the oxygen reading stays in place as it changes. The example 184 L is illustrative. No tank capacity or consumption rate is locked.

[Approved wrist monitor](Art/Wrist-P01-v01.png) · [Instrument layout and motion notes](Art/P01-Instruments.md). Test a gentle lag of hands and equipment during a turn under D49. Keep the visor steady and the wrist legible.

| Surface | Proposed behavior for the test |
| --- | --- |
| Upper visor | Each audible pod pulse produces a matching trace. The peak moves left or right with bearing. Test a split peak at the outer edges for directly behind and a single centered peak for ahead. No distance text or floating marker. |
| Lower left | Remaining oxygen volume and an arc showing fraction of capacity. [Vertical thermometer](Art/Instruments/Thermometer-review.svg) with snowflake, heat waves and one to three trend arrows. No digits or scale marks. |
| Lower right | Compact health, food and water dials. Leave these positions empty until the underlying systems exist. |
| Center | Show the glyph and verb below the reticle when targeting the mineral, hatch, deck control or filter. In air, wait until the visor opens fully. No object outline. |
| Flashlight | Charge marks on the casing. Test visibility in a normal grip. |
| Wrist | A dedicated control raises the same vitals in air or water. Show only tank draw in L/min beneath remaining volume. Display 0.0 L/min in breathable air. Omit the air-source label. Lowering the wrist in air leaves no overlay. |
| Pod | Physical filter and hatch indicators. Test a brief wrist warning tone and visible device light when the visor is off. |

**Later inventory layout** · UX-09 · reference only

| Left | Center | Right |
| --- | --- | --- |
| Worn equipment and modules | Personal grid | Open container grid |
| Carry weight | Hands | |
| Injuries, symptoms and relief | Equipment belt | |

## Delivery order and shared dependencies

| Order | Fable technical work after approval | GPT creative delivery | Evidence before advancing |
| --- | --- | --- | --- |
| 1 · MOV-01/02 | Confirm reusable trial features, input support, body scale, hatch clearance, rig and asset format needs. Establish a repeatable pod-to-ice route. | Block out the pod, ice ceiling and shelf in Blender. Establish light falloff and strobe position. | Walk, cross, swim, coast and return with both input methods. |
| 2 · SUR-09 | Connect oxygen volume, exertion, thermal response, temporary cabin power and disabled filtration. Provide repeatable exposure tests. | Produce breathing and water transitions, frost states and warning cues. | Compare level, vertical and accelerated swims. Confirm neither cold nor oxygen depletion directly drains health. |
| Before Step 3 · P01 assets | Integrate the approved art and audio into the current survival build. Package a separate Windows trial. | Gallery approved and import set verified. | Fable reports build and checks. Director playtests and explicitly releases Step 3. |
| 3 · UX-02/08, WORLD-04 · Complete | Connect instrument states, target feedback, bearing and wrist access. Report safe display bounds and input glyph needs. | Deliver separate dial faces, icons, trace treatments, device readouts, hand poses and hatch motion. | Test the return with audio muted and inspect the wrist on both sides of the hatch. |
| 4 · QA-05 · Complete | Packaged the thermometer and 12–35 m strobe fade. | Verified the archive and reviewed the first response. | Director fully approved the 10:22 package. Player direction moves to P02. |

### Creative asset register

**16 December · Step 3 complete.** The director approved the 21:23 Windows package including all [six revisions](HANDOFF.md#director-playtest-notes--16-december). The [final reticle placement](HANDOFF.md#directors-prompt-decision--16-december) supersedes the [gallery](Art/P01-Step3/Review.html) cabin mockups. [Results and remaining limitations](HANDOFF.md#step-3--fable-report). [Step 4 final revisions](HANDOFF.md#step-4--final-revisions) follow the first playtest.

**P01-A–D · Industrial art pass v02** — [Side-by-side review](Art/P01-Gallery.html) · [Blender sources, exports and maps](Art/Wear-v02/). Director approved the look for player technology. See the Step 3 report for packaged results. The original assets below remain the comparison baseline.

| ID | Deliverable | Current evidence and next step |
| --- | --- | --- |
| P01-A | Environment and lighting | [Working hatch and pod study](Art/P01-Final/Pod/Notes.md) and [Barrens route, lighting and mineral](Art/P01-Final/Ice/README.md) approved. Pod and route integrated. The director accepted the underwater lighting and fog. |
| P01-B | Body and props | [Suit, hands, fins and equipment](Art/P01-Final/Diver/Diver.blend) and [empty-handed cabin movement](Art/P01-Final/Diver/CabinEmpty.gif) approved. Imported and tested in the packaged game. |
| P01-C | Motion | [14 diver clips](Art/P01-Final/Diver/Notes.md) and [sliding hatch](Art/P01-Final/Pod/Hatch.webp) approved. [Hatch runoff v03](Art/Instruments/Hatch-review.html) approved for the first pass. The director approved the integrated hatch transitions. |
| P01-D | Interface | [Visor v01](Art/Visor-P01-v01.png), [wrist monitor v01](Art/Wrist-P01-v01.png), [single-rate wrist layout](Art/Instruments/Wrist-review.html), [pod bearing](Art/Instruments/Trace-review.html), [vital dials and exposure states](Art/Instruments/Visor-review.html) and [interaction prompts](Art/Instruments/Interaction-review.html) approved. Final placement approved. Physical controller validation remains open. |
| P01-E | Sound | [First integrated mix](Art/Audio/P01-Listening.html) approved. [Eleven additional cues](Art/P01-Final/Audio/Notes.md) approved. Live device testing remains open. |

### Test record · QA-05

[Player first impressions](Playtests/P01/First-impressions.pdf) · [Interpretation guide](Playtests/P01/README.md) · [Session results](Playtests/P01/Results.csv). Collect the player form after the first attempt and before explaining the cues. The director closed P01 after the first session. The unchecked items below are follow-up questions for future testing. A numeric rating alone cannot establish those outcomes.

First impressions use only the ten numeric player ratings. No additional form, written response or interview is required. Keep technical and controlled test records separate.

- [ ] A new player can locate the hatch, leave, inspect and return without a waypoint or coaching. Repeat with keyboard/mouse and controller.
- [ ] Facing away from the pod gives a distinguishable signal. A muted run remains navigable. Record the first turn with the pod out of view before its synchronized lights give away the bearing.
- [ ] At maximum frost the player can read oxygen, judge temperature direction and locate the pod. The wrist agrees with the visor.
- [ ] MOV-05 — A fast look reversal moves the hands naturally without moving the visor or disrupting targeting. Check both inputs, reduced sway and hatch clearance.
- [ ] Entering the pod stops tank use without refilling it. The player can explain the difference. Repeated hatch presses during transit and plate closure leave the correct breathing source and display active.
- [ ] Test cold and oxygen failure separately. Verify warning and rescue opportunities before blackout. Record any case where the player cannot understand why the run ended.

**Deferred from this trial** — full inventory and condition screens, personal log progression, active hunger and thirst, campaign death and saves, timed repairs, crafting, caves, predators, vehicles and advanced mapping. Record any scope change in the handoff before treating a deferred feature as required.
