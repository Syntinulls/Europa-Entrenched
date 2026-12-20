# Step 04 · Expedition 01

**Step 04 archive.** The [Step 05 route](../../FIRST_HAUL.md#authored-supply-route) and [Deposits 10](../Deposits/README.md) supersede the placements and geology below.

For Fable · [Import list](Import.csv) relative to this directory. Regenerate with manifest.py. Reuse [the scanner](../Equipment/Stores/Scanner.glb) with its grip, teal inspection light and left-hand reach. Keep the reticle, scan ray and pickup ray at optical center before and after visor projection. Test flat and curved modes, FOV and resize in play.

## Ceiling route

[Chart](Route/Chart.png) · hatch-relative trial layout in metres. Adapt to the shelf and beacon cutoff. Blender +Y forward, +X right, +Z up. All four origins sit on the underside of existing ice, roots overlap above zero. Preserve the gap. Collide individual large teeth only. A single enclosing hull blocks the route. Seat sources against exposed ice down the center, stagger longitudinally at 0.55 m or more along the short bed axis or 0.80 m across the wide axis, facing the swimmer. Keep a clear approach from either side.

| GLB | Forward | Right | Center half gap | Lowest Z | Stock |
| --- | ---: | ---: | ---: | ---: | --- |
| Practice | 10 | 0 | 0.482 | -0.39 | 1 copper, 1 iron and four loose ice samples beside seam |
| Ridge | 28 | 0 | 1.533 | -3.17 | 2 copper, 2 iron |
| Band | 68 | -9 | 1.072 | -1.86 | 3 carbon, 1 iron |
| Spur | 74 | 18 | 0.746 | -1.78 | 1 copper, 1 iron, 2 carbon |

Descending fins open toward the swimmer. The longer wall switches sides on return. Follow the pod trace through the cleft before lamps appear. No floor, hostile silhouette, regrowth or continuous light trail. Verify actual travel and lamp cutoff after placement. First three stops give 3 copper, 4 iron and 3 carbon. The target 2 of each plus four ice weighs 8 kg before tools.

## Identification

Use Geology icons with COPPER ORE, IRON ORE and CARBON-RICH ROCK. Unknown pieces show outline only. Same knowledge for carried and embedded samples. Show HOLD LMB TO SCAN with progress at 62% screen height, then SCAN COMPLETE over icon and name. Inventory-style bold sans, centered, 20 and 28 px at 1080p, scale to fit. Keep aim clear. Thin #60F4FF fan from the center of the handle, bright contact line, translucent cyan rim and close horizontal lines over revealed facets. One pass over the full scan. Use the same normalized progress for the illuminated contact line, fan endpoint and reveal boundary. No independent oscillation. Render the fan behind the scanner body. Fade both sides continuously to zero, spread light gently toward the grip and clip the bright leading edge to intersected surfaces only. Include gaps between crystal blades. No floating corners. Preserve surface shading. Hold 2 s loose to 4 s for large sources. Drain quickly on interruption. Flash whole target once at completion and fade. Reacquiring a known type shows ALREADY DISCOVERED over icon and name with one dim pulse on entry. No second scan or reward.

Audio is mono 48 kHz 24-bit PCM. Loop the two-second ScanLoop and fade it up and down over 35 ms during active scanning. Start ScanComplete once on discovery. Play quiet Pickup once on transfer with the existing left-hand reach, never on refusal. Duck under safety alerts. No new cue for a known type.

[Display metrics](Displays/Fields.csv) · use Sharp masks and Damage overlay. Only show enabled repairs when functional. Preserve 05 and 09 transaction boundaries.

See [geology placement](Geology/README.md) and [display integration](Displays/README.md). Use Ice/IceLoose.glb and Ice/ice.png for ICE SAMPLE. The four pieces are loose, with no residual bed.

## Reproduction

Run inclusions.py with Pillow, then glacier.py with Blender 5.2 for the 2048² color, normal and packed roughness maps. Use Blender 5.2 in a factory background session with route.py for the route and loose ice. Run chart.py and sound.py with Python and Pillow. After regenerating standalone galleries run galleries.py for the local report, then manifest.py for the import list. Run Reports/Step-04/check.py with the local Chrome installation to check the manifest and regenerate Scan.png.

