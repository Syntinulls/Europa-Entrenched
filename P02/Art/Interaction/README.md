# Repair audio 07

Only [Lock.wav](../Fabrication/Lock.wav) changes from 05. See [hash](../Fabrication/Import.csv). Rebuild with Mechanics.py then Master.py. Same mono 48 kHz PCM16 and RMS. One 1.24 s stroke with silent boundaries. Preserve the existing trigger and gain. If played repeatedly during repair, stop on cancellation or completion and avoid a duplicate commit hit. Cycle remains cassette assembly. Review stems and repeats stay out of the game.

# Interaction audio 05

Only Denied.wav changes in the import list. Refresh it for missing materials at the existing gain. The director supplied `Short,_electronic_si_#2-1797709143798.wav` (SHA-256 B854937F127D3EDE7D16C2A4A238BC2D57C1C60D88F07106ACAFD06FE8674210). Pass its quoted path to Master.py to regenerate the cue. Both pulses retain their original timing and pitch. The mono mix has a 2 ms fade in, a 40 ms fade out and a total length of 600 ms. Active RMS over 440 ms matches revision 04 at −15.8 dBFS. The original stays in Downloads.

Rebuild Fabrication with Mechanics.py first, then run Master.py here with Python 3. The [manifest](Import.csv) lists 18 mono PCM24 masters at 48 kHz. Keep prior source folders and their hashes intact.

## Fable handoff

- Use Denied.wav once per refused attempt on power cells, fabricator repair or a recipe with missing materials. Suppress the overlapping stall and generic blocked sound for these attempts. Keep Blocked for other invalid actions.
- The other 17 masters replace the same filenames from Equipment, Expedition, Cabin and Carryover for Step 05. Each has twice the original amplitude (+6.02 dB). Preserve existing playback gain, looping, distance and ducking. Alternatively, apply that lift to those original assets in the mixer. Never apply both.
- Use the six updated [fabrication masters](../Fabrication/Import.csv) directly. Lock is the 1.08 s repair one-shot on successful commit. Engage remains a short latch on accepted E press per the 13:26 single-press direction. Ignore further presses during repair. The earlier hold in the audio study only demonstrates cue timing. No extra gain on these masters.
- Leave ambience, alarms and speech at existing levels. Check the combined peaks, audibility and speech priority in the pod and open water. The four Low and High WAVs are review only. Each pair compares the same new cues at half and full gain with one ambience channel at −28 dBFS RMS. They do not reproduce the engine mix.
