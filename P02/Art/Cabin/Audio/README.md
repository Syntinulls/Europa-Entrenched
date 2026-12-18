# Cabin faults and controls · Step 02

[Listen in context](Review.html) · [Cabin](Cabin-preview.wav) · [Isolated](Dry-preview.wav) · [Levels and hashes](Cues.csv) · [Editable synthesis](press.py)

The current fault is a short mechanical response when the player tries the station. Leave long intervals of ordinary cabin sound. The clock operates a loaded relay. A second strike at five minutes gives it more urgency without competing with the oxygen warning's electronic tones and speech.

## Fable integration

Use the eight one-shots under `Cues/` only. Positions are Blender metres, +Y forward, hatch deck origin. Map sounds to the visible component if its position changes. The stereo field and distance response are runtime decisions. The audition is mono.

### Locker addition after the 17:00 package

[Three-second locker mix](Locker-preview.wav) · [Open](Cues/Locker-Open.wav) · [Close](Cues/Locker-Close.wav) · [Source](locker.py)

In the separate locker reel OPEN begins at 0.35 s and CLOSE at 1.73 s. Fire one cue on accepted motion start at unity gain, attached to Locker_Door at (−0.795, −3.25, 1.25) closed and Z 0.49 open. OPEN releases a spring and lands against rubber. CLOSE lifts and catches. Each includes the end stop within 700 ms. Suppress repeats during movement and silent resets. No extra impact or loop.

### Original 13-second reel

| Preview start | Asset | Position | Trigger |
| ---: | --- | --- | --- |
| 0.55 s | Filter-Seat | (0.318, 1.016, 1.29) | Deliberate offline inspection. Dry valve attempts to seat, catches and closes. No tank gain. |
| 3.10 s | Fabricator-Stall | (0.778, −3.25, 1.38) | Deliberate offline inspection. Starter briefly engages, slips and stalls. No repair progress. |
| 5.30 s | Log-Open | Local wrist, dry | Log page opens. Use once on the page change, independent of equipment movement. |
| 6.20 s | Log-Close | Local wrist, dry | Log page closes. Do not stack with an automatic transition or a second keypress sound. |
| 7.70 s | Relay-15 | (0.235, 1.054, 1.88) | One contactor stroke as the clock first passes 15 minutes remaining. |
| 10.40 s | Relay-05 | (0.235, 1.054, 1.88) | Two closer strikes as the clock first passes five minutes. The second is baked in. |

Keep the four machine events cabin-local. Neither passive reticle focus nor panel refresh makes a sound. Suppress repeated fault attempts within four seconds per machine. Stop fault triggers after repair. Each countdown threshold fires once, only while power is failing. Skip missed thresholds outside the cabin. The power bank itself can stay silent. When active alarms coincide, give oxygen and the hatch priority. No speech, music or periodic warning loop is added.

Start at unity gain for each cue at its source and preserve relative levels. Keep the relays audible across the cramped pod. Allow modest attenuation for the station sounds. All machine sounds contain short enclosure reflections. Check for excessive tails before adding room sends. Use the existing wrist device treatment in water.

## Source and checks

Run `python press.py` with NumPy installed to render the original procedural sounds. The only external inputs to the preview are the two carryover beds under this prototype's Art folder. The 13-second mix uses Cabin-Air-v01 × 1.6 and Hull × 1, a common reference level before the Windows compensation stage. Compare both previews at the same volume.

Run `python locker.py` after press.py to add the door cues and extend the CSV. All eight exports decoded as mono, 48 kHz, 24-bit PCM. Round-trip sample errors were below one quantization step. Cue peaks range from −20 to −12 dBFS. Both door cues peak at −17 dBFS. The CSV includes per-file RMS, peak, duration, audition time within the respective reel, size and SHA-256. In-engine placement of the door, audibility and director listening review remain pending.
