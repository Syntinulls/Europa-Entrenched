# Filtration 04

Director approved for game use · [Decision and hash](../../HANDOFF.md#filtration) · 21 December 2026 · [Creative report](../../Reports/Step-06/index.html) · [Revision hashes](SHA256.txt)

Panel.py and Sound.py reproduce the plates, timing preview and mono 48 kHz PCM demonstrations from the prototype's existing sources. The report references earlier wrist and cabin views for framing. Those views retain a dive rate and are illustrative. The terminal should use live readings and the cabin wrist should show actual draw.

## Face and timing

Keep the approved green phosphor, F-03 identity and hardware. Installed.png is the seated front elevation. Reuse the existing socket and F-01 cartridge. Slide contacts right over 1.25 seconds, easing at each end. Light one latch segment per 0.4 seconds over the two-second hold. Cancel before completion restores the old state. Commit once, play the existing filter seat and switch the bar from fitting progress to tank level. Seat.webp holds the last frame for 1.4 seconds in review.

Director note 1 · The wall is status only. Low, Reserve, Charge and Ready show cassette condition and stored litres out of 1,000. Drive the idle bar from storage. Per the later task note 1, while refilling replace cassette status with REFILLING and show reserve and tank litres. The bar follows the docked tank until transfer ends. Keep all fitting progress, generation rate, tank selection and REFILL in the merged inventory. Show EMERGENCY SUPPLY only on the wrist below 30 L.

[Interactive reference](../../Reports/Step-06/index.html#station) · Use the fabricator's inventory styling. Show cargo without equipment, except for a shortcut to slot the equipped tank. Select or drag a carried cassette to fit over two seconds. Cancel retains it. Keep the fitted cassette visible when spent. Reserve a slotted tank's source and return it there on removal. Stop transfer on removal, swap, close, full tank or empty reservoir. Resume only by request. The study demonstrates a single spare, separate emergency top-up and passive generation.

## Refill 01

Director approval 416a89690d354590a69bae4e6d84fdc8 on 21 December 2026 releases [these three sounds](Refill/SHA256.txt) for game use. [Preview](../../Reports/Step-06/refill/Refill_Preview.wav) · [Audio checks](../../Reports/Step-06/refill/QA.md). Manifest SHA-256 `8fd3e5aaad796680abd33fb95bd2829bb3e2db1f05e4676db15559c29c45080a`.

The current [controls](../../PROTOTYPE_02.md#06--restore-filtration-and-prepare-for-descent) supersede the earlier study. The filter holds a real tank. It frees the source slot and keeps filling with the screen closed. Insert from cargo, then Equip, Take or drag for retrieval.

A requested refill starts the compression burst at the filter housing, followed by a repeating hiss after 360 ms. When full, cut the hiss with a 9 ms fade under the valve snap and three-note alert. Interruptions end the flow quietly. The current refill sequence replaces the transfer audio suggested below.

## Earlier listening reference

Start and Stop are 800 ms events. Start the ramp on passive production and crossfade Deck in at 400 ms over 250 ms. Gate Flow separately on requested transfer. The listening test layers both. Fade loops over 330 ms on stop, beginning Stop immediately. Avoid retriggers on polling. Keep the low deck vibration underfoot and the air at the housing. Silence motor layers during emergency fallback. The comparison uses Start and Stop peaks of 0.105 and 0.09, Deck and Flow gains 0.61 and 0.44. Duck all four to one fifth for priority cues. Before and After are review mixes only. Bed plus beacon and bed plus critical voice measure 15.8 and 25.0 dB above the added machinery respectively. Check intelligibility and loop seams by ear in play.
