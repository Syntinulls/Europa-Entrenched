# P01 hatch sound · revised impacts

[Water rush A–C](Preview/Water-Rush-Trio.wav) starts at 0.88 s, swells at visor contact and becomes a thinning bubble wake. [Deck landing A–C](Preview/Boot-Blend-Trio.wav) places the second boot 15, 13 or 17 ms after first contact. The plate gives under the second boot and settles as the knees bend. The complete file including reflections lasts 260 ms. The reel includes lead-in silence. Use only the individual mono takes in Unreal.

Listen at the same volume to [Entry](Preview/Entry-v2.wav) and [Exit](Preview/Exit-v6.wav). Each is 6.5 seconds from the key press. These stereo studies use the A takes, the approved ocean beds, cabin at 1.6 and original seal and release at 0.70 and 0.85. The studies lower cabin gain behind the glass and hold the ocean low for 400 ms from 1.25 s. On return the cabin rises as the visor opens. Check whether the landing reads clearly after the falling water and whether the quiet release of air still feels voluntary.

## For Fable

Import only the 24 mono WAVs listed in [Import.csv](../Import.csv). Retire Boot-Slap, Glass-Knock, Thump-Bubbles, Landing, Deck-Landing, Deck-Strike, Cabin-Strike and Boot-Pair. The new files already include the intended level changes. Disable per-file normalization. Preserve their relative levels at unity for a first comparison. All are 48 kHz, 24-bit PCM. [Measurements](Levels.md) include both studies. Replace the old shared waterline event. Trigger on the actual milestones below, with time in seconds as a reference for uninterrupted travel. Vary takes independently without immediate repeats. No extra pitch changes in these studies.

| Direction | Seconds | Source | Anchor |
| --- | ---: | --- | --- |
| Down | 0 | Existing seal | Visor starts closing |
| Down | 0.88–2.75 | Water-Rush A–C | Trigger once. The water swells at 1.17 and bubbles thin out through 2.75. |
| Down | 1.68, 3.64 | Existing v02 inhale, exhale | Preview only, both at 0.59 |
| Up | 0.27–0.47 | Surface-Suck A–C | Align the end to the glass leaving the pool |
| Up | 0.47–1.10 | Pour-Off A–C | Burst with the glass, then the sheet breaks up as boots emerge at 0.72 |
| Up | 1.30 | Boot-Blend A–C | Two closely spaced boots with a shared deck flex. Play one file once at first contact. Cabin reflections are baked in. Bypass further reverb on this cue. |
| Up | 1.57 | Existing release and Controlled-Out A–B | One exhale during opening, in place of a simultaneous breathing beat |
| Up | 1.96–5.95 | Drip-Metal A–E and Drip-Pool A–E | Scatter around the plate and aperture. Thin and soften toward six seconds. |

Exit uses Metal A at 1.96, Pool B at 2.19, Metal D at 2.86, Pool C at 3.62, Metal E at 4.33 and Pool A at 5.54. Stereo gains for the unchanged sounds are in the original mix notes in [impact.py](impact.py). Keep the helmet contacts centered. On reversal cancel pending events and fade interrupted tails over 80 ms or their remaining duration. Check for orphaned hits, doubled breathing and drips following a fresh dive.

The six revised mono files, v2 entry and v6 return were rendered separately with Shotcut FFmpeg. The original Blender pass remains as source material. Its generator does not reproduce these revisions. The v6 return changes only the landing sound. Hardware listening and Unreal playback remain open.
