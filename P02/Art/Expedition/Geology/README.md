# Step 04 · Geology

**Step 04 archive.** [Deposits 10](../../Deposits/README.md) replaces these models in Step 05. Gathering leaves an empty divot in one rock bed. Loose ice sits directly on ice.

[Gallery](gallery.html) · [Trial inventory and route](../../../FIRST_HAUL.md)

These three families use distinct profiles in silhouette. Copper spreads into a fan, iron forms a compact cluster and carbon splits into thin plates. The dark central patch and small residual inclusions stay in the ice after pickup.

## Placement

Use Copper, Iron or Carbon as the prefix for each state. The files use metres. Align Blender +Z (glTF +Y) with the surface normal pointing into the water. The bed origin sits on the ice surface. About 7 cm extends into the ice.

- Source.glb contains both nodes. Preserve local transforms. The bed and piece use the same geometry as their separate exports.
- Depleted.glb replaces the source at its existing transform. Keep only the bed after collection.
- Loose.glb has a centered origin. Use the center offsets below when assembling the two separate assets instead of importing the source.
- Icons/copper.png, Icons/iron.png and Icons/carbon.png are 128 × 128 RGBA cutouts rendered from the loose models. Use alpha alone for silhouette clues. All occupy one cell.

| Family | Bed width × depth, cm | Loose center above surface, cm | Source relief, cm | Mass, kg |
| --- | --- | --- | --- | --- |
| Copper | 69.39 × 44.88 | 7.42 | 13.24 | 1 |
| Iron | 66.65 × 43.92 | 8.59 | 15.59 | 1.5 |
| Carbon | 71.02 × 44.07 | 6.03 | 10.46 | 0.5 |

## Reproduction and evidence

Run Blender 5.2.5 in background factory mode with Geology.py. It writes Geology.blend with all three assemblies side by side, nine GLBs with embedded textures and nine transparent 840 × 700 Cycles renders. Run Gallery.py with Python and Pillow to refresh the icons and offline gallery, then run ../galleries.py. The gallery uses relative paths and scrolls within an iframe. Its image links work without scripts.

Check.py passed for all nine binary headers, embedded images, position, normal and UV attributes, matching source and separate mesh position/index/UV buffers, dimensions, render framing and icon transparency. Local headless Chrome passed at requested widths of 390 and 1200 pixels, including image loading, horizontal fit and opening and closing all twelve previews. Engine placement, lighting, recognition under fog and gameplay verification remain with Fable.
