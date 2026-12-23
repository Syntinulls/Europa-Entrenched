# P02 sound audit · 22 December 2026

## Round three

Use [Round three](http://127.0.0.1:49294/) or restart with `python -B P02/Reports/Sound-Audit/listen.py --third`. Next open jumps to the remaining four sets. Save picks writes third-review.json. Keep second-review.json as the prior record.

third.py reads Crack, Shift and Rustle under Clips. The twelve mastered edits had no automated noise flags. K-weighted 200 ms levels measured −25 dB for rock fractures, −28 for slower paired tool movements and −31 for the lower plastic and cloth blends. The trims are proposed. Wrist B may sound brighter than expected. All four sets retain original lengths. Eleven choices and eleven notes verified live. Chrome played 60 clips muted and verified isolated saving with check_listen.py --third. Subjective listening and game balance remain open.

## Round two

23 December · Use [Round two](http://127.0.0.1:49293/) or restart with `python -B P02/Reports/Sound-Audit/listen.py --second`. Four picks and eleven briefs carry forward. Save picks stores the new review in second-review.json. Keep the earlier review.json and mastered.json intact.

The five local folders under Clips hold dry edits and source evidence. Station uses sequences.py for separate scan, seating and spark layers and vent, catch and confirmation layers. Scans, sparks and chimes are synthesized. The other layers use Freesound HQ previews. The station timings are proposals. Locker options pair by letter. Each Fab Cycle loops for six seconds per pass.

second.py combines the five rows.json files, checks source and edit hashes and licenses and runs master.py. Preserve reviewed outputs before rerendering. The 33 new edits measured −25.31 to −25.00 dB K-weighted over 200 ms with sample peaks at or below −2 dBFS. All three loop boundaries measured below the 99th percentile of within-loop sample changes. Listen for repeating artifacts. Fourteen edits flagged for listening across motor, locker, filter, refill and wrist sets. Check for unrelated hiss and background sounds before accepting any take. Chrome passed muted playback and isolated save and reload with check_listen.py --second. No subjective or in-game verification yet.

## Listening review

Use [Balanced previews](http://127.0.0.1:49292/) for round one. Start with `python -B P02/Reports/Sound-Audit/listen.py`. The original picks.json seeds the first visit. Save picks writes choices and optional notes together to local review.json. Read notes for cues marked redo before sourcing. Notes are retained when switching choices. Layered options use the full combination of source IDs. Preserve the reviewed manifest, WAVs and decisions before replacing a batch.

### Mastering external effects

Apply this pass to every outsourced effect before comparison and again to the exact final source before requesting release. Keep dry originals. Reject unrelated speech, hiss, room tone and hum at intake. Listen to attacks, gaps and tails on headphones at a fixed gain. Replace noisy takes when cleanup damages the intended sound. Keep intentional air, motor or fabric noise when the brief calls for it.

Run `python -B P02/Reports/Sound-Audit/master.py` after clips.py. It checks source hashes, applies gentle 2:1 compression and look-ahead limiting, and writes separate 48 kHz mono 24-bit Balanced WAVs and mastered.json. The reference is the loudest 200 ms of K-weighted audio at −25 dB with a −2 dBFS sample ceiling. This short-event measurement is neither integrated LUFS nor a true-peak guarantee. Check level deviations over 1 dB. Review sustained, broadband and tail flags by ear. Flags can also indicate the intended effect. Check unflagged sounds too. Compare across adjacent cues, correct distracting bass or harshness, then remeasure and audition in context before accepting the mix. Preserve deliberate differences in distance and warning priority.

Run `python -B P02/Reports/Sound-Audit/check_listen.py` for the first batch on an isolated port. Current plays the untouched game source. The four earlier choices are preferences for the source recordings only. Each new render needs separate approval by revision and hash.

### Original comparison

Astra resumed the audit on December 22. The first page on port 49291 wrote picks.json keyed by cue and first source ID, keep or redo. The original 15 selections remain in selection.json.

All 32 HQ MP3 previews passed the API license filter. The 45 WAV edits use mono excerpts, fades, level matching with peak protection and seven layered options. choices.json records source credits, license links, cut starts and SHA-256 hashes. Timing and levels are based on waveform measurements. Check the cuts by ear. Approval of a pick alone does not release it for import.

To reproduce locally, use the rate-limited batch command below for missing previews. Run clips.py with NumPy 2.2.6 and SoundFile 0.13.1 in .audio. It regenerates Clips and choices.json, so preserve any reviewed revision first. Run check_listen.py with port 49291 free to check playback and isolated saving in Chrome. Library, Clips, dependencies, picks and credentials stay local.

## Initial audit history

Desk task 2ef2a4e78f7c458594a53cfa221ff6b0. Open Audit.cmd starts the review on http://127.0.0.1:49290/ using the local P02 Unreal imports and WAV sources. While running, use that address directly. The local selection.json holds the latest submission. A new submission replaces the whole list.

All 82 WAVs matched the import MD5 records. catalog.json preserves their paths and SHA-256 hashes. Chrome decoded all 82, began playback and returned the selected test IDs on a separate in-memory test endpoint. The live desk answer 0a9203deed2d4154aef813fd9640ffb9 confirmed the submission. The 15 IDs in shortlist.json match it. The audit plays raw sources outside the in-game mix.

[Shortlist](shortlist.html) contains three proposed options per ID from 32 Freesound listings. The director requested links pending downloads in 81f6450c30d0452fb6deaed58946584b after both browser and scripted requests returned HTTP 403. Nothing downloaded or approved. Recheck each license and source on recovery. Compare edited variants to the current files, get explicit director picks and approval of the hashed revision, then route credits and import changes to the leads. Leave all other sounds unchanged.

## Freesound API v2

Use [api.py](api.py) for every Freesound API call under director decision ffb1480418e64db99abc64911110a709. Run these commands from the workspace root.

| Purpose | Command |
| --- | --- |
| Check access before sourcing | `python -B P02/Reports/Sound-Audit/api.py --check` |
| Search by keyword | `python -B P02/Reports/Sound-Audit/api.py --search "metal locker"` |
| Look up all shortlisted IDs | `python -B P02/Reports/Sound-Audit/api.py --batch` |

The script caches metadata for 24 hours and spaces network calls at least three seconds apart across local processes. In any rolling 24-hour window, it allows up to 1,800 calls total. Of those, at most 450 may be restricted calls, including original sound downloads. External clients are untracked. See [Freesound’s throttling documentation](https://freesound.org/docs/api/overview.html#throttling) for service limits.

**After HTTP 403 or 429, stop all Freesound API calls for 24 hours.** Wait the full interval before retrying, including with `--check`.

Local account-bound Windows DPAPI storage passed round-trip and git-ignore checks. Never publish the private credential file or original desk answer.

On December 22, the authenticated metal hatch search returned HTTP 200 and 15 results. Automatic accounting starts with the new limiter. Keep the ignored requests.sqlite files local and intact. Use --check only for live diagnostics. It bypasses cached results and respects all limits. Run `python -B P02/Reports/Sound-Audit/test_limits.py` for offline checks.

Director decision d43392f8ed9746fb90a4437c41852ae3 defers downloads and listening to follow-up. Earlier tests with header and query token authentication returned empty 403 responses on minimal search, individual sound and full batch requests. Those tests could not confirm key acceptance. This review does not release game audio.

No shared files or Unreal changes. The lead owns shared handoffs, credit registration and coordination with the Step 07 session. Fable owns integration after approval.
