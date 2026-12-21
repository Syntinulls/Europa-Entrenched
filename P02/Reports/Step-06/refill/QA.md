# Refill audio · director revision 2

Review only. All four files passed mono, 48 kHz and 16-bit PCM checks.
The preview joins Start, two full Loop passes and End at unity gain.
The three joins occur at 0.36, 6.36 and 12.36 seconds. The preview matches
the decoded masters sample for sample. Start and End have silent outer edges.

| File | Frames | Seconds | Peak dBFS | RMS dBFS | DC in PCM units |
|---|---:|---:|---:|---:|---:|
| Refill_Start.wav | 17280 | 0.36 | -17.48 | -31.46 | -0.304 |
| Refill_Loop.wav | 288000 | 6.00 | -25.51 | -36.91 | 0.000 |
| Refill_End.wav | 51840 | 1.08 | -15.48 | -32.95 | 0.039 |
| Refill_Preview.wav | 645120 | 13.44 | -15.48 | -36.16 | -0.005 |

All three joins cross from 0 to -1 in signed PCM units.
Loop RMS in 100 ms windows ranges from -37.74 to -36.06 dBFS.
The leak repeats without a fade. For a mid-loop cutoff, fade the outgoing
air over 9 ms under the snap. Keep the masters at their relative levels.

The valve closes immediately. The completion sound begins 142 ms later.
A low 391.5 Hz pickup leads into the fabricator's 522 and 783 Hz notes.
All three sounds use original synthesis. The review has no game mix or spatial processing.

Rebuild from the workspace root with `python -B P02/Art/Filtration/Refill/Refill.py`.
The SHA-256 manifest uses paths relative to P02.
