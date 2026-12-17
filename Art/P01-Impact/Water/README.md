# Hatch water · first art pass

[Plumes](Plumes.webp) · [Boot contact from above](Trunk.webp) · [Glass under](Plunge.webp) · [Glass out](Exit.webp) · [Wet deck mask](Deck-Wetness.png)

Open the WebPs in a browser. Each glass animation has a half-second end hold. The background plates come from the P01-05-below playtest capture and the approved v03 dry cabin. They are static for comparison. Only the transparent sheets go on the glass. These previews omit live lighting, refraction, helmet travel and camera motion.

## Cues for Fable

[Current exit study](Drain.html) shows the corrected opening used in the final PNGs and WebP. A fixed fractal noise pattern on the glass controls the spread of wet patches over 104 ms. [Inspect halfway](Drain.html#study). Lower the threshold across one pattern, keeping the seed and coordinates fixed. Apply the same soft mask to wetness and refraction. Use frame 04 as the full-coverage source. The entire glass should be wet before the first clearing edge appears. See [the handoff](../../../HANDOFF.md#hatch-impact-delivery) for the timing history.

**Direction is exclusive.** Use rising bubbles on entry and downward runoff on exit. Start each on its own glass crossing. Clear the previous overlay before switching direction. The current exit stream tips and edge beads still share the bubble artwork and need the [dedicated droplet correction](../../../HANDOFF.md#hatch-impact-delivery).

Seconds from the key press for each direction. Treat contact events as the anchors on reversals. Clear interrupted layers and reset their clocks before replay. Check rapid changes of direction, including before landing and during opening.

| Dive | Treatment |
| --- | --- |
| 0.88–1.17 | Play Trunk/Boot-00…15 once across the 1 m water surface, centered on the boots. One expanding ring with low spray, already transparent on 15. Each PNG is 1024 square. |
| 0.88–1.80 | Start Plume at the boots. Carry the clusters up past the diver in world space. Scatter singles, strongest near pocket closure at 1.25. Thin by 1.80 and fade each sprite before it expires. |
| 1.17–1.77 | Play Plunge/PNG/Sheet-00…23 once over 0.60 s. Replace the temporary inverted exit and procedural foam. Cover the entire view including the center on contact to conceal movement through the hatch. Preserve the authored alpha without a central cutout or fade-in. Last frame is clear before control at 1.78. |

| Return | Treatment |
| --- | --- |
| 0.47–1.07 | Play Exit/PNG/Sheet-00…23 once over 0.60 s. Boots emerge at 0.72. The original full splash drains into four streams. Broad sheet gone on 19, streams finished by 23, ahead of 1.10 and landing at 1.30. |
| 1.07–2.02 | Hold 23 with eight edge beads through landing. Carry that texture with the opening glass from 1.57 to 2.02. Remove on unseal or resubmersion. Trails and beads are included. Disable the older separate overlays. |
| Landing | Optional Deck-Wetness.png, linear 2048 square mask over a 2 m square centered on the 1 m opening. White reduces roughness and slightly darkens the receiving deck. Restrict to metal outside the opening. Suggested fade after the drip tail near 6 s. |

## Files

Glass matches the v03 transparent PNG specification at 2560 × 1440, straight alpha, sRGB color. Use alpha to confine live refraction. Each sequence has 24 samples including both endpoints. WebPs are review copies only. Fable owns runtime conversion and performance decisions.

Plume/Cluster-0…2 are 2048 square RGBA atlases. Read 8 × 8 cells from upper left across each row, 256 square per cell. Play once over roughly 0.9 s. Inset UVs and pad mip levels to avoid neighboring cells. Single-0…3 are individual 256 square bubbles. Pair each with its -N RGB texture as linear tangent normals, positive green down the image, blue toward viewer. Use color alpha for coverage. Vary sprite scale and lamp response while keeping highlights subdued.

Regenerate with Python and Pillow from the project root using `python Art/P01-Impact/Water/render.py plume glass trunk`. The script reads the original v03 PNGs without changing them. Review stills live in [Verification](../../../Verification/ImpactWater/). No in-game verification is implied.
