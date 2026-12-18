# Step 03 · Emergency stores

[Open locker](Interior.png) · [Item sheet](Sheet.png) · [Trial inventory](../../../FIRST_HAUL.md#locker-and-handling)

**Locker.glb** aligns with Bays-R2 in the Revision 3 cabin at the same scene origin. Keep the Cradle fixed. Preserve each removable node and its individual transform. Change visibility only after a transfer succeeds. Do not duplicate these eight item instances when showing hand or worn equipment.

| Node | Icon under Icons | Count | Cells per item | kg each |
| --- | --- | --- | --- | --- |
| Lamp | lamp.png | 1 | 1 × 2 | 1 |
| Scanner | scanner.png | 1 | 1 × 2 | 1 |
| Tank | tank.png | 1 | 2 × 3 | 5 |
| Meal_1 to Meal_3 | food.png | 3 | 1 × 1 | 0.5 |
| Water | water.png | 1 | 1 × 1 | 0.5 |
| Kit | kit.png | 1 | 2 × 1 | 1 |

The same cylinder silhouette represents the attached and spare tanks. Track volumes separately in the interface. Use the transparent 400 px cutouts cropped to visible bounds with proportions preserved. The food packets stand spine first in their individual dividers.

**Scanner.glb** is a separate grip-space export for the equipped pose. Attach using the lamp grip, Blender +Y toward the two probes and +Z toward the small waveform display. Probe centers sit 193 mm ahead of the grip and 25 mm either side of center. Supply the subdued inspection light separately. Use the existing held lamp for illumination.

**Art source.** Locker.blend contains the packed insert and all supplies. Run Blender 5.2 in background with Stores.py to rebuild from P02 carryover finishes and lamp plus the Step 02 bay for the context render. Sheet.png is an overview of the six cutouts. The GLB exporter logged a shared sampler warning for layered carryover textures. Compare metal and ochre wear on import.

**Checks.** Blender triangle overlap tests found no intersections between the final insert parts, supplies, surrounding shell and fully open door at −0.76 m travel. The stock remains behind the door plane. The insert and handheld GLBs contain nine and one mesh nodes respectively. Check the door sweep, item transfers, loaded appearance and actual lighting in Unreal.
