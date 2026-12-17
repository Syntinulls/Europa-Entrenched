# P01-E · Supplemental sound review

The approved first mix remains intact. The director approved all eleven additional cues on 16 December. In-game balance remains open. Start with [Return Study](Return-Study.wav) at the same playback volume as the original [game trip](../../../Verification/P01-Sound/Trip.wav). The study uses the approved ocean layers at unity. It is a studio mix of the new assets and selected existing tracks. The timestamps describe this audition only.

| Seconds | Listen for |
| --- | --- |
| 0–6 | The low vibration beneath cabin ventilation and a short wrist chime at 3.1 s |
| 6–18 | The seal gives way to the ocean. Fin strokes alternate beneath short, airy breaths. |
| 18–30 | A distant call beneath the ice. Check whether the source feels too recognizable. |
| 30–37 | A falling pair warns of low air. At 31.4 s, listen for a beacon arriving during inhalation. |
| 37–44 | Air returns to the cabin. Check that the metal vibration stays beneath the breath. |

## Source cues for Fable

All eleven individual cues are mono, 48 kHz, 24-bit PCM. [Measured levels](Levels.md) refer to the WAVs before gain. The proposed gains below are linear. Keep the stereo study out of the build.

| Files | First listening comparison |
| --- | --- |
| [Hull](Hull.wav) | Loop the 24 s take inside the pod. Start at 1.0 beneath the original cabin track. Compare with the existing faint Depth bleed and avoid stacking them if the cabin becomes too bass-heavy. |
| [Wrist alert](Wrist-Alert.wav) | A single short resonant chime at 0.78. Try on a new urgent condition with the helmet off. Avoid repeated alerts for an unchanged condition. |
| [Low air](Low-Air.wav) | A downward interval at 0.82. Test on a threshold crossing with the visor active. Keep the navigation pulse easy to separate. |
| [In A](Effort-In-A.wav), [out A](Effort-Out-A.wav), [in B](Effort-In-B.wav), [out B](Effort-Out-B.wav) | Try these shorter takes at natural speed for hard swimming. Center at 0.59. Each pair fits within 2.6 seconds with space for pauses. Preserve calm v02 at rest and cruise. |
| [Stroke A](Stroke-A.wav), [B](Stroke-B.wav), [C](Stroke-C.wav) | Tie the pressure swell to a propulsive fin stroke. Leave coasting quiet. The study uses 0.90 near and 0.67 far, alternating sides. |
| [Distant call](Distant-Call.wav) | A single offscreen event. The study places it slightly right at 0.59 left and 0.90 right. Compare against silence on a mineral inspection. Keep FarStrain and IceShift clear of the call during review. |

## Verification

[Source](score.py) uses Blender's bundled Python and NumPy. All twelve renders passed a sample roundtrip, channel count and peak check. The hull uses periodic synthesis and its seam step was checked against ordinary adjacent samples. The audition peaks at −7.0 dBFS. Headphone review, loop audibility, physical device playback, live positioning and integration remain open. No approved files or gameplay systems were altered.
