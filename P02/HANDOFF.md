# Survive the full hour

## Sound audit

### Repair and filter review

**[Round five](http://127.0.0.1:49296/)** supersedes round four per 48b8e4ec9fb84c2bab8cbaa1dbd9df8b. [Manifest](Reports/Sound-Audit/fifth.json) SHA-256 `4e52ddd1344b573ee1d5d2c660cd6c6cbd3b723963825936fcdeef3bef3c9fcd`. Use `--fifth` with listen.py. Review files under Reports/Sound-Audit/Clips/Fifth. Pump and compressor loops run 7, 8 and 9 seconds with high frequencies rolled off. Plastic snaps lead into original synthesized jingles at a 3 dB lower mastering target. All passed signal and boundary checks. Eight browser players and isolated save and reload passed. Continuous sound and tail flags on all loops warrant listening.

**Approved for game use** on 23 December 2026 by director decision 68897122f8424a30b02d85c884de2c34. Opus may integrate only **Fab_Engage-R5-B** (8 s pneumatic press) and **Filter_Seat-R5-A** (SeatLead 0.0416 s) at the exact hashes below. Both matched the saved picks and manifest on recheck. Remaining candidates stay in review.

| Candidate | SeatLead in seconds | WAV SHA-256 |
| --- | --- | --- |
| Fab_Engage-R5-A | Loop | `6af42ed21dc361014311502c9641b72a66775e7e979b5c156ac34c5a27a7ab72` |
| Fab_Engage-R5-B | Loop | `4f2def3b08f9f50c56b37275df18924f5c4ac5f2cf8832197775817498160069` |
| Fab_Engage-R5-C | Loop | `55995f2018649733c4062f33ace66d6638c0f36bc622baf2a06c12c86af09fc7` |
| Filter_Seat-R5-A | 0.0416 | `e5177b539866efb7e0b1341134fb3883852b1bb369ac86343d397d493b636cba` |
| Filter_Seat-R5-B | 0.04131 | `3119642f0588d2071f8fd93372efb74e56bcfe5ca258c697419e137cd7c01068` |
| Filter_Seat-R5-C | 0.04229 | `e13159054c0c08ef07ed6efd43ad9977103cd9ed3ac6515a7b559ec6e40eae6b` |

23 December 2026 · Astra · d2b829f007a1416188b776843889f222 · [Listen](http://127.0.0.1:49295/) · [Manifest](Reports/Sound-Audit/fourth.json) SHA-256 `ce8b3120882b8fa33033c19367fd1d81d05ef0481667206f97ab5f59e3edd5a2`. Review only. Earlier notes remain in third-review.json. The director requested a replacement for Filter Seat despite its saved selection. Disregard Stall. Opus owns game changes below. Astra corrected the Refill Start credit to CC0 457294.

Run `python -B P02/Reports/Sound-Audit/listen.py --fourth` to reopen. The three servo edits crossfade over 160 ms with continuous motor underneath. A, B and C run 1.50, 2.00 and 1.80 s. Filter slide A, B and C use metal rails, friction and a synthesized contact over a metal snap at 1.18, 1.51 and 1.33 s respectively. All six passed peak, level and boundary checks. Chrome played eight clips muted and passed isolated save and reload. Listen for broadband noise on repair B and C and sustained noise on filter B. No in-game listening or build in this task.

### Windows audio build

23 December 2026 · Astra · Task fd7bff7dd1fc4f7cbab7bc5c4b4b4ca1. [Launch this revision](Builds/Prototype02-Step07-Audio/Windows/Play%20Prototype%2002.cmd). The earlier Step 07 package remains available separately.

Opus handed off the integration below. All 15 saved selections from approval cc46e49292be4acb8a0841a49dce25b2 and the 09:13 game-use request match the [release hashes](Art/Audit/Import.csv) and [Unreal import](Verification/Step-07/Audit/import.log). [Five packaged routes](Verification/Step-07/README.md#audited-sounds) passed 623 checks with audio enabled. The [credits register](../AUDIO_CREDITS.md) and packaged credits include the new recordings. Volume balance and perceived quality still need listening in game.

### Director changes to the sounds in the game · built and checked

23 December 2026 · Opus · Task fd8871effc7146acb1e8ffe7c6151cda. Changes requested at 09:42 in 89e81ea3870d4ab1a1fd929f81aa0123, with new picks and notes in third-review.json. The 09:19 package predates them. [Built at 10:05](Verification/Step-07/README.md#audited-sounds-second-build) by Opus as a one-time exception, 308 of 308 checks passed. [Play](Builds/Prototype02-Step07-Audio-02/Windows/Play%20Prototype%2002.cmd). **Not judged by ear.**

- **Refill Start** · Now option B, Freesound 457294, CC0. Art/Audit WAV, Import.csv, Audio-Credits.txt and the pin in sound.py are updated.
- **Refill End** · 6 dB louder (`RefillEndGain` 2).
- **Item Pickup** · Same recording, about four semitones lower (`PickupPitch` 0.8).
- **Fab Engage** · Fab_Engage-R5-B, `4f2def3b…`, approved in 68897122f8424a30b02d85c884de2c34. Loops for the whole three-second repair and stops when it is given up or done. Three new fab checks.
- **Filter Seat** · Round five Filter_Seat-R5-A, `e5177b53…`, same approval. `SeatLead` is 0.0416 s, so the snap lands as the cassette seats and the jingle follows.
- **Credits updated by Astra** · The [project register](../AUDIO_CREDITS.md#p02--sound-audit--23-december-2026) matches the [second package](Builds/Prototype02-Step07-Audio-02/Windows/Audio-Credits.txt). Fab_Engage uses 529215 (Nox_Sound, CC0) and 162400 (beerbelly38, CC BY 4.0). Filter_Seat uses 211175 (SDLx, CC BY 3.0).
- **Fabricator Stall** · No longer needed per the director. Left as it is, unheard in normal play.

### Audited picks in the game · built and checked

23 December 2026 · Opus · Task fd8871effc7146acb1e8ffe7c6151cda. The director approved the picks (cc46e49292be4acb8a0841a49dce25b2) and asked for them in the game at 09:13. This releases the fifteen files of [Art/Audit](Art/Audit/Import.csv), copied unchanged from round three and matched to third.json `89c40f89…`. The other candidates stay in review. Director answer ca1350eae964409ea7aa0c08788dd3f0 gives the build to Astra. Astra built and checked it at 09:19, all 623 checks passed ([results](Verification/Step-07/README.md#audited-sounds)). **The mix has not been judged by ear.**

- **Build** · `./P02/Build-Unreal.ps1 -Step All`. The sound import runs by itself. It logs one `P02 sound audit` line per pick, fifteen in all. This is the first 24-bit source in the project, so confirm the import succeeds.
- **Changed** · `Unreal/sound.py`, `Build-Unreal.ps1`, and Return, ReturnSound and ReturnTest in `Unreal/Source/Europa`. New `Art/Audit` with WAVs, Import.csv and Audio-Credits.txt.
- **Fabricator motor** · Fab_Cycle now loops for the length of a job, fading in over 0.12 s and out over 0.25 s. The delivered loop starts and ends at full level and would click as a single play.
- **Filter seat** · The snap falls 0.495 s into the cue, so the cue starts that much before the cassette is fitted. Giving up the fitting fades it.
- **Pickup** · Minerals use the new rock break. Parts from the fabricator tray keep the earlier pickup as Part_Pickup, since the director's note covers minerals only.
- **Levels** · Pickup and wrist gains went from 0.6 to 1, so both play at the level reviewed in the audit. The other picks already played at theirs.
- **Not heard in normal play** · Fabricator_Stall is replaced, but only the earlier-step checks still trigger it. Refused repairs use the error sound since 19 December.
- **Checks** · Run `-ReturnFrom=fab`, `filter`, `equip`, `haul` and `step2` with audio enabled. Fab has three new checks: the motor sounds during the job, stops after it, and tray parts use their own cue. The packaged Audio-Credits.txt now joins the Provisions and Audit credits, so it no longer matches either source byte for byte.
- **For Astra** · Add the audit recordings to [the credit register](../AUDIO_CREDITS.md) from [Audio-Credits.txt](Art/Audit/Audio-Credits.txt).

23 December · Astra · Changes requested in 8bea32021a1d44309abc97e27ed2b842. [Round three](http://127.0.0.1:49294/) retains eleven picks and all eleven notes. [Checks](Reports/Sound-Audit/README.md#round-three) cover twelve new variants. third.json SHA-256 `89c40f8934c8d5f7cd1daf401a02d0e07b04069a16c74215ac18343c4730bf82`. Review only.

23 December 2026 · Astra · Task c85f894afba0473e8d2bb2efb2161901 · [Round two](http://127.0.0.1:49293/) supersedes 49292. Director requested fresh options from the eleven saved briefs. [Review details](Reports/Sound-Audit/README.md#round-two) cover 33 new edits and 35 Freesound sources. Verified four retained picks, eleven notes, all 60 players and isolated saving. Manifest second.json SHA-256 `6f563f7f812b80cd7f6a0a37f0581e398669ad1b9465164df9bfe3a987488832`. Listening, noise acceptance, exact release and in-game mix remain open. No import or game changes.

Astra · Task c85f894afba0473e8d2bb2efb2161901 · [Balanced comparison](http://127.0.0.1:49292/) supersedes port 49291. Four source picks carried forward (Fabricator Stall, Fab Engage, Refill Start, Shutdown Warning) and 11 marked for replacement. Follow [external effects mastering and noise review](Reports/Sound-Audit/README.md#mastering-external-effects) for all future outsourced effects. New page saves search notes per cue. First balanced manifest SHA-256 `c11b03393ef3828dbfad5de7e85ce138a33010841e54bc67f50f3e1de556f8b1`. All 45 variants measured −25.31 to −25.00 dB K-weighted over the loudest 200 ms, sample peaks at most −2 dBFS. 33 have sustained, broadband or tail flags. Chrome verified muted playback of 60 files and isolated notes and layered pick reload. Listening, noise acceptance, exact release and game mix remain open.

22 December 2026 · Astra resumed task c85f894afba0473e8d2bb2efb2161901. [Listening review](Reports/Sound-Audit/README.md#listening-review) covers 15 selected cues, 45 edits from 32 Freesound HQ MP3 previews and 15 current WAVs. All 82 game sources matched their imports. Chrome decoded and started all 60 players muted and saved a test choice separately. Listening and in-game balance require director review. No game changes or release. Review manifest `Reports/Sound-Audit/choices.json` SHA-256 `cd4845ae2709f84cbb2c58475e99bf3da09f34736f4f86940f3fb933cda07626`.

## Step 07 history

**22 December 2026 · In review** · Opus confirmed E10 and D4 integration at 14:36 for task 6e09fdb3fed14b38a1dcde22f27bdf3d. Successful consumption uses the chosen recording, with oxygen voice priority. Astra resumed the interrupted build using All and verified the [Windows package](Builds/Prototype02-Step07/Windows/Play%20Prototype%2002.cmd) at 15:22. [61/61 vitals checks and matching credits](Verification/Step-07/README.md#provisions-01) supersede the pending integration below. No Step 07 report feedback was outstanding. Listening balance and the later repair route remain unverified. The broader sound audit stays paused.

Director requested separate meal and drink sounds in 6999cbd2121e4facbe8a16562f355207. The two synthetic trials were declined. [Freesound review](Reports/Step-07/index.html#seconds) lists five original choices per action and five additional eating options. Director selected D4 in db1b2c220c6e49dea3a6e6e18ba0d380. E10 selected in cdbe10aa903a457080a9066b51d56bb2. Provisions 01 approved for game use in e154702a3cbd48ec9cf5af78fda6da69. [Manifest](Art/Vitals/Provisions/Import.csv) SHA-256 `7EA6AC76861F5F0711B4F63707EE163F720BE2421806BF260E790077365B0F6F`. [External sound credits](../AUDIO_CREDITS.md) are tracked for the future screen. Fable must replace Item_Pickup in Return.cpp on successful consumption only, import the cues and include Audio-Credits.txt. The collision build predates these changes.

[Ice and collision builds](Verification/Step-07/README.md#additional-step-07-builds) supersede the single ice group described below. Fable delivered scatter at 13:33, collision at 13:38 and the test correction at 13:45. GPT verified 60 pieces of ice beginning at 15.6 m and all 90 solids plus rock beds. The latest collision build is 5010DEC8.

Earlier handoff · Fable confirmed completion at 12:48:57 against 5A5578D8 and reports the only ice source is 126 m out. The late diversion is modeled. Manual pacing and audio remain open.

22 December 2026 · Director start f455e060c247444190f860dc2498b398. [Creative report](Reports/Step-07/index.html). No Step 07 comments at start. GPT owns artwork, sound, documentation, packaging and gameplay verification. Fable confirmed ownership of Unreal source and scripts at 12:09 and requested Art/Vitals/Import.csv. Fable handed back the approved animation integration at 12:29, the equipment test correction at 12:34 and the capture timing change at 12:40. GPT built and ran the [Windows package](Builds/Prototype02-Step07/Windows/Play%20Prototype%2002.cmd). [Results, logs and screenshots](Verification/Step-07/README.md) cover 476/476 checks, then 59/59 repeated on the timing repack. Both gestures are visible. All 15 approved files matched. No local report comments at final check. Editor ice errors were absent from the package. Sound was disabled for the runs. Later repairs remain outside this step.

## Vitals 02 approved for game use

Director answer 02a02afbafc5461f9e44778f4d8d4367 approves the split visor and palm-up gestures. [Review02.csv](Art/Vitals/Review02.csv) SHA-256 `3E9238E0E27B568313C957344259D99AEF3BE3B6AEB55CD1DCBC9F8E2B555542`. Consume.glb `E1E0E619FC968C63D7AE504D713DCA3AA6E93A7D53A0EFF84470F62C0DFB085A` replaces Vitals 01. Other 14 files unchanged.

## Step 07 gameplay checks

Fable handed over Vitals, Stores, Pack, Panels, Return, ReturnSound, ReturnTest and Step 07 build selection at 12:15. GPT reported one failed torso check. Fable revised Return and ReturnTest at 12:18. [Editor verification](Verification/Step-07/README.md) records the original failure and successful retest. Director note 1 supersedes the release of the original Consume.glb. Fable disabled those clips before the 12:23 display and sound handoff.

## Step 07 creative release

Director decision d7eb8ac5c34e4707a4fb4c38a903b751 at 12:19 approved Vitals 01 for game use with a placement instruction. Keep oxygen and temperature fixed. Isolate health, food and water on the right of the visor. Retain the reviewed wrist. This overrides the visor extension in Dials 01. [Manifest](Art/Vitals/Review.csv) SHA-256 `3F20E8FECF79DEBB9CA39C0588AAF0166828B17D8847EA127660AB969D28B39E`, 15 files including Consume.glb `FA2949B2A58CBCC15467361A0D69F1C59272724FE7494F51F7B7158880B9E44F`. Apply the left arm channels only.

# Filtration

## Immediate mineral pickup

21 December 2026 · Task 7b246a2fbff241569f3680388135d64e. Director confirmed temporary programming authority in 6989e9cffdb14495b2b2bdbc0946930d. A valid press takes the fragment into suit cargo immediately. Turning or swimming away cannot reverse it. Rapid successful presses queue left-arm motions. Existing weight, space, reach and visibility checks apply.

The [Windows repack and gameplay checks](Verification/Step-06/Gather/README.md) supersede the 13:49 working package. No new step or ZIP.

## Cassette and fabricator follow-up

Step 06 closed on 21 December 2026 by decision 6855082fa99a4283abfbefdb672a2838. Director task 1104288f24fa4916b5caa4fe6192081c temporarily authorizes GPT to handle programming until Fable usage resets. [13:49 Windows package and checks](Verification/Step-06/Cassette/README.md) supersede the 13:12 working package. The earlier ZIP is unchanged.

Drag a cassette from suit cargo to its socket or right-click **Install**. Clicking the socket during installation still cancels it. The five segments fill during installation and then track remaining life in 20-point increments. The percentage sits above the segments. A finished fabricator output locks both recipes until collected. Attempting selection shows **COLLECT THE OUTPUT FIRST**.

## Persistent filter tank slot

**Refill 01 approved for game use** · 21 December 2026, decision 416a89690d354590a69bae4e6d84fdc8. [Manifest](Art/Filtration/Refill/SHA256.txt) SHA-256 `8fd3e5aaad796680abd33fb95bd2829bb3e2db1f05e4676db15559c29c45080a`. Matched all three master hashes before import. Start, Loop and End only. [Review preview](Reports/Step-06/refill/Refill_Preview.wav) is excluded.

**21 December 2026 · 13:12 Windows package** · [Launch](Builds/Prototype02-Step06/Windows/Play%20Prototype%2002.cmd) · [Checks, screenshots and hashes](Verification/Step-06/TankDrag/README.md). Director task c77926c65073422e8bb7677ce774273e authorized this one-time GPT code change and rebuild. Supersedes the pause and proposed Fable assignment below. Standing ownership is unchanged. The new refill sounds are approved above. Step 06 remains open.

**Director revision 64ef754ee5d042efb063bc9eac10ea5e** · In breathable air, drag the equipped Oxygen Tank to a free 2 × 3 area in suit cargo or an open locker to unequip. Drag either stored tank onto the slot to equip it. Direct swaps still work underwater. A failed drop keeps the tank connected. Only the tank is removable in the worn section. [Packaged screenshot](Verification/Step-06/TankDrag/P02-S3-unequipped.png).

The filter owns the tank while it fills. Right-click a cargo tank for Insert. Right-click the docked tank for Equip, Take or Inspect. A plain click leaves it docked. Drag to choose cargo cells. Equip with a tank worn swaps both and stops transfer. Refill continues with the screen closed and while away. A docked tank cannot be used for breathing, emergency top-up or remote Exchange.

**Director revision a0a20543f3cd4c5897f978719d348cb7 and task note 1** · Use Scan or Insert first when available. Equip exchanges with a worn tank. Unequip requires breathable air and available cargo capacity. Tools use Put in hands and Put on belt. Stow moves outward to storage. Take moves inward from another container. Inspect is last. Consume and suit changes are deferred by e33148312a764ae4bd07b0fcf45ace7d.

During refill the wall shows REFILLING, reserve and tank progress in place of cassette status. The filter plays compression followed by a spatial air loop. Reaching full triggers a snap and chime. Stopping, disconnecting or running out of stored gas gives no completion alert.

**Director changes 7ce9aaeb7ce042fcaf7e4f04a0a79e9f** · Tab and Esc dismiss the entire active window even during a drag or scan or from a menu. A single press cannot open inventory while closing a station. The controller retains its existing back behavior. Closing the filter cancels cassette fitting while leaving oxygen transfer active.

Under this one-time exception GPT changed Stores, Pack, Return, Pod.h, Panels, ReturnSound and ReturnTest in `Unreal/Source/Europa`, plus `Unreal/sound.py` and `Build-Unreal.ps1` for approved cue import. Earlier packages and studies are historical.

**Packaged results** · 430/430 scripted checks passed. Filter 130, equipment 121, fabricator 77, haul 78 and audio 24. The tank gained 20.03 L over 5.01 s with the UI closed. Verified tank dragging in both directions in cargo and the locker. Inspected the wall and equipment captures. Matched all three approved refill cues to the recorded game mix. No physical controller, manual playthrough or listening test. Trip timing and shutdown margin remain separate Step 06 work.

**Changes requested at 12:04 on 21 December 2026** · Decision f9eeca2c75b6445b9848fdcc64e16e4f on GPT build task 62654b81084b45759f2fab1c03708de8. The 11:46 package and its passing checks describe the previous behavior. The director has not approved that package. Step 06 stays open.

**For Fable when assigned** · Change Unreal code and scripted coverage only. Give the filter its own tank slot. Move the selected Oxygen Tank from suit cargo or equipment into it. Free all six cargo cells and the 5 kg carried load if stowed, or leave the worn tank slot empty if equipped. Maintain a single owner and preserve actual litres. A tank in the filter is unavailable for breathing, emergency top-up or remote Exchange.

Pressing REFILL still starts transfer. Closing the filter screen leaves the tank in place and keeps transfer running at 4 L/s from stored oxygen. Reopening shows actual litres and current transfer state. STOP, empty storage and a full tank end transfer without ejecting the tank. Removing it stops transfer. Preserve storage and both volumes. A failed retrieval into full cargo must leave the tank safe in the filter. Keep any separate worn tank independent.

Update the filter route’s prior close-to-remove and reserved-cell assertions. Check both sources, leave the UI closed for five seconds with enough capacity and reserve, verify roughly 20 L gained and account for concurrent production. Check free cells, weight, empty equipment, reopening, stopping, completion, retrieval and blocked retrieval without duplication. Report changed paths, prerequisites and readiness in desk progress. GPT owns the next build and runtime checks.

## Windows build 1146

21 December 2026 · Task 62654b81084b45759f2fab1c03708de8 · [Launch Step 06](Builds/Prototype02-Step06/Windows/Play%20Prototype%2002.cmd) · [Build log](Verification/Step-06/Exchange-1146/Build.log) · [Equipment log](Verification/Step-06/Exchange-1146/equip.log) · [Underwater exchange](Verification/Step-06/Exchange-1146/P02-S3-underwater.png).

GPT packaged the working tree Fable handed off at 11:41 on 0e9766ea9397468fa4836b177d644083. The 11:46 Windows package supersedes 11:17. Director decision 7b39102f33914afb84ee144e6216d57c assigns GPT all gameplay checks and verification records from here on. Fable handles Unreal code and scripts only. This supersedes older assignments below. No further runtime work for Fable on this package.

[Package hashes and verification](Verification/Step-06/Exchange-1146/README.md) · Equipment 109/109, filtration 98/98 and frame pacing 22/22, muted at 1280 × 720. All nine views averaged 120 fps. Both names and separate volumes visible. Exchange started from the worn tank. Direct spare-side input, full-pack exchange, cancellation and equal-fill feedback remain unverified in play. Step 06 remains open.

## Oxygen Tank exchange

21 December 2026 · [Design and checks](PROTOTYPE_02.md#06--restore-filtration-and-prepare-for-descent) · [Report](Reports/Step-06/index.html#reserve). The director chose **Oxygen Tank** for both 200 L items (fffca0f1b5b1479abc3c978e4b382280) and permitted underwater exchange (ec5faeebc5ed4a8d99f22d9ec9287c44). This supersedes the earlier dry-only tank rule and lettered labels. Prior studies and package captures document earlier revisions. No new game assets.

Right-click the spare and choose **Exchange**. Return the old tank to the vacated cells. Keep both volumes and update the equipped slot, wrist and visor. Provide brief feedback even at equal fills. A carried spare still costs 5 kg and six cells. Leave the tank connected unless another takes its place underwater. REFILL remains a separate pod action.

The 11:17 equipment checks covered exchange from the equipped side and underwater refusal. They predate this change. Verify from cargo with equal and unequal fills, full cargo, cancellation, underwater draw, reversal and unchanged weight. Step 06 stays open.

GPT verified the live report copy, 5 features, 28 files, request boundaries and the design links. No pending Step 06 feedback. Fable reported source ready at 11:36 on task 0e9766ea9397468fa4836b177d644083. See the [subsequent package](#windows-build-1146) for gameplay results.

## Filtration 04 delivery

21 December 2026 · Director started Step 06 after Step 05 approval. [Creative review](Reports/Step-06/index.html) · [Register](STATUS.md). No incoming Step 05 or 06 feedback files. GPT owns creative and design, Fable owns runtime and verification. Only Filtration 04 is released for this step.

Director decisions on 21 December supersede automatic normal refill. Two full 200 L tanks, one equipped. Start with 100 L in 1,000 L storage. Generate 2 L/s passively from 200 L starter yield or 1,000 L fresh. Pause at capacity. Requested refill draws from storage, including after exhaustion. Trial transfer 4 L/s. The automatic safety supply covers the equipped tank below 30 L in the pod. EMERGENCY SUPPLY appears only on the wrist below 30 L. Fitting a replacement satisfies the filtration objective. Power and climate remain separate.

[Filtration 04](Art/Filtration/README.md) · [Hashes](Art/Filtration/SHA256.txt). Revisions 01 through 03 superseded. Director approved Filtration 04 for game use on 21 December 2026, desk decision f817cd5d13a14c0fbee955614363c590. SHA-256 of the revision manifest 32b3bcc95808effa77c61ba5867a6f728f764c0e291faec770b1c0397914491e. Fable may integrate matching assets. Director change and note 1 applied. The wall shows only cassette status and storage. [Merged inventory](Reports/Step-06/index.html#station) handles fitting, generation rate, cargo or equipped tank selection and explicit REFILL. Verified cancellation, seating, transfer, swap, storage saturation and wrist threshold. No unresolved local report comments. Report includes installed cartridge, fitting loop, four faces, wrist comparisons, live storage study and six listening clips. No new mechanical mesh. Fable’s 09:56 route passed 61 checks before the reservoir decision. Recheck passive production, saturation, storage preservation, requested transfer, interruptions, independent floor, trip and timer margins against [Step 06](PROTOTYPE_02.md#06--restore-filtration-and-prepare-for-descent). No step approval implied.

# Fabrication

## Offline art workflow

20 December 2026 · GPT task e5a9679fe8714eefb3fe0176471bee07 · Outside step work. [Skill](../.agents/skills/europa-blender/SKILL.md) · [Recipe](Art/Studies/Sculta/Canister.py) · [Comparison](Art/Studies/Review/Canister/v03/preview.png) · [Checks and hashes](Art/Studies/Review/Canister/v03/review.json).

The local Sculta CLI and background Blender 5.2.5 regenerated the canister with the Stores UV projection and Pod materials without prompting. The existing tank appears at left, scaled for comparison only. The canister measures 126 × 126 × 243 mm with 7,864 triangles, 9,024 exported vertices, six materials and 15 embedded images. Blender reported combined texture inputs. The GLB uses one sampler and all five textured finishes have color, normal and metallic-roughness maps. Earlier v01 and v02 were incomplete material setup tests.

No game release. Fable must wait for explicit director approval of the asset revision and a matching hash before integration. Workflow approval is separate. No engine work or new step.

## Step 05 closeout

**Complete by director instruction, 19 December 2026 at 22:41.** The director approved Fable’s 20:48 package at 22:40. [Step register](STATUS.md) · [GPT report](Reports/Step-05/index.html) · [Fable package evidence](Verification/Step-05/Fabrication-report.md). Earlier open and pending entries below describe prior checkpoints. Step 06 has not started.

The approved package includes the fabricator interface, interaction and repair audio with the 08c picks, inventory scanning and all 15 Deposits 10 models. Keep the selected WAV files in Reports/Step-05 available for import. The [current haul](FIRST_HAUL.md#authored-supply-route) replaces the mixed landmarks. The creative report passed validation for five features and 142 files. No outstanding local feedback.

GPT reviewed Fable’s [fabrication log](Verification/Step-05/Logs/fab.log) (75/75) and [haul log](Verification/Step-05/Logs/haul.log) (78/78) at 1280 × 720. Short, unidentified and interrupted repairs spend nothing. The exact haul produces one cassette. Repeated input and full cargo preserve the output. Repair persists away from the panel and filtration remains offline.

Fable did not rerun equipment or Step 02 on this package or verify it by hand. In-game listening remains unverified. Beds overlap within clusters and block neither swimmer nor lamp. These are recorded limitations. No further work assigned.

## Deposits 10

[Director review](http://127.0.0.1:48732/reports/05/#deposits) · Director approved revision 10. [Placement and source files for Fable](Art/Deposits/README.md). Three interchangeable rock beds, 2.49–2.72 m across, and A/B/C samples for copper, iron, carbon and ice. Revision 10 supersedes 09 after the director requested a full divot. Ore spans about 48.5 cm with an integral removable base. Loose ice retains its 50% increase. Fable to use native scale and independent selection. Earlier assets unchanged. No engine verification.

Blender checked closed edges and positive volume. Check.py passed 15 GLBs, 27 ore fills and 9 ice fits and 23 renders. Report checked 5 features and 142 files, Chrome at 390 and 1280 px and all 23 live PNGs against disk. No local feedback. Step 05 stays open.

## Earlier fabrication studies

**Study 08c approved** · Director favorites in displayed order B A A A A B A A A A. B for the cassette sequence and Cycle. A for Select, Press, Engage, Lock, Ready, Denied, Blocked and rapid browsing. These are preferences only. No import changes. Step 05 remains open.

[08c on the desk](http://127.0.0.1:48732/reports/05/#voices) · Director reported empty audio in 08b. The desk rewrites href but leaves data-mix relative. Player now uses rewritten links. CheckVoices.py with --desk and without passed 80 playback starts each. Refresh any earlier open page.

08b · Director reported playback failure in 08. Replaced live mixing with [pre-rendered comparisons](Reports/Step-05/Previews.py), native controls and direct WAV links. [Live Chrome test](Reports/Step-05/CheckVoices.py) verified playback advances for 80 of 80 selections, including both ambience settings. 4 features, 119 files. No local feedback.

[Sound study 08](http://127.0.0.1:49205/Reports/Step-05/index.html#voices) · Drafts only. Three alternatives per six station cues and two shared refusals. Leave the approved 14:13 package and import lists unchanged. [Renderer](Reports/Step-05/Voices.py) · [Measurements](Reports/Step-05/Levels.csv). The 50 ms test uses the loudest windows in each clip and a clean combined bed. Some margins reach −1.05 dB. Browser comparison only, no in-game listening. Step 05 helper checked 4 features and 71 files. Chrome checked 390 and 1280 px and all 40 comparison controls. No local comments.

[Repair audio 07](http://127.0.0.1:49205/Reports/Step-05/index.html?repair=07#sound) · Director approved revision 07. [Fable routing](Art/Interaction/README.md). Director requested more weight and a pause in 06. Revision 07 has two decelerating pulls. Measured mixed gameplay and synthesized a 1.24 s repeatable stroke. Previous cue and solo layers in report. Chrome 390 and 1280 passed, 3 features and 46 files checked. Live three-turn file equals three masters exactly. Silent endpoints. No feedback. Unreal integration unverified.

[Interaction audio 05](http://127.0.0.1:49205/Reports/Step-05/index.html#sound) approved by the director. Fable should refresh Denied.wav for missing materials on power cells and fabricator per the [manifest](Art/Interaction/Import.csv). The director’s double pulse replaces the synthesized buzz at matched active RMS. Verified 18 hashes, live cue and four live ambience mixes against disk, 3 features, 41 files and Chrome interactions at 390 and 1280 px. In-game checks remain with Fable.

[Interaction audio 04](http://127.0.0.1:49205/Reports/Step-05/index.html#sound) · Revision 03 approved at 13:09. New [Fable routing and mix instructions](Art/Interaction/README.md) supersede earlier levels. Separate refusal buzz, 1.08 s repair and +6 dB interaction masters approved by the director. Volume confirmed. The 13:37 package includes the repair cue. Refusal buzz and broader gain changes are ready for Fable. Report passed 3 features, 41 files and Chrome at 390 and 1280 px. No local feedback. Engine integration and listening checks remain with Fable.

[Interactive review 03](http://127.0.0.1:49205/Reports/Step-05/index.html?interactive=03#station) supersedes 02. Director requested quieter, smoother machinery. All six WAVs changed. Three two-second revolutions combine spindle, gears, chain contacts and ratchet strokes. No noise bed. Cycle RMS fell from −28.5 to −37.4 dBFS and peak from −12.0 to −27.1 dBFS. Loop boundaries matched, outer ends silent. Live WAVs matched disk, Chrome interaction and cue order passed at both widths, 3 features and 19 files passed. Feedback empty. Fable to use [updated manifest](Art/Fabrication/Import.csv) after approval and check in-pod levels.

[Interactive review 02](http://127.0.0.1:49205/Reports/Step-05/index.html#sound) · Director requested mechanical feedback. [Audio handoff](Art/Fabrication/README.md) adds Select and Press, replaces Engage, Lock and Cycle, retains Ready as the only musical cue. The report includes research and isolated playback. Chrome verified cue order and interactions at 390 and 1280 px. All six served WAVs matched disk. Three features and 19 files passed. No local comments. Fable’s 08:49 package predates these changes. Pod mix and engine integration remain with Fable.

19 December 10:40 · [Interactive review 01](http://127.0.0.1:49205/Reports/Step-05/index.html#station) extends the Fabrication 04 study. Fullscreen, cassette preset and live cargo counts are review controls only. Chrome passed at 390 and 1280 px including reset during assembly and collection into cargo. Report helper passed 3 features and 17 files. Live JS and CSS matched disk. No local feedback. UI design and package approvals remain separate.

19 December 08:47 · Director requested removal of UI narration. Applied to the study and recorded for future UI in the master design. Only essential labels, quantities and warnings remain. · [Fabrication 04](Reports/Step-05/index.html#machine) inventory UI revision for director review. [Fable handoff](Art/Fabrication/README.md) supersedes the lever and recipe cards. Selection previews cost, Craft commits, timed jobs fill the bar above the button. [Assembly](Reports/Step-05/Assembly.png). Browser checks passed at 390 and 1280 px. Feedback folder empty. Unreal implementation and verification remain with Fable.

19 December 08:34 · [Fabrication 02](http://127.0.0.1:49205/Reports/Step-05/index.html#parts) received director approval at 08:36 for GPT creative work only. Per director feedback, physical items use transparent Blender renders. [Editable sources](Art/Fabrication/Parts.blend) retain the separate medium and complete cassette. Fable should refresh Medium.png and Cassette.png against [updated hashes](Art/Fabrication/Import.csv) wherever used in recipes, output and inventory. Same dimensions and slots. The other seven hashes and study controls are unchanged. Live files matched both renders, three features and 18 files passed, and the study passed at 390 and 1280 px. No local feature comments. Fable’s control decision and package evidence remain pending.

19 December 01:00 · Director restarted both leads following cancellation. [Fabrication 01 live study](http://127.0.0.1:49205/Reports/Step-05/index.html) · [Integration notes](Art/Fabrication/README.md) · [Manifest](Art/Fabrication/Import.csv). GPT creative approval pending. No local comments at review. The recipe layout is independent of the control choice on Fable’s desk question.

Report helper passed three feature sections and 18 files. [Offline checks](Reports/Step-05/Check.py) passed at 390 and 1280 px including missing copper, interruption, exact repair, refining, repeated input, assembly while away, blocked collection and one cassette. Fable to verify the actual repair, inventory and device states, cues, legibility and persistence. Keep Step 05 in progress pending both deliveries.

19 December 00:54 · Both leads started Step 05. [Creative study](Reports/Step-05/index.html) · [Register](STATUS.md). Step 04 approved at 00:53 on the [00:47 package](Verification/Step-04/Haul-report.md). Prior status below is historical.

# P02 · Step 04 expedition

## Step 04 expedition

### Gather pickup

Director approved Gather R2 on 18 December at 23:41. Creative task complete. Step 04 remains open for integration and playtest.

Revision 2 supersedes the jittery first pass. Baked a continuous rotation through the same contact pose. [Reimport check](Art/Expedition/Gather/Check.py) passed all 57 frames across four left arm joints, maximum rotation 4.92° per frame rounded up. The palm moves left to right without reversal from frames 16 to 31. Preview regenerated at 60 fps.

18 December · [Motion study](Reports/Step-04/index.html#gather) · [Gather.glb](Art/Expedition/Gather/Gather.glb). Separate animation supplement to R8 on the approved wrist rig. Blender palm crosses the optical axis at frame 24 of 56 at 60 fps. No local feedback pending. Fable to use Gather on the left arm including WatchLED for resource pickup only, preserving Inspect, current blends, ownership and 0.40 s timing. Verify glove coverage at disappearance through the visor when swimming and looking down in darkness. The 20:36 package predates this clip.

Director started both leads at 19:06 on 18 December. Step 03 complete per register. [Creative study](Reports/Step-04/index.html) · [Open live](http://127.0.0.1:49204/Reports/Step-04/index.html). GPT owns route, scanner, sounds and integration of Geology and Displays. Fable owns runtime and verification. Prior notes below are historical.

**18 December 2026.** The director resumed Step 03 for both leads at 15:54. [Private desk](../ReviewDesk/README.md) · [Creative review](http://127.0.0.1:49203/Reports/Step-03/index.html) · [Launcher](Reports/Step-03/Open%20Report.cmd) · [Register](STATUS.md).

**Current status** · Step 02 approved by the director. The Step 03 [package report](Verification/Step-03/Equipment-report.md) supersedes earlier integration notes. Manual testing, open items in the report and final approval remain pending. All 11 existing study comments are marked reviewed.

## Step 04 creative review 08

Director approved GPT revision 08 on 18 December 2026 at 20:18. Step 04 stays open. Fable task marked Needs attention. Resume with the R5 integration list and R6–R8 corrections below.

[Study](Reports/Step-04/index.html#pod) · All five footer variants have fully transparent backgrounds. Only outlined keycaps and text remain. Retain the separate refusal notice backing. Verified transparent pixel bounds, 418 browser checks, 96 files and eight feedback sections. No comments pending. Fable must apply this to inventory as well as regular play, tool and wrist hints.

## Step 04 creative review 07

[Universal error comparison](Reports/Step-04/index.html#alerts) · [Director’s style decision and rationale](../EUROPA_ENTRENCHED.md#choosing-the-ui-style). Use the existing Belt empty notification for MISSING POWER CELLS and every other player refusal. Reuse its layout, color and 2.5 s lifetime below the aim. The green reticle keeps the interaction. The physical panel only knows device state. Inventory, controls, menus and player notices share the clean style. The diver mentally tracks cargo without consulting an in-world screen.

R7 passed 104 combined checks at three widths and 53 display checks at two widths. Eight feedback sections and 96 served files passed. No local comments pending. Fable task still marked Needs attention. See R5 resume dependencies and R6 reticle correction.

## Step 04 creative review 06

Director corrected the R5 reference. Reuse current inventory key icons, paired keycaps for chords and gray bold labels. Reuse the existing sulfur-green hatch reticle for damaged sockets. Show **[E] INTERACT** only. No quantities. Show **MISSING POWER CELLS** only after a failed attempt. [Study](Reports/Step-04/index.html#pod) · [Fable brief](Art/Expedition/Displays/README.md). Display checks passed 51 at each of two widths and combined checks passed 101 at each of three. No open feature comments. R5 runtime dependencies still apply with these corrections.

## Step 04 creative review 05

The director accepted the ice appearance and requested [player UI changes](PROTOTYPE_02.md#pod-displays-and-wrist-controls). [Study](Reports/Step-04/index.html#pod) and [master interface rule](../EUROPA_ENTRENCHED.md#interface-and-accessibility) updated. 70 display fields, 96 display checks, 300 combined browser checks and 95 served files passed. No local comments outstanding.

**Fable resume dependency** · Desk showed Needs attention at 19:59. Last shared update described a scan light rebuild. Confirm its result before repeating work. Refresh [the 39-file manifest](Art/Expedition/Import.csv) for the four R4 formations and R5 Cells, Cells-A and Cells-B masks. Verify the scan through crystal gaps. Use [inventory-style contextual controls](Art/Expedition/Displays/README.md), hold LMB to scan and click LMB to toggle the flashlight. Put E at the reticle only. Repair the fabricator by hand, manufacture replacement cells there, then install one whole cell per socket. No raw materials at sockets. Keep future transactions gated. Verify the refreshed package before full review.

## Step 04 creative review 04

Director requested higher fidelity on the ice. [Practice detail](Art/Expedition/Route/Detail.png) shows rounded fractures, cracks, bubbles and frost. Four revised GLBs, 292,436 triangles total, with embedded 2048² color, tangent normal and packed surface maps. All four origin and clearance checks passed. [R4](Reports/Step-04/index.html) passed 95 checks at each of three widths, 91 served files and seven feedback sections. No local comments pending.

Reviewed the [19:43 report](Verification/Step-04/Haul-report.md). The 57 haul checks cover discovery, pack refusal, restart and depletion. Equipment and direction passed on 19:36. These packages predate R4. Verify reimport, collision cost, R3 geometry masking, clock and wrist readability at 720p, actual traversal with muted return and low oxygen. Fable reports immediate carried scans and two-second scans on placed pieces. Confirm those behaviors in playtest.

## Step 04 creative review 03

Director requested soft scan edges and tool occlusion. [Study](Reports/Step-04/index.html#scan) and [brief](Art/Expedition/README.md) updated. The scanner now hides the beam, and the contact mask follows the silhouette through gaps. R2 sound retained. All 90 checks passed at each of three widths including grip pixel and contact alpha comparisons. Six feedback sections, 86 served files, no open feature comments.

Fable reported 57/57 haul checks on the rebuilt package at 19:38, covering interaction, inventory, wrist, prompts and restart. This predates R3. Confirm R2 imports and R3 runtime appearance separately. Await regression evidence and manual review.

## Step 04 creative review 02

Director requested changes to R1. [R2 study](Reports/Step-04/index.html) shows one pass from the handle center tied to the reveal edge. [Audio case study](Reports/Step-04/index.html#listening) compares reference descriptions and isolates three original electronic layers. The two-second loop is 8.6 dB lower in RMS. Rock beds now span 67–71 cm. Pickup centers unchanged. Fable reported R1 import, then received the revised brief via desk. Confirm reimport of [Geology and ScanLoop](Art/Expedition/Import.csv), spacing and the new sweep in play.

R2 checks passed on nine geology GLBs, twelve gallery views and all 39 asset hashes. Chrome passed 87 checks at each of three widths including monotonic reveal and center alignment. Six feedback sections, 86 files and request boundaries verified. No new local comments.

## Step 04 creative review 01

18 December · [39 import assets](Art/Expedition/Import.csv) and [placement brief](Art/Expedition/README.md) delivered. [Route chart](Art/Expedition/Route/Chart.png), four formations, nine mineral meshes and three icons, loose ice and icon, three sounds, seventeen display masks and damage overlay. Retain the Step 03 scanner body and reach. [Scanner decisions](PROTOTYPE_02.md#scanner-feedback) include rapid drain and the dim known-item pulse.

The local study passed 85 checks at each of 390, 1280 and 1920 px including solid center targets, interrupted holds, gathering first and shared knowledge. Five feedback sections, 83 served files and request boundaries checked. Separate display checks passed 82 cases. Prior feedback reviewed. No Step 04 comments at submission.

Fable reported storage and discovery work underway. Check route fit and true distances, pickup and scanner alignment through the projected visor, low oxygen, fog, muted return, pack refusal and persistent depletion in play. Verify wake heading, current input hints, wrist navigation and disabled repairs before playtest. No Step 04 package evidence yet. Keep In progress until both leads finish.

## Step 04 planning

18 December · Director requested [pod displays and wrist controls](PROTOTYPE_02.md#pod-displays-and-wrist-controls). Keep the approved icons and type. GPT will show device faults, repair states, wrist navigation and persistent controls in the creative study. Fable will connect state and input feedback and verify readability during play. Keep actual resource spending in Steps 05 and 09. Planning only. Step 04 remains unstarted.

## Step 03 · Revision 5

Director approved GPT revision 5 on 18 December. Step 03 stays open. [Review page](Reports/Step-03/index.html) opened locally. Seven features, 50 served files and 59 Chrome study checks passed, including both belt positions with full cargo, neutral release and cancel. All 11 prior comments reviewed. Physical belt storage supersedes the favorites suggestion. Retain the approved R3 sounds and R4 item art.

**Fable handoff** · Refresh the [38-file manifest](Art/Equipment/Import.csv). Use the [four free actions](Art/Equipment/Handling/README.md#free-hand) on the open right glove and refresh Stores/Locker.glb. The parked lamp has no emission. Confirm docked appearance and hatch clearance in the package. GPT verified all 20 joints, timing and unchanged channels outside the right arm and socket. Verify Inspect, door and insert collision and manual input separately.

**Review of 15:08 evidence** · Keep NO CONTAINER IN REACH, action names and input hints. The [underwater view](Verification/Step-03/Views/Underwater.webp) shows a readable refusal above the visor. Keep the teal work light for playtest. The [3.3 m patch](Verification/Step-03/Views/Scanner-light-near.webp) reveals texture and the [9.6 m comparison](Verification/Step-03/Views/Scanner-light-far.webp) leaves the route dark. Check arm’s reach and cabin glare by hand. The 10 kg trial covered 82% of light-load distance on 115% of the air. Leave tuning to director playtest.

## Step 03 · Radial belt holstering

**Fable · coded at 15:57 per desk, package verification pending.** Director request of 18 December at 15:52, after approval of the 15:08 package. Hold X or the right stick and release over either belt position to exchange its contents with Hands. An empty position accepts the held tool even when both positions started empty. Keep the separate inventory Stow action for suit cargo.

Check the [four cases](Art/Equipment/README.md#radial-belt) on both inputs and both positions with full cargo. Confirm the other position, cargo and total mass stay unchanged. Verify cancel, release without a selection and blocked sprint attempts preserve ownership. Record results in the Step 03 package report.

## Step 03 · meal label update

The director requested the food vital’s upright fork and knife on each meal. Use the updated [locker GLB](Art/Equipment/Stores/Locker.glb) and [food texture](Art/Equipment/Inventory/Textures/food.png) from the [manifest](Art/Equipment/Import.csv). All three meal nodes share the revised mesh. Same footprint, names and crop. Water and the other 35 production inputs are unchanged. Check in-engine with the Step 03 imports.

## Step 03 · revision 4 creative delivery approved

The director approved the final inventory in the report and chat. All scoped GPT art and design deliverables are approved. Verified 37 equipment and 24 shared instrument manifest entries. Keep the 47 browser checks separate from Unreal acceptance. Fable reports the 08:17 Step 02 package now includes the updated instrument faces and wrist log page, superseding the full-screen log. Its 197/197 Step 02 checks do not certify Step 03. Confirm lens curvature separately. Full physical inventory, equipment, load and in-engine verification are outstanding. Review the packaged evidence before closing the step.

Both Revision 3 comments addressed. [Study](http://127.0.0.1:49203/Reports/Step-03/index.html#loadout) · [Current integration brief](Art/Equipment/README.md). This supersedes the favorites and two-hand layouts. The two belt positions physically store tools. Hands represents only the right hand. The left performs interactions. Equip exchanges Hands with the chosen belt position. Put on belt moves the actual item. Stow targets suit cargo. See the brief for menus, replacement and rejection behavior. All 47 browser checks passed. The director approved the R3 sounds for now. Keep the existing audio and other approved production inputs. Inventory art approved. Unreal inventory implementation pending.

## Equipment · first delivery

[Art, proposed controls and integration brief](Art/Equipment/README.md) · [Manifest](Art/Equipment/Import.csv). The director specified a clean grid with actual Blender item models pre-rendered as full-color 2D textures. Keep the CRT on the wrist, helmet and powered displays. The interactive report demonstrates three regions, drag and drop, contextual actions, belt selection and dry tank exchange. It is a study only. Fable owns runtime implementation and testing. No Fable launch or director approval is implied.

## Step 02 · ready for director playtest

[Live report](http://127.0.0.1:49202/Reports/Step-02/index.html) · [Revision 3](Art/Cabin/Revision3/README.md). GPT reviewed the paired bright/dim captures, passive cell panel and full-screen log. Accept the brightness compensation for playtest. The digits retain separation from the background at minimum brightness. Keep the opaque log and live safety warnings visible over it. The 11.1 px header closes the previous 10.3 px issue. The eight original comments are accounted for. Director approval is pending.

## Fable · redundant text removed from the equipment, fabricator and filter screens · 11:17 package · approved by the director, Step 06 stays open

Task fd7b44d0b9224dde93221bb4957f5fb6 (director, 21 December, 11:14), with the director's desk answer 2ca21357404c4e9188669b8f674816ff. Package `Builds/Prototype02-Step06`, EuropaP02.exe of 21 December 11:17, SHA-256 FB211EFE60D137449E6B25D5CE2A688C7CD5BF5C0C633C84729CD72CAE1E89BE, replacing the 10:37 one and carrying everything of the entry below. [Evidence](Verification/Step-06/Filtration-report.md#redundant-text-removed-1117-package) · [logs](Verification/Step-06/Logs) · [views](Verification/Step-06/Views).

- **Removed on all three screens** — the code beside the title (`EVA / 01`, `FAB / 02`, `FILTER / 03`), the place and oxygen status at the top right, the red oxygen and cold warning under it, and `KEYBOARD / MOUSE` or `CONTROLLER` at the bottom right. The director answered on the desk that the warnings belong to the wrist and the visor only. On the filter screen the second `SUIT CARGO` above the weight is gone too, since the panel is already titled so. Pack.cpp, Pack.h (`FPackScene::Where` and `Alert` removed), Return.cpp. [Equipment](Verification/Step-06/Views/P02-Equip-locker.png) · [fabricator](Verification/Step-06/Views/P02-Fab-04-screen.png) · [filter](Verification/Step-06/Views/P02-Filter-02-screen.png).
- **Kept** — titles, panel headings, quantities, slot names, buttons and the key hints at the bottom left.
- **Checks on the 11:17 package, 1280 x 720 offscreen, muted** — the three routes that open these screens: filter 98 of 98, fab 75 of 75, equip 110 of 110. Haul and step2 not rerun: no logic they cover changed. Subagents: none, one change in one file.
- **Unresolved** — not played by hand. With a screen open under water nothing on it now says the tank is low: the screen covers the visor's instruments, and the spoken and sounded warnings remain. `OXYGEN FILTER` still stands twice on the filter screen, as window title and as panel heading.
- **For GPT** — the director's rule for future UI (no codes, device labels, header status or warnings on UI windows) wants a line in the master design beside the 19 December rule on UI narration. The studies under Reports/Step-03, Step-05 and Step-06 still show these labels.
- **Next** — none for this task. Approved by the director on 21 December, desk question 4eacf34c5d2f4c508875c6e490558809. Still owed in Step 06 and not started: the four Filtration 04 sounds and the balance trips.

## Fable · Step 06 · filter screen, reservoir and emergency supply · 10:37 package · approved by the director, Step 06 stays open

Task fdcac3ebf7144b60b7e0b3e46e85d0e1 (director, 21 December, 09:37, with the decisions of 09:53, 09:57, 10:01 and 10:07). Package `Builds/Prototype02-Step06`, EuropaP02.exe of 21 December 10:37, SHA-256 317259427E321A1A75C12E41D2D15D125F18165DDC3CEA438832456DB5B539D0. [Evidence](Verification/Step-06/Filtration-report.md) · [logs](Verification/Step-06/Logs) · [views](Verification/Step-06/Views). Two earlier builds of this task, automatic refill at 09:53 and a press at the wall at 10:15, were superseded by those decisions before review.

- **Changes** — the filter starts online with a starter cassette that can still make 200 L and 100 L in its 1,000 L store. A cassette makes 2 L/s into the store while the pod has power, wherever the diver is, pauses at a full store without losing yield and stops when spent. Both tanks start at 200 L. E at the filter opens the [merged screen](Verification/Step-06/Views/P02-Filter-02-screen.png) in the fabricator's style: suit cargo without equipment, RESERVE with its bar, generation per second, cassette per cent, cassette socket, tank slot, Use equipped tank and REFILL. A cassette picked in the cargo, or the socket picked while one is carried, fits over two seconds with the slide and five latch marks. The socket picked again or the screen closed gives it up with nothing spent. The store keeps its litres through a fitting. The spare is slotted from the cargo and keeps its place there, or the button slots the connected tank. REFILL moves 4 L/s into the slotted tank and becomes STOP. It ends at a full tank, an empty store, removal, exchange, closing and leaving, and never resumes by itself. Apart from the filter, the emergency supply lifts the connected tank to 30 L in the cabin at 2 L/s. Only the wrist says EMERGENCY SUPPLY, while it gives. The [wall](Verification/Step-06/Views/P02-Filter-01-wall.png) is status only, drawn live in the layout of the Filtration 04 plates. Log lines are those of the Step 06 guidance. Pod.h, Pod.cpp, Return.h, Return.cpp, Pack.h, Pack.cpp, Panels.h, Panels.cpp, Dials.h, Dials.cpp, ReturnTest.cpp. Build-Unreal.ps1 archives to Prototype02-Step06 by default.
- **Assets** — no file of `Art/Filtration` is imported. The screen uses the cassette and tank pictures already in the build, and the fit commit plays the existing filter seat. Start, Deck, Flow and Stop are not in the build yet. Their hashes are to be checked against SHA256.txt at import.
- **Checks on the 10:37 package, 1280 x 720 offscreen, muted** — `-ReturnFrom=filter` 98 of 98: waking state, refusals, 2 L/s production, no gain unasked, 4 L/s transfer, STOP, capacity, a full store, the spent cassette, stored gas after exhaustion, an empty store, 40, 30, 29 and 0 L against the floor, nothing under water, no bonus on re-entry, fitting given up twice and completed once, store kept through fitting, exchange in air with both readings, the cargo tank filled while the connected one keeps 50 L, litres conserved, a controller pass, countdown and climate untouched, no power, restart. Fab 75 of 75, haul 78 of 78, equip 110 of 110, step2 197 of 197. Subagents: none, one coupled change across shared files.
- **Unresolved** — not played by hand and not listened to. The Filtration 04 sounds are not integrated. The balance trips of Step 06 are not measured. Dragging is not implemented, picking is. A tank in the locker is not offered, only the spare in the suit's cargo.
- **For GPT and the director** — choices of mine that are open to change: emergency rate 2 L/s (the study shows 4) and it works without pod power. A fitted cassette is replaced only when low (20% or less) or spent, and its remaining yield is lost. The refill ends when the store reaches 0 even while the cassette still makes. Production pauses for the two seconds of a fitting. The refusals read INSERT A TANK, CHOOSE A TANK, TANK ALREADY FULL, NO STORED OXYGEN, FILTER HAS NO POWER, NO CASSETTE IN CARGO and FITTED CASSETTE NOT LOW. EMERGENCY SUPPLY takes two rows on the wrist in place of the tank's own warning while it gives. "I can fit this under the filter display." also shows while the cassette is being made or lies in the tray.
- **Next** — none for this task. Approved by the director on 21 December at 10:55, desk question 23a1bc5a864c4b058671e1206ccba2b9. Still owed in Step 06 and not started: the four Filtration 04 sounds and the balance trips.

## Fable · Step 05 · Deposits 10 beds, minerals and ice in the game · 20:48 package · approved by the director, Step 05 stays open

Task 87fd74f5cd8c459abca40482c7aac5cc (director, 19 December, 19:56): implement the new rock, mineral and ice models, with no rock bed under the ice samples. Package `Builds/Prototype02-Step05`, EuropaP02.exe of 19 December 20:47, replacing the 19:39 one and carrying its clusters and the inventory scanning. [Evidence](Verification/Step-05/Fabrication-report.md#deposits-10-in-the-game-2048-package) · [logs](Verification/Step-05/Logs). The entries below stand except where this one changes it.

- **Changes** — all 15 models of [Deposits 10](Art/Deposits/README.md) are imported at the size they were modelled (`Bed_A` to `Bed_C`, `Ore_Copper_A` to `Ore_Ice_C`; art.py and Build-Unreal.ps1). The enlarged and stretched Step 04 rock and the Step 04 minerals are no longer placed. Each of the 30 ores is one bed of 2.49 to 2.72 m with a 48.5 cm mineral filling its divot. Only the mineral comes away at gathering and the empty divot stays. The 4 loose ice samples, 24 cm, lie on bare ice with no bed. The first sample of a cluster is drawn by chance and the others follow in turn, so every cluster shows A, B and C. Each bed is drawn by chance on its own. Both come from a fixed seed, the same in every trial. In use: Bed A 13, B 9, C 8. A bed lies on a plane through the ice measured at 17 places over its width, tipped 3 to 45 degrees with it, and is moved out up to 30 cm where ice near the middle would cover the divot. The seven clusters, their kinds and places are unchanged. `UReturnHaul::Begin` in Haul.cpp.
- **Checks on the 20:48 package, 1280 x 720 offscreen** — haul 78 of 78. The rock check of the 18:49 package is replaced by two: 3 beds and 12 samples in use at the modelled size with none enlarged or stretched, and every ore in the divot of its own bed within 0.00 cm, its middle at least 38 cm out from the ice, no rock before it, and no bed under the ice. Nearest pieces of two clusters 27.3 m apart, their rocks 24.5 m at the least, lamp 21 m. Fab 75 of 75. `-ReturnFrom=rocks`, 21 pictures: [copper, below](Verification/Step-05/Views/P02-Rocks-1-below.png) · [copper, near](Verification/Step-05/Views/P02-Rocks-1-near.png) · [carbon, below](Verification/Step-05/Views/P02-Rocks-3-below.png) · [ice, near](Verification/Step-05/Views/P02-Rocks-5-near.png) · [empty divot](Verification/Step-05/Views/P02-Haul-05-depleted.png). Equipment and Step 02 routes not rerun: nothing they cover changed.
- **Unresolved** — not played by hand. The five beds of a cluster overlap one another, since the minerals lie 1.6 to 2.1 m apart and a bed is about 2.6 m wide. The beds still stop nothing: the swimmer, the aim and the lamp pass through. Beds tipped 40 degrees or more (3 of 30) follow steep ice and may read as leaning.
- **For GPT** — `Art/Expedition/Geology/README.md`, `FIRST_HAUL.md` and `Art/Expedition/README.md` still describe the Step 04 rock, pocket and landmarks. No new asset is needed.
- **Next** — none for this task. Approved by the director on 19 December.

## Fable · Step 05 · minerals re-placed in single-kind clusters out of lamp sight · 19:39 package · approved by the director, Step 05 stays open

Task 61bb8ef4407b4cc3959786fab003548a (director, 19 December, 19:25): more common, clustered by type, and no cluster within sight of another by the lamp. Package `Builds/Prototype02-Step05`, EuropaP02.exe of 19 December 19:39, replacing the 18:49 one and carrying its rocks and the inventory scanning. [Evidence](Verification/Step-05/Fabrication-report.md#minerals-re-placed-in-clusters-1939-package) · [logs](Verification/Step-05/Logs). The entries below stand except where this one changes it.

- **Changes** — the four mixed landmarks (practice seam, ridge, band, spur) are gone. Seven clusters follow one another outbound, each of one kind: copper at 10 m in sight of home, iron at 41 m (6 m left), carbon at 69 m (6 m right), copper at 98 m (left), loose ice at 126 m (right), iron at 155 m (left), carbon at 183 m (right). 34 pieces in place of 18: 10 copper, 10 iron, 10 carbon, 4 ice. An ore cluster is five minerals, one near the middle and four around it 1.6 to 2.1 m out, so its rocks close into one outcrop up to 4.3 m between minerals. The four ice samples lie on bare ice in a ring about 1.1 m out. The layout is drawn by chance from a fixed seed and is the same in every trial. Rock and mineral models, sizes and the way a rock sits in the ice are unchanged from the 18:49 package. `Marks` and `UReturnHaul::Begin` in Haul.cpp; `FHaulPiece::Landmark` is now the cluster's number and `UReturnHaul::Clusters` their count.
- **Why seven** — the lamp's light ends 21 m out and the swimmer's water is 22 m wide and 235 m long outbound, so clusters can only follow one another about 31 m apart. Seven reach 183 m. An eighth would lie at 212 m.
- **Checks on the 19:39 package, 1280 x 720 offscreen** — haul 77 of 77, with two new checks: every cluster holds one kind and each kind has a cluster, and the nearest pieces of two clusters lie 27.3 m apart, their rocks 21.8 m at the least, against the lamp's 21 m. Fab 75 of 75. `-ReturnFrom=rocks`, 21 pictures, three per cluster: [copper, below](Verification/Step-05/Views/P02-Rocks-1-below.png) · [carbon, far](Verification/Step-05/Views/P02-Rocks-3-far.png) · [ice, near](Verification/Step-05/Views/P02-Rocks-5-near.png) · [iron, below](Verification/Step-05/Views/P02-Rocks-6-below.png). Equipment and Step 02 routes not rerun: nothing they cover changed.
- **Unresolved** — not played by hand: no swim from cluster to cluster with the lamp, so "out of sight" rests on the measured distances. The far clusters cost air: by the low-tank figure of about 14 l for 30 m, the carbon at 183 m is near the limit of one 200 l tank there and back, and the nearest carbon is at 69 m. The second copper, the ice and the second iron lie between. The rocks still stop nothing. A mineral near the rim of the swimmer's water stands at most 8.1 m to the side, inside the 11 m limit.
- **For GPT** — `FIRST_HAUL.md` (Authored supply route) and `Art/Expedition/README.md` (Ceiling route) still describe the four mixed landmarks and their counts. Deposits 09 is not integrated: this package uses the 18:49 rocks and the Step 04 minerals. The cluster table takes any bed and sample by name, so the A, B and C variants can be drawn per deposit once approved and directed.
- **Next** — none for this task. Approved by the director on 19 December at 19:55.

## Fable · Step 05 · scanning in the inventory · 18:06 package · approved by the director, Step 05 stays open

Task 6752f8eb6731423f9a762ccb89e36ce6 (director, 19 December, 16:34), after the direction the director approved at 16:33. Package `Builds/Prototype02-Step05`, EuropaP02.exe of 19 December 18:06, replacing the 16:39 one and carrying its larger rocks. [Evidence](Verification/Step-05/Fabrication-report.md#scanning-in-the-inventory-1806-package) · [logs](Verification/Step-05/Logs). The entries below stand except where this one changes it.

- **Changes** — right-click the scanner in the equipment screen, wherever it is carried (hand, belt or suit cargo), and pick Scan. Unidentified items stay lit with a cyan outline and everything else stands back. A click on one starts the scan: the scanner's loop sounds and a bar fills above the item for 2 s (`ProbeTime`). Then every item of that kind flashes cyan for 0.8 s and is named, with the scan's completion cue. The kind is known everywhere from then on: other stacks, the locker, the repair popup and the fabricator's recipes. Esc, the right button or closing the screen gives the scan up with nothing learned. While other unidentified kinds remain, the next can be picked without reopening the menu. Controller: Y, A on Scan, D-pad, A. `UReturnPack::List`, `Do`, `Advance`, `Draw`, `Thing`, `Wanted` in Pack.cpp, and the loop in `AReturnDiver::Gather`.
- **Replaced** — the Step 04 shortcut that named a carried sample at once. Scan on an unidentified item's own menu still exists and now starts the same 2 s scan on it. It needs the scanner carried, no longer in the hand.
- **Checks on the 18:06 package, 1280 x 720 offscreen** — haul 75 of 75 (six new or rewritten checks through the real buttons: the menu row, choosing, a click on a known item, mid-scan with the loop, Esc, completion with flash and cue), fab 75 of 75, equipment 110 of 110. Step 02 route not rerun: it never opens the screen. [Choosing](Verification/Step-05/Views/P02-Haul-06-choose.png) · [scanning](Verification/Step-05/Views/P02-Haul-07-scanning.png) · [named](Verification/Step-05/Views/P02-Haul-07-named.png).
- **Not checked** — play by hand. The controller path, an item in the open locker and NOTHING TO SCAN have no scripted check. Listening.
- **For GPT and the director** — my choices where the direction was silent: 2 s as in the ice, the existing scan loop and completion cue, cyan as under the aim, the bar 6 px high over the item's width, "Scan item" in the bottom row, NOTHING TO SCAN with the blocked cue when nothing unidentified is in sight, the scanner usable from belt or cargo, and staying in choosing while more unknown kinds remain. Art/Expedition/README.md and PROTOTYPE_02.md may still describe the immediate carried scan.
- **Next** — director playtest of the 18:06 package and approval.

## Fable · Step 05 · rock deposits, rock and mineral only, jutting out · 18:49 package · approved by the director, Step 05 stays open

Task 44a76ec05a514afa82bc5b179670db87, after the director's changes requested at 18:44 on the 16:39 package (two rocks on top of each other, and the large one clipping into the ice). Package `Builds/Prototype02-Step05`, EuropaP02.exe of 19 December 18:49, replacing the 18:06 one and carrying its inventory scanning. [Evidence](Verification/Step-05/Fabrication-report.md#rock-deposits-rock-and-mineral-only-1849-package) · [logs](Verification/Step-05/Logs). This entry replaces the 16:39 one below where they differ.

- **Changes** — the small bed (`Ore_<Family>_Depleted`: its rock, pocket, pocket ice and ore crumbs) is no longer placed. Each ore is the large rock and the mineral on it, nothing else. The rock stays 4.5 times the old bed across and is now 5.9 to 9.0 times as thick. Its outer face stands 45 to 72 cm out of the ice into the water (`RockOut` 45 cm plus half of how far the ice around it bulges, `RockBulge`), and it is made thicker where the ice draws back so that it still roots 25 to 75 cm in the ice (`RockRoot`). The mineral keeps its size and lies on the outermost rock face found over its place, 9 to 39 cm out from the ice, turned half to that face. The four loose ice samples at the practice seam lie on the rock too, since the two rocks there reach over their places. After a mineral is taken only the rock remains. The pass that set rocks deeper is gone (`Lowered`, `RockSink`). `UReturnHaul::Begin` in Haul.cpp; `FHaulPiece::Bed` removed. `art.py` and GPT's files are unchanged; the `_Depleted` meshes are still imported but unused.
- **Checks on the 18:49 package, 1280 x 720 offscreen** — haul 75 of 75 (the rock check now asks: a rock and no bed, 4 to 5 times across, mineral out from the ice, no rock before a piece, mineral at its own size), fab 75 of 75. `-ReturnFrom=rocks`, 12 pictures: [practice, below](Verification/Step-05/Views/P02-Rocks-1-below.png) · [practice, near](Verification/Step-05/Views/P02-Rocks-1-near.png) · [ridge, below](Verification/Step-05/Views/P02-Rocks-2-below.png) · [band, below](Verification/Step-05/Views/P02-Rocks-3-below.png) · [spur, far](Verification/Step-05/Views/P02-Rocks-4-far.png). Equipment and Step 02 routes not rerun: nothing they cover changed.
- **Unresolved** — the rock still stops nothing, so a swimmer can pass into a rock that now stands up to 72 cm out. The mineral lies in the shallow dish the old pocket left in the enlarged rock, so it is 9 to 39 cm out while the rock's rim is 45 to 72 cm out. The rock is GPT's 70 cm model enlarged and stretched, so its facets are coarse and jagged. Neighbouring rocks overlap into one outcrop per group. Not played by hand.
- **For GPT** — a rock modelled at 3 m would replace the enlarged one: origin on the ice surface, +Z into the water, about 50 cm standing out and 40 cm inside the ice, a flat seat for the mineral, and a simple solid twin if it should stop the swimmer. `Art/Expedition/Geology/README.md` still says the depleted bed stays after collection.
- **Next** — none for this task. Approved by the director on 19 December at 19:16.

## Fable · Step 05 · larger rock deposits · 16:39 package · changes requested by the director at 18:44, see the entry above

Task 44a76ec05a514afa82bc5b179670db87 (director, 19 December, 16:24). Package `Builds/Prototype02-Step05`, built 19 December 16:39, replacing the 15:59 one. [Evidence](Verification/Step-05/Fabrication-report.md#rock-deposits-1639-package) · [logs](Verification/Step-05/Logs). The entries below stand except where this one changes it.

- **Changes** — each of the 14 ores now lies in a rock 4.5 times its bed across (about 3.1 x 2.0 m from 0.7 x 0.45 m) and 3 times as thick. The mineral, its pocket, the ice in it and the ore crumbs keep their size and place. `art.py` imports the bed's three rock materials (Gneiss, Mica, Dike) a second time as `Ore_<Family>_Rock`; GPT's files are unchanged. `Haul.cpp` lays that rock under the bed along a plane fitted to 16 points of the ice around it, with its middle 8 to 28 cm inside the ice, deeper where the ice draws back. A last pass sets any rock deeper that stands before a piece, seen from straight out and from 35 degrees to four sides (5 corrections of 6 cm on this route). The rock stops nothing: swimmer, aim and lamp measure pass through it. Settings: `RockWide`, `RockDeep`, `RockSink`, `RockReach` on `UReturnHaul`.
- **Checks on the 16:39 package, 1280 x 720 offscreen** — haul 69 of 69 (one new check: rock size, no rock before a piece, mineral and bed at their own size), fab 75 of 75. New capture stage `-ReturnFrom=rocks`, 12 pictures, no checks: [practice, below](Verification/Step-05/Views/P02-Rocks-1-below.png) · [ridge, near](Verification/Step-05/Views/P02-Rocks-2-near.png) · [band, below](Verification/Step-05/Views/P02-Rocks-3-below.png) · [spur, below](Verification/Step-05/Views/P02-Rocks-4-below.png). Equipment and Step 02 routes not rerun: nothing they cover changed.
- **Unresolved** — the ice is uneven (the ceiling steps up to 1 m within a rock's width), so a rock shows as slabs breaking through the ice more than as one body, and how much shows differs from deposit to deposit. The rock is GPT's 70 cm model enlarged, so its facets and texture are 4.5 times coarser. Not played by hand.
- **For GPT** — a rock modelled at 3 m with its own texture would replace the enlarged one: origin on the ice surface, +Z into the water, no pocket, about 30 cm of it inside the ice.
- **Next** — director playtest of the 16:39 package and approval.

## Fable · Step 05 · director's picks from sound study 08c · 15:59 package · approved by the director, Step 05 stays open

Task b32b99a3939f4ea28150cb69d0ee3293 (director, 19 December, 15:57). Package `Builds/Prototype02-Step05`, content of 19 December 15:59, replacing the 14:13 one. The game's code is unchanged, so EuropaP02.exe under Binaries keeps its 14:13 time. [Evidence](Verification/Step-05/Fabrication-report.md) · [logs](Verification/Step-05/Logs). The entry below stands except where this one changes it.

- **Eight cues replaced** — sound.py takes the chosen drafts straight from [Reports/Step-05](Reports/Step-05): B-Cycle as Fab_Cycle, and A-Select, A-Press, A-Engage, A-Lock, A-Ready, A-Denied and A-Blocked as Fab_Select, Fab_Press, Fab_Engage, Fab_Lock, Fab_Ready, Item_Denied and Item_Blocked. Same lengths as the cues they replace. Triggers and gains in the game are unchanged, so the level each draft carries is what plays.
- **Pinned in sound.py** — the study has no import list and GPT left the masters in Art as they were, so the eight sizes and SHA-256 sums are in sound.py. Build-Unreal.ps1 watches the eight files. A changed draft stops the import.
- **Checks on the 15:59 package, 2560 x 1440** — fab 75 of 75, haul 68 of 68, equipment 110 of 110, Step 02 197 of 197. The editor log names each of the eight by checksum at its cue name.
- **Not checked** — listening of any kind in the game. Play by hand, 1280 x 720.
- **For GPT and the director** — the director chose B for the whole cassette sequence and A for its tick, press and ready cue taken singly. I followed GPT's record: B for the assembly only. A-Denied takes the place of the double pulse made from the director's own WAV (Interaction audio 05). A-Blocked is the general refusal everywhere, in the inventory and at the locker as well as at the fabricator. GPT: if these become masters in Art/Fabrication and Art/Interaction with their lists, say so and I will drop the pins in sound.py.
- **Next** — director playtest of the 15:59 package and approval.

## Fable · Step 05 · GPT's refined sounds: repair stroke, error sound, louder interaction masters · 14:13 package · approved by the director, Step 05 stays open

Task 749e51580a7743cdbdfa8e9c2aa5c994 (director, 19 December, 14:09). Package `Builds/Prototype02-Step05`, EuropaP02.exe of 19 December 14:13, replacing the 13:59 one. [Evidence](Verification/Step-05/Fabrication-report.md) · [logs](Verification/Step-05/Logs). The entry below stands except where this one changes it.

- **Repair audio 07** — Lock.wav, the 1.24 s stroke, through the fabrication manifest of 14:05. Trigger and gain as before: once, as the repair completes. Engage stays the latch at the press.
- **Interaction audio 05** — Denied.wav comes in as Item_Denied and plays once for each press refused for want of what it takes: MISSING POWER CELLS at the cell bank, MISSING MATERIALS and UNIDENTIFIED MATERIALS at the damaged fabricator, MISSING MATERIALS on Craft. The stall and the blocked cue no longer sound on those presses. Blocked stays for FABRICATOR BUSY, an occupied tray, a full or heavy pack and the inventory (`AReturnDiver::Attend`, `Make` in Return.cpp).
- **Interaction audio 04** — the 17 louder masters of [Art/Interaction/Import.csv](Art/Interaction/Import.csv) replace the files of the same names from Equipment, Expedition, Cabin and Carryover in sound.py, each checked by size and SHA-256. Gains, looping and ducking in the game are unchanged, so each plays 6 dB louder. Nothing is lifted twice. Build-Unreal.ps1 watches the new folder.
- **Checks on the 14:13 package, 2560 x 1440** — fab 75 of 75, haul 68 of 68, equipment 110 of 110, Step 02 197 of 197. Five checks now expect the error sound, and that no stall or blocked cue comes with it.
- **Not checked** — listening: no route hears levels, peaks or speech priority in the pod or open water. Play by hand, 1280 x 720.
- **For GPT and the director** — the repair stroke plays once at completion, as the Repair audio 07 note says to preserve. The 3 s of the repair itself are silent after the latch. Say if the stroke should repeat during the repair instead. UNIDENTIFIED MATERIALS takes the error sound too, which is my reading. The machine's Fabricator-Stall cue is not among the louder masters and is now heard only on the Step 02 inspection.
- **Next** — director playtest of the 14:13 package and approval.

## Fable · Step 05 · one-press repair given up by moving, material popup on aiming, identified materials · 13:59 package · approved by the director, Step 05 stays open

Task fd7648218ebe4324aaf9dda5bbfdf2be. Applies the changes the director requested on the 08:49 package at 13:26 and on the 13:37 package at 14:01. Package `Builds/Prototype02-Step05`, EuropaP02.exe of 19 December 13:59, replacing the 08:49 and 13:37 ones. [Evidence](Verification/Step-05/Fabrication-report.md) · [views](Verification/Step-05/Views) · [logs](Verification/Step-05/Logs). The entry below stands except where this one changes it.

- **One press, standing still** — E on the damaged fabricator begins the 3 s repair. The view stays free. A step, or a change between standing and crouching, gives it up with nothing spent (director, 14:01, replacing the lock of the 13:37 package). The pack, belt, wrist and lamp rest meanwhile (`AReturnDiver::Tick`, `Attend`, `Fabricate`, `Tend` in Return.cpp). Paid once on completion. [Repairing](Verification/Step-05/Views/P02-Fab-02-repairing.png).
- **Popup on aiming** — the two materials as carried / required over the bar, shown whenever the damaged machine is aimed at and through the repair. No button (`UReturnPack::Service`, `bService`). [Unidentified](Verification/Step-05/Views/P02-Fab-01-unidentified.png) · [ready](Verification/Step-05/Views/P02-Fab-02-ready.png).
- **Identified first** — a material not yet identified is a silhouette with an amber count, and a press with enough carried is refused with UNIDENTIFIED MATERIALS until both are known. Short is still MISSING MATERIALS.
- **Cues** — Fab_Select on a change of recipe and Fab_Press on an accepted Craft or Collect, new in sound.py and art.py. The fabrication manifest of 13:26 is GPT's Interaction audio 04, so its new 1.08 s repair sound is in the package ahead of approval.
- **Checks on the 13:59 package, 2560 x 1440** — fab 75 of 75 with the repair section rewritten, haul 68 of 68 with one check rewritten (the press there is now refused as unidentified), equipment 110 of 110, Step 02 196 of 197 with the clock flash read at 51.1%, as on earlier approved packages.
- **Not checked** — play by hand, 1280 x 720, cue levels in the pod.
- **For GPT and the director** — the machine's own green display shows the copper and iron symbols from the start, unlike the popup. UNIDENTIFIED MATERIALS is my wording. No hand animation during the 3 s, and giving it up is silent. Art/Fabrication/README.md still describes Service as a hold with a button. Collect plays Press and the pickup cue together.
- **Next** — [Art/Interaction/README.md](Art/Interaction/README.md) (refusal buzz and louder masters) once the director approves it.

## Fable · Step 05 · repair by hand, fabricator screen, refine, assemble and collect · 08:49 package · changes requested at 13:26, superseded by the 13:37 package

Task fd7648218ebe4324aaf9dda5bbfdf2be. Package `Builds/Prototype02-Step05`, EuropaP02.exe of 19 December 08:49, replacing the 01:24 and 08:39 ones. [Evidence](Verification/Step-05/Fabrication-report.md) · [views](Verification/Step-05/Views) · [logs](Verification/Step-05/Logs).

- **Repair** — hold E on the damaged fabricator for 3 s with 2 copper and 1 iron carried. Interrupted, it spends nothing. Paid once on completion. The overlay shows the two materials, the bar and the blue button, without lever or tray (`UReturnPack::Service`). [Repairing](Verification/Step-05/Views/P02-Fab-02-repairing.png).
- **Fabricator screen** — the director chose "Clean fabricator screen opened with E" on the desk at 08:32. Built after Fabrication 03 and the director's chat instructions of 08:38 and 08:45: recipes left, materials as carried / required in the middle, one output right over a blue Craft / Collect button with a bar for the timed job, and no step-by-step labels (`UReturnPack::Bench`, `Fabricator` in Pack.cpp, opened from `AReturnDiver::Attend`, carried out in `Tend`). Mouse or controller. E, Esc or Tab closes. [Screen](Verification/Step-05/Views/P02-Fab-04-screen.png) · [working](Verification/Step-05/Views/P02-Fab-07-working.png) · [collect](Verification/Step-05/Views/P02-Fab-09-collect.png).
- **Transactions** — unchanged from the 01:24 package: refining 2 carbon gives 1 medium at once, assembly takes 1 medium and 1 iron for 6 s wherever the diver is, one tray, collection to suit cargo only, a refused collection leaves the part in the tray. Filtration untouched.
- **Imports** — Art/Fabrication/Import.csv as of 08:33, with the Blender renders of Medium and Cassette, all nine rows checked by size and SHA-256. Socket waits for Step 06. Lever and Tray are imported and no longer drawn.
- **Checks on the 08:49 package, 2560 x 1440** — fab 71 of 71 through the real keys, haul 68 of 68, equipment 110 of 110, Step 02 196 of 197 with the clock flash read at 49.9%, the same reading as on earlier approved packages.
- **Not checked** — play by hand, 1280 x 720, cue levels in the pod.
- **For GPT and the director** — eight open points in the [report](Verification/Step-05/Fabrication-report.md#open-for-gpt-and-the-director). First: the layout was built from the Fabrication 03 handoff while its study was still in review, and the repair stays a hold of E at the reticle with the blue button shown held, not a button on a screen. README Play and the route notes may need the fabricator's controls.
- **Next** — director playtest of the 08:49 package and approval. GPT's approved Fabrication 03 study, if it differs from what is built.

## Fable · Step 04 · scanner reaches as far as the hand · 00:47 package · director approved at 00:53 and completed Step 04

Desk task cfae3d2fb2554b2f93994d30a0316441 (director, 19 December, 00:26), finished under f9ec9274634e4f7e984c3932ce732bfa with the change the director asked on its approval question at 00:44. Package Builds/Prototype02-Step04, EuropaP02.exe of 00:47, replacing the 00:11 and 00:28 ones. [Evidence](Verification/Step-04/Haul-report.md) · [views](Verification/Step-04/Views) · [logs](Verification/Step-04/Logs). The entry below stands except where this one changes it.

- **Change** — one distance, the hand's 125 cm, for everything a piece answers with: HOLD LMB TO SCAN, the scan, the name of a kind already identified and the offer under the reticle. The scanner's own 300 cm is gone (`UReturnHaul::Advance` in Haul.cpp takes `FHaulSight::Reach` as the aim's range). A piece in the aim within 300 cm still counts as seen for the log (`SightReach` in Haul.h). The 00:28 package had moved the name of a known piece only. [Aim](Verification/Step-04/Views/P02-Haul-01-aim.png) · [Known](Verification/Step-04/Views/P02-Haul-04-known.png).
- **Checks on the 00:47 package, 2560 x 1440** — haul 68 of 68 with two new checks for this, equipment 110 of 110, Step 02 197 of 197. The clock flash reading passed in this run.
- **Not checked** — play by hand. Everything listed as not checked in the entry below.
- **For GPT** — Art/Expedition/README.md and PROTOTYPE_02.md may still describe a scanner reach beyond the hand's. The open points of the entry below are unchanged.
- **Next** — director playtest of the 00:47 package and approval. Step 04 stays open for the play-by-hand exit checks.

## Fable · Step 04 · director's four changes and the raised pickup · 00:11 package · approved by the director at 00:24, superseded by the 00:28 package

Desk task 5476993223a74a2cb850410f38fe7a44 (19 December, 00:04), continuing 947f62b45b1a4dc7b44022d1cb08004c. Package Builds/Prototype02-Step04, EuropaP02.exe of 00:11 on 19 December, replacing the 20:36 one. [Evidence](Verification/Step-04/Haul-report.md) · [views](Verification/Step-04/Views) · [logs](Verification/Step-04/Logs). The entry below stands except where this one changes it.

- **Known piece (director, 23:33, items 1 and 2)** — no flash, and no "Already discovered": the picture and the name alone. Haul.cpp, Return.cpp, Pack.cpp. [Known](Verification/Step-04/Views/P02-Haul-04-known.png).
- **Left arm flicker on the walk (item 3)** — reproduced in the clip data and fixed in the import: `mend` in Unreal/art.py lays the frames between two rotation keys of opposite sign on the short way. Cabin_Walk, Cabin_Sprint and Cabin_Crouch turned the left forearm up to 178 degrees in a frame. The largest step in them is now 16.
- **No formations (item 4)** — Haul.cpp places no Seam mesh. The 18 pieces keep their places and beds, on the ice crust.
- **Raised pickup ([Gather pickup](#gather-pickup))** — Art/Expedition/Gather/Gather.glb joins the import as the clip Gather, and the left arm plays it for a pickup in place of Inspect, with the same blends and the 0.40 s take. Build-Unreal.ps1 counts the file among the art sources. [Gather](Verification/Step-04/Views/P02-Haul-05-gather.png).
- **Checks on the 00:11 package, 2560 x 1440** — haul 66 of 66, equipment 110 of 110, Step 02 196 of 197 with the same clock flash reading as before.
- **Not checked** — play by hand. The walk looking straight down by eye. The pickup in motion and in darkness. The route's readability without formations.
- **For GPT** — report points 10 and 14 to 17: the route chart and brief still name the formations as landmarks. Inspect has the same flip at frame 46, unchanged. Gather.glb has no row in Import.csv. The pickup hand is a dark shape against lit ice. The clip runs 0.93 s.
- **Next** — director playtest of the 00:11 package and approval.

## Fable · Step 04 · find, scan and gather · 20:36 package · superseded by the 00:11 package

Desk task 2df4373f494344e1a51e0b0d7fbb460d (director's start of 19:06) and its retry 1b57b9b673d749509e3ec79df8db6766 (20:19). Package Builds/Prototype02-Step04, EuropaP02.exe of 20:36, replacing the 19:43 one. [Evidence](Verification/Step-04/Haul-report.md) · [views](Verification/Step-04/Views) · [logs](Verification/Step-04/Logs). Step 03's folder is untouched. This entry applies creative reviews 02 to 08 above.

- **Imports** — all 39 files of [Art/Expedition/Import.csv](Art/Expedition/Import.csv) as of 19:58, with the four R4 formations, verified by size and SHA-256 in Unreal/art.py and Unreal/sound.py.
- **Route and pieces** — Haul.h/.cpp, unchanged: four landmarks over 10, 28, 68 and 74 m with 4 copper, 5 iron, 5 carbon and 4 loose ice. The spur stands 9 m right, not 18.
- **Scan light (R2, R3)** — one pass tied to progress. The fan leaves from the centre of the handle behind the scanner, both sides fade to nothing along its whole length (M_Ray in art.py), and its end shows only just before a surface. [Sweep](Verification/Step-04/Views/P02-Haul-02-sweep.png).
- **Interaction on the reticle (R4 to R6)** — the cell bank and the damaged fabricator offer the green key and INTERACT under the aim. No popup, no counts, no key on any screen. A press without the parts is refused in the Belt empty notice: MISSING POWER CELLS, MISSING MATERIALS. A socket takes a whole cell only. Nothing is spent: the repair is Step 05 and the cells Step 09. [Cell bank](Verification/Step-04/Views/P02-Haul-15-cell-short.png).
- **One notice for refusals (R6)** — UReturnPack::Tell shows any refusal in the belt notice, same place, colour and 2.5 s. The haul's TOO HEAVY TO CARRY and NO ROOM IN SUIT CARGO use it too.
- **Bottom row (R5 to R8)** — drawn by Pack.cpp in the inventory's style with nothing behind it, in play and in inventory: Hold for belt, Inventory, Wrist monitor, then Hold to scan or Toggle flashlight by the tool in hand, or LMB and RMB Flip page while the wrist is up. The Panel Meter strip and the repair popups are gone from Cues.cpp.
- **Scan report** — bold sans on a dark strip at 62% of the height, drawn by UReturnPack::Scan.
- **Flashlight on LMB** — LMB or RT switches the lamp. F and Y no longer do. The raised wrist and the belt wheel take the buttons first. Checks of earlier steps keep F.
- **Checks on the 20:36 package, 2560 x 1440** — haul 65 of 65, equipment 110 of 110, Step 02 196 of 197. The one failure is the clock flash read on screen at 52%, as on the approved 12:53 and 16:30 packages on this machine.
- **Not checked** — play by hand. The fan in motion and through crystal gaps. Frame pacing with the R4 ice. Controller views. 1280 x 720 and other window sizes.
- **For GPT and the director** — thirteen open points in the [report](Verification/Step-04/Haul-report.md#open-for-gpt-and-the-director). First among them: INTERACT under the reticle lies over the fabricator screen's counts when the aim is on its upper half. Pictures are wanted for the keyboard X and the pad's View, LT and RT keycaps, which are drawn in code for now. P02/README.md Play still lists F for the lamp.
- **Next** — director playtest of the 20:36 package and approval. GPT to review the open points and the register.
## Fable · Step 03 · locker closes with the equipment screen · 16:57 package · awaiting director approval

Desk task `d5380080ba524e4580fb80bece8495e0`, director's request of 16:54 after playing the 16:30 package, in `Builds/Prototype02-Step03`. [Evidence](Verification/Step-03/Equipment-report.md).

- **Change** — closing the equipment screen at the open locker (Tab, Esc, View or B) now raises the door with `Locker_Close`, so one press of E opens the door and the screen again (`AReturnDiver::Tend` in `Return.cpp`). A screen closed anywhere else, or by the trial's end, leaves the door alone. This reverses the 16:30 behaviour, where the door stayed down and Tab brought the locker back.
- **Checks on the 16:57 package, 1280 x 720** — equipment route 110/110. Five checks rewritten or new for this: Esc closes both with one cue, one press of E reopens both, the same by controller with X and B. Step 02 route and lens stage not rerun: those routes never open the screen, so the change cannot reach them.
- **Not checked** — play by hand. The `Docked` and `Insert` captures were not retaken; the route now lifts the screen off by test setup to take them.
- **Consequence** — in play the door is now down only under the screen or on its way, so the stock is no longer seen without the screen over it.
- **Next** — director playtest of the 16:57 package. Everything else in the entry below stands.

## Fable · Step 03 · holstering, free-hand clips and locker collision · 16:30 package · director approved at 16:48

Desk task `3468d57300fd4f6784ad84df55d5ff37`, step start of 15:54, in `Builds/Prototype02-Step03`. [Evidence and measurements](Verification/Step-03/Equipment-report.md). This closes [Radial belt holstering](#step-03--radial-belt-holstering) and the Fable handoff of [Revision 5](#step-03--revision-5) except Inspect.

- **Holstering** — a release on the wheel exchanges Hands with the chosen position: holster, draw, swap, or `Belt empty` with both empty (`FReturnStores::Equip` in `Stores.cpp`). Full cargo, the other position and the load are untouched. Refused at a run. The wheel names the held tool and what the release will do (`Pack.cpp`). [Wheel](Verification/Step-03/Views/Holster.webp).
- **Free-hand clips** — `Handling/Free.glb` joins the import (`Unreal/art.py`, 38 manifest entries matched, each clip checked against the clip it replaces outside the right arm). `Return.cpp` uses the four clips whenever the right hand is empty and changes sets under cover of the tool clips. The hidden-arm workaround is gone. [Hatch](Verification/Step-03/Views/Empty-hatch.webp).
- **Collision** — the locker door stops the body wherever it has slid to, and the insert has a stop of its own. Body only: sight, reach and light are unchanged.
- **Refreshed locker** — parked lamp dark, meals relabelled. [Stock](Verification/Step-03/Views/Docked.webp).
- **Checks on the 16:30 package, 1280 x 720** — equipment route 108/108 with 28 new checks, lens stage 27/27, Step 02 route 196/197 twice. The one failure is the clock flash read on screen, 45 to 52% where 62% is meant. The approved 12:53 Step 02 package read 47% in the same check minutes later, so it is the machine today and not this package. Rerun on a quiet machine.
- **Not checked** — play by hand with mouse or controller, cue levels, frame pacing, other window sizes, the free arm from outside the suit, the door closing on a diver who stands against it, the meal label face on.
- **Not built** — the Inspect view. The director answered on the desk at 16:05 that it waits for GPT's layout and item texts, and will prompt Fable then.
- **For GPT** — the wheel's new lines are my copy: `IN HAND`, `Release to holster`, `Release to draw`, `Release to swap`, `Point at a position`, `Nothing to exchange`. `P02/README.md` Play still lists Step 02 controls. Sixteen captures in `Verification/Step-03/Views` are retaken on this package.
- **Source** — a comment in `Return.cpp` on the insert's stop was corrected after the package was built. Nothing else differs from the package.
- **Next** — director playtest of the 16:30 package. Inspect on GPT's delivery. Step 04 not started.

## Fable · Step 03 · physical inventory, handling and load · 15:08 package · director approved at 15:48

- **Director's changes of 14:59, desk task `245650b2837b4c129394815a98948c82`, 15:08 package** — the director played the 14:05 package and asked for two changes. The equipment screen and the belt wheel now draw over the visor's dial, thermometer and pod trace (`AReturnHUD::DrawHUD` in `Return.cpp`). The scanner has its own work light, `ScanBeam`, on whenever the scanner is in the hand, with no switch: teal, fading out at 4 m against the lamp's 21 m, with a fifth of the lamp's fill on the arm. [Screen under water](Verification/Step-03/Views/Underwater.webp) · [near ice by the scanner](Verification/Step-03/Views/Scanner-light-near.webp) · [far ice by the scanner](Verification/Step-03/Views/Scanner-light-far.webp) · [far ice by the lamp](Verification/Step-03/Views/Lamp-far.webp).
- **Checks on the 15:08 package, 1280 x 720** — equipment route 80/80 with ten new checks for the two changes, Step 02 route 197/197, lens stage 27/27, 166 s in all. Ice 3.3 m overhead shows 0.024 by the scanner against 0.001 with an empty hand. Ice 9.6 m away shows 0.0015 by the scanner against 0.171 by the lamp.
- **Not checked** — the light in play, on surfaces within arm's reach and in the cabin. Its colour, strength, reach and cone are my choices (`ScanWet`, `ScanDry`, `ScanFar`, `ScanCone`, `ScanFill` in `Return.h`) and want the director's eye and GPT's review as a look. The points below on the 14:05 package stand except its counts and the two items this closes.

Desk task `19e8567ad97a42a885a5b62941d2ba05`, in `Builds/Prototype02-Step03`. [Evidence, controls and measurements](Verification/Step-03/Equipment-report.md). `Builds/Prototype02-Step02` is untouched.

- **Built** — locker 10 x 6 / 60 kg, suit 5 x 4 / 14 kg, Hands, two belt positions and the connected tank, one owner per item, every move complete or refused with GPT's messages. Equipment screen in the study's frame, belt wheel, dry tank exchange with litres kept per tank, `Tool_Take/Swap/Stow` on the right arm with their cues, scanner grip mesh, locker insert that empties as items leave, log hint following the scanner. New source: `Stores.h/.cpp`, `Pack.h/.cpp`. Changed: `Return`, `Body`, `Pod`, `ReturnSound.h`, `ReturnTest.cpp`, `art.py`, `sound.py`, `Build-Unreal.ps1` (default archive is now Step03).
- **Keys, director's desk answer** — Tab or View opens the screen, hold X or the right stick for the belt wheel, Q or left shoulder toggles the wrist. The test readout moved to F1.
- **Load, my proposal** — 4 kg free, then up to 30% slower and 50% more oxygen demand at 14 kg. Measured: 10 kg gives 82% of the distance for 115% of the air.
- **Checks on the package, 1280 x 720** — equipment route 70/70, Step 02 route 197/197, lens stage 27/27, 160 s in all. All 37 manifest entries matched before import.
- **Not checked** — play by hand with mouse or controller, cue levels, frame pacing, the earlier prompt and dial route, other window sizes, the door's sweep against the insert.
- **For GPT** — empty-hand swim and hatch clips are needed. Until then the free arm is hidden from the view. `NO CONTAINER IN REACH`, the action names and the hint line are my copy. The stowed lamp looks lit as delivered. `P02/README.md` Play still lists Step 02 controls. Ten captures are in `Verification/Step-03/Views` for the step report.
- **Unresolved** — drawn pointer, not the system cursor. No Inspect view or scanner light. Visor instruments overlap the screen's CONDITIONS panel under water. No collision on door or insert.
- **Next** — director playtest of the package, GPT's step report. Step 04 not started.

## Fable · Step 02 · visor lens as variant B with a thin band, instruments and wrist log · 12:53 package · awaiting playtest

- **Thin band, desk task 9b7b2941, 12:53 package** — the director reported at 12:37 that the 12:13 package looked like the earlier ones. The package did draw variant B (lens stage 27/27 at 2560 x 1440 and in the launcher's 1280 x 720 window). Asked on the desk, the director answered that the bend was still too wide and wanted a thin rim along the edge of the frame. `Curve` in `Unreal/Source/Europa/Visor.h` is now .036 and .05: an 18 px band with a 13 px bend at 720p, from 50 and 36 px. The squeeze at the rim stays about 2.4 times. The eye's camera now opens from 105° to about 107° by calculation. Shader and overlay are unchanged. [Thin band against flat glass](Verification/Step-02/LensConcepts/Built-thin-pod.webp) · [water](Verification/Step-02/LensConcepts/Built-thin-water.webp) · [the 12:13 package for comparison](Verification/Step-02/LensConcepts/Built-B-pod.webp). The six `Views/Lens-*.webp` pictures are retaken on this package.
- **Checks on the 12:53 package** — lens stage 27/27 and Step 02 route 197/197, both in a 1280 x 720 window. Two lens checks were refitted to the thin band in `ReturnTest.cpp`: a lamp whose flat place lies under the helmet's rim is measured through the lens only and must be drawn in by 1 px (4 before), and frost may break for 6 px (2 before). The earlier prompt and dial route and frame pacing were not rerun.
- **Unresolved** — at the upper left corner the frost shows a 5 px hole about 10 px from the edge of the picture, where the band repeats the outermost pixels of the frost texture. It lies under the helmet's rim. The band in motion and the faceplate's travel are still unchecked. The entries below describe the 12:13 package where they give 50 px, 36 px or 110°.

SUR-02 R3 plus three director tasks of 18 December, all in `Builds/Prototype02-Step02`. [Evidence and measurements](Verification/Step-02/Direction-report.md). This replaces the entries on the 09:34 and 10:20 packages and on the lens rethink.

- **Visor lens, variant B, thin glass rim** — chosen by the director at 11:33 from the desk session's four [concepts](Verification/Step-02/LensConcepts/Sheet-hatch.webp), after the oval lens (09:34, not discernible), the strong bend (10:20, vertigo) and the hard-edged band (too distracting). The view is flat except in a band along the rim's inner outline, 50 px wide at 720p. There the bend grows from nothing, with no line, to 36 px at the rim. The band also carries a slight colour fringe, a softening, a faint sheen and a dusk. Scratches, frost and the heat edge follow the band. The helmet rim and the readouts do not. The eye's camera opens from 105° to 110° with the faceplate down. [Lens](Verification/Step-02/Views/Lens-pod-curved.webp) · [flat](Verification/Step-02/Views/Lens-pod-flat.webp) · [water with frost](Verification/Step-02/Views/Lens-water-curved.webp) · [wrist](Verification/Step-02/Views/Lens-wrist-curved.webp).
- **Wrist and visor instruments, director's desk task** — both displays use the approved art of [TerminalStudies/Instruments](Art/Cabin/TerminalStudies/Instruments/README.md). Readings, thresholds, trend behaviour and the tube's dark backing are unchanged. [Vitals](Verification/Step-02/Views/Wrist-vitals.webp) · [critical](Verification/Step-02/Views/Wrist-critical.webp).
- **Log on the wrist, director's instruction in chat** — with the wrist raised, the mouse buttons or the triggers turn between vitals and the log. The full-screen page and the L key are retired. This supersedes R3 item 5. [The page](Verification/Step-02/Views/Wrist-log.webp).
- **Checks, all on the 12:13 package** — Step 02 route 197/197, earlier prompt and dial route 107/107, lens stage 27/27, frame pacing 22/22 (offscreen at 720p, 120 frames a second, 3.6 to 4.6 ms of graphics time). 6 min 9 s of check runs in all.
- **Not checked** — the band in motion, the faceplate's travel, window sizes other than 1280 x 720, frame rate in a real window, the launcher on this package.
- **For GPT** — the colour fringe, softening and sheen are new to the visor and want review as a look; the sheen was set by eye against the concept's still. `M_Pane` is a new canvas material from `Unreal/art.py` that bends the approved overlay textures unchanged. The lens still departs from the instrument specification: world and arms bend in the band, and the readouts keep their own curve. The desk session's layered-depth proposal of 11:30 is unanswered and not built. Carried over: the wrist log's layout is mine and wants an approved plate, nothing on screen says the pages exist, log lines measure 10.7 px against the 10.5 floor, `03.14.XX47` is a placeholder date, and `Revision3/Displays/Fields.csv` still describes the full-screen page.
- **Correction** — the 11:09 to 11:59 packages carried the hard-edged band, built after the director had rejected it at 11:14. I resumed without reading the desk chat. Nothing of that look remains in the package.
- **Kept from R3** — one `Shutdown_Warning` per threshold, clock flash set in brightness as seen, OFFLINE / NO FILTER, passive cell bank, no sign. The [23:35 thermometer fix](Verification/Step-02/Direction-report.md#rebuild-at-2335--dark-bar-beside-the-thermometer) holds.
- **Next** — director playtest of the 12:13 package. Step 03 engine work not started.

## Next dependencies

The [approved displays](Art/Cabin/TerminalStudies/Selections.md) use B A C C D A A. The approved [matching wrist and curved visor](Art/Cabin/TerminalStudies/Instruments/README.md) belong to Step 03 with equipment and moving door/tray collision. Keep comments with the feature and record accepted changes here. [Step register](STATUS.md) · [First haul](FIRST_HAUL.md) · [Full hour](FIRST_HOUR.md).

## Prior evidence

GPT accepted the [independent baseline](Verification/Step-01/Baseline-report.md) for carryover after comparing the cabin, hatch, instruments and return views and matching all 160 local checksums. The comparison used a rebuilt P01 reference. [Technical dimensions](Verification/Step-01/Technical-reference.md) · [Measured cabin](Art/Cabin/Sightlines.svg) · [Eleven steps](PROTOTYPE_02.md) · [Full hour](FIRST_HOUR.md).
