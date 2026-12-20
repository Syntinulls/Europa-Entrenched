# Step 05 · Deposits 10

[Director review](../../Reports/Step-05/index.html#deposits) · [Dimensions and offsets](Dimensions.csv)

## Placement for Fable

Use one BedA/B/C and one Copper, Iron or Carbon A/B/C, selected independently per deposit and kept stable through gathering. IceA/B/C replace loose ice and need no extra rock. The example with ice shows fit only. Preserve existing inventory icons and item identities. Step 04 exports remain for the earlier prototype.

- Metres, Blender Z up (glTF +Y). Point up into the water. Place the bed origin on the ice surface. Use native dimensions, removing the earlier enlargement and stretch. Bury the root while keeping the center clear. No separate pocket, crumbs or small bed.
- The entire 48.5 cm mineral including its flared base comes away at pickup. The flat divot floor is 0.39 m along the bed normal with a 0.15 m radius. Center the sample on that axis at 0.378 m plus its OriginAboveBase_m from Dimensions.csv, embedding the lowest 12 mm. Rotate around this axis freely. On loose ice use the local surface in place of the divot floor.
- Remove only the sample on collection. Verify ceiling exposure, access, visibility under the lamp and targeting in game. No collision change specified.

## Reproduction

Run Deposits.py then Pairs.py with Blender 5.2.5 in background factory mode. The first generates the editable lineup, individual GLBs with embedded grain, dimensions and isolated renders. The second renders full assemblies and close views. Run Python Check.py with Pillow for GLB bounds, mineral coverage, framing and the overview. Crystal clusters contain intersecting closed components. Each rock is one continuous closed mesh.
