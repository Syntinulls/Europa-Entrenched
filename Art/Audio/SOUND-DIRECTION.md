# Europa: Entrenched · Sound direction

**D07b · 15 December 2026** · Let the player hear more space than they can see. The instruments may look like 1980s hardware. The water should sound immense, continuous and alive. Avoid sharply stepped pitch, repeated electronic tones and conspicuous short loops in the environment.

## Open water · The Barrens

[Approved 72-second stereo reference](P01/Erebus-Open-Water-v01.wav) · 15 December 2026. The director heard a vast space and felt uneasy from the water and distant ice alone. Preserve the original mix as a reference. Leave room between breaths and beacon pulses for the ocean to hold the player's attention. Test that the unease survives a quiet swim without music or a creature call.

The deepest sound should be the hardest to locate. Keep a broad, slowly changing rumble underneath the scene. Let softer currents move across it independently. Occasionally something displaces enough water to be heard from far away. Leave the listener time to wonder what moved. Let long stretches pass with only water.

### Source tracks and audition mix

All files are 48 kHz, 24-bit PCM WAV. The study uses filtered noise, slowly varying levels and layered resonances. Three continuous tracks have six-second crossfades built into their loop boundaries. The two events each have their own tail. The master has entrance and exit fades and is for review only.

| Source | Placement in the study | Purpose |
| --- | --- | --- |
| [Depth](P01/Depth.wav) | 0–72 s, mono centered equally in both channels | Low pressure-like movement concentrated around 30–110 Hz. Keep it diffuse and steady through turns. |
| [Current](P01/Current.wav) | 0–72 s, stereo | Independent swells around 160–190 Hz carry the sense of movement on smaller speakers. |
| [Drift](P01/Drift.wav) | 0–72 s, stereo | A very quiet upper layer keeps the water audible when the bass recedes. |
| [Ice shift](P01/IceShift.wav) | 13.9 s, left gain 0.64 and right 0.35 | Short muted displacement with a soft, uneven decay. |
| [Distant strain](P01/FarStrain.wav) | 27.6 s, left gain 0.65 and right 0.88 | A slow rise and retreat whose origin stays uncertain. |

The three beds play at unity in this reference. Fade the master in over two seconds and out over the last six. Measured master loudness is −22.1 LUFS integrated and true peak is −5.7 dBTP. Treat these as audition measurements. Leave room for the player's breathing, alarms and equipment when mixing the game.

## Pod bearing · first audition

[Single pulse](P01/Pod-Beacon-v01.wav) · [24-second return preview](P01/Beacon-Return-Preview-v01.wav)

The mono pulse combines a rounded 642 Hz onset with a quieter upper partial, a delayed detuned resonance and a short tail. Keep the initial sound distinct from the slow environmental swells. Align the peak on the visor trace with the onset. The tail is part of the asset. Allow space for it to decay.

The stereo preview uses seconds 23–47 of the approved ocean reference. Five pulses begin at 2.2, 6.6, 11, 15.4 and 19.8 seconds. The listener turns from a leftward bearing through center, overshoots and centers again. This is an audition of direction and relative level. Test cadence, depth cues and audibility with breathing in the game. Use the mono source for integration. Both exports are 48 kHz, 24-bit PCM.

## P01-E · Quiet breathing v02

[Hatch roundtrip v02](P01/Hatch-Roundtrip-Preview-v02.wav) · [Suit and beacon v02](P01/Suit-Return-Preview-v02.wav)

The director wants a quiet, airy human breath. Remove the bubbling, low turbulence, hard attack and reflected tail of the first pass. Keep the mechanical click out of ordinary breathing. The valve sound remains a separate option for a deliberate equipment action.

Use the new mono pairs [inhale A](P01/Inhale-v02.wav) and [exhale A](P01/Exhale-v02.wav), [inhale B](P01/Inhale-B-v02.wav) and [exhale B](P01/Exhale-B-v02.wav). The alternate takes have different envelopes and resonances. Leave room for silence after release. Increase cadence before volume under effort. For the first comparison keep source levels intact, center both channels at 0.59 linear gain and avoid automatic normalization.

These are original synthesized trials. Source RMS is about 16 dB below v01. The 34.5 s audition measures −22.2 LUFS integrated and −5.6 dBTP. The waterline effect still plays at the hatch. Use the 24 s suit preview to judge breathing away from the waterline. Both previews are for review only.

## P01-E · Suit and hatch audition

**Archive · v01.** Retain this pass for comparison and use the unchanged hardware and cabin cues below. Replace the old breathing pair and timing with v02.

[Full cabin-to-water return, 34.5 seconds](P01/Hatch-Roundtrip-Preview-v01.wav) · [Breathing and beacon comparison, 24 seconds](P01/Suit-Return-Preview-v01.wav)

These stereo previews compress the timing for listening. Start in the cabin. The seal begins at 4.2 seconds and the waterline passes at 4.9. Breathing accelerates in the middle, slows as the swimmer regains the bearing and gives way to cabin air near 28 seconds. The preview uses the approved reference mix. Play the separate source tracks in Unreal. Leave all preview files out of the runtime package.

| Mono source · 48 kHz, 24-bit PCM | Intended use |
| --- | --- |
| [Cabin air](P01/Cabin-Air-v01.wav) | 32 s ventilation loop with a blended seam. Crossfade as the eye passes the surface. It can run while tank filtration is offline. |
| [Helmet seal](P01/Helmet-Seal-v01.wav) | Start at closure onset. The latch lands around 0.25 s into the 0.3 s seal. Allow the short tail to play. |
| [Waterline](P01/Hatch-Waterline-v01.wav) | One movement of water per actual surface crossing. Avoid overlapping full-volume tails on rapid reversals. |
| [Helmet release](P01/Helmet-Release-v01.wav) | Start when the helmet opens in breathable air. Keep the latch close and let cabin noise return. |
| [Inhale](P01/Inhale-v01.wav) · [valve](P01/Valve-v01.wav) · [exhale](P01/Exhale-v01.wav) | Center on the listener. Start with a relaxed five-second cycle. Put a quiet valve click just before release. Shorten the gaps with effort, then shorten the breaths. Leave a pause after exhalation. |
| [Lamp switch](P01/Lamp-Switch-v01.wav) | Two-part mechanical click, aligned to the physical switch. |
| [Wrist raise](P01/Wrist-Raise-v01.wav) | Fabric and cuff movement. The soft stop falls near the end of the 0.2 s gesture. |

First-pass sources are synthesized. The roundtrip preview peaked at −5.3 dBTP. In the suit preview, the inhale, valve and exhale use linear gains of 0.39, 0.40 and 0.43 over the beacon preview. Compare with the beacon-only mix at the same listening level. Check whether the pulse at 15.4 seconds still cuts through heavier breathing. Check for repetition over several minutes before deciding how many alternate breaths to produce. Listening approval and in-engine testing remain open.

## From cabin to water and back

- **Pod air** — Keep machinery close, uneven and attached to identifiable fixtures. Small metal reflections make the cabin feel cramped. Outside movement reaches the listener through a dull hull vibration.
- **Hatch** — Use the brief seal and change in breathing perspective to mark the crossing. Let the cabin lose detail quickly while a low vibration carries through.
- **Suit interior** — Breaths, the valve and contact with the cuff stay intimate and centered. Exertion changes the breath rhythm. Let the bearing pulse stay distinct even during panic.
- **Open water** — The local machinery recedes. Keep the broad water bed stable as the player turns. Anchor individual ice movements in the world. Thin the distant sound behind a shelf. A cave should narrow the perceived space, with closer reflections and less lateral drift.
- **Return** — Cut the sense of width as the helmet comes off. Leave a trace of the ocean through the floor. The first clear breath in air should be audible without a musical cue.

## Integrated mix review

**Approved 16 December 2026.** The director accepted the first integrated mix without changes. Preserve the current balance as the comparison for new cues. Additional sounds require their own review.

**First integrated mix · 16 December review.** [Listen to five offline recordings](P01-Listening.html) from the packaged build. The [sound report](../../HANDOFF.md#p01-e--sound-integration) identifies two listening priorities. Check for cut-off breaths during exertion and a distant beacon masked by inhalation. Preserve the quiet baseline for comparison. The next asset batch covers low air, wrist alerts, exertion breaths, hull vibration and swimming strokes.

1. Compare the trial and this study at matched listening volume. Ask what sounded near, how far the water seemed to extend and whether the long sound suggested a specific source.
2. Play the beds through three loop boundaries on headphones and ordinary speakers. Check for clicks, recognizable repeated swells, harshness, bass fatigue and loss of presence in mono.
3. Test the pod bearing, low-air cue and labored breathing over the busiest passage. Keep warnings legible without suppressing the ocean completely.
4. Place and vary the events independently. Avoid replaying the two events at the study timestamps on every swim. Record the build and observations in the handoff.

GPT owns the sounds and mix direction. Fable handles playback and technical verification. Headphone, speaker and in-engine listening checks remain open.
