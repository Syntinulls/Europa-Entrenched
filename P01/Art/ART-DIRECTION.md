# Europa: Entrenched · Visual direction

**D07a · 15 December 2026** · The director selected semi-realism across the game. The approved images set the overall look of the world, equipment and lighting. The production notes below describe the first visual tests.

## Industrial construction

Design each device around the crew who install, operate and repair it. Picture someone in thick gloves changing a filter in a cramped pod. Where do they brace a hand? Which fasteners can they reach? Can they lift the cover clear of the pipework? Those answers should shape the model.

Use folded plate, replaceable guards, clamped hoses, coarse grips and accessible fixings. Give safety paint a job such as identifying a hatch edge in failing light. Keep broad panels quiet. Concentrate moderate wear on raised corners, boot paths, grips and tool contact points. Let protected enamel survive and keep instrument faces readable. The crew maintained this equipment before the accident.

**Approved reference for player technology · 15 December 2026.** Use the second pass in the [Blender comparison](P01-Gallery.html) for the player's tools, suit hardware, instruments, vehicles and built structures. Carry the construction principles into advanced equipment even as its engineering improves. Match wear to each object's history. A freshly fabricated tool should still look built for a work site.

Terrain models and textures, flora and fauna will receive separate art passes as their designs mature. The industrial finish applies to manufactured equipment.

## Under the ice

![Approved underwater reference](Visor-P01-v01.png)

The first read is the edge of the ice in the lamp beam. The second is the distant point of warm light. Give the eye very little else to measure the ocean by. Preserve the broad dark space between these features.

- **Water.** Start near black with a trace of blue-green. Lose contrast, saturation and fine detail with distance. Let the far edge of the ice dissolve into the water. Keep the seabed invisible from the pod.
- **Fog.** Make the thickness of the water visible where light travels through it. A weak blue-grey veil catches the beam, then fades back to black. A few nearby suspended grains catch bright highlights. Avoid an evenly luminous blue background, a hard cone edge or a wall of fog at a fixed distance.
- **Ice.** Build overlapping fracture planes, cloudy inclusions and chipped edges at different scales. Let thin lips pick up muted cyan while thick recesses stay dark. Break the silhouette with large shelves first. Reserve hairline cracks and trapped grit for a close pass.
- **Equipment.** Keep the glove seams, casing bevels and edge of the cuff just readable in reflected light. Let the lamp housing retain its worn yellow paint at arm's length. Light the monitor face separately from the shell. Check both with the lamp off. Do not increase ambient ocean brightness to rescue a foreground prop.
- **Bioluminescence.** Keep early life faint and isolated. Later biomes can introduce richer color through visible organisms while retaining the same loss of detail through water.

## Inside the pod

![Approved cabin and wrist reference](Wrist-P01-v01.png)

Warm pools of light pick out the handrail, hatch mechanism and instrument faces. The window stays almost black. Carry the same glove and cuff across the threshold so the change of light is unmistakable.

Early near-future engineering should feel serviceable with gloved hands. Give each object a readable assembly order. A shell meets a gasket, the bezel protects recessed glass and fasteners hold the parts together. Place wear where objects meet, hands grip and tools slip. Leave protected paint intact.

| Material | Close-range cues | What should survive in dim light |
| --- | --- | --- |
| Painted metal | Chipped ochre enamel, exposed metal at corners, varying roughness | Broad planes and narrow bevel highlights |
| Rubber and fabric | Seals, compressed folds, reinforced stitching, wet patches | Soft highlights distinct from metal |
| Glass | Recessed edge, sparse scratches, droplets after surfacing | A narrow reflection clear of the characters |
| Instruments | Monochrome green phosphor, fixed scanlines, soft bleed around all lit marks | Sharp digit cores, distinctive fault symbols and a visible physical housing |

### Palette for the first lighting study

These suggested colors describe the intended screen image. Tune against the two approved references at gameplay exposure. They are not measured samples or fixed material values.

| Role | Starting swatch |
| --- | --- |
| Unlit water | `#02070A` |
| Scattered light in water | `#102833` |
| Fractured ice in the beam | `#7298AC` |
| Charcoal rubber | `#202326` |
| Worn equipment ochre | `#A56D21` |
| Cabin practical light | `#F2B96C` |
| Instrument phosphor | `#65F477` |

**P01-B material trial.** [Ochre enamel base color v01](Textures/P01-Ochre-Enamel-BaseColor-v01.png) is a 1254 × 1254 sRGB study for roughly 22 cm of painted lamp housing. Place the largest uninterrupted section on the upper casing. Keep seams under the grip or gasket. Compare the result under the cabin light and in cool reflected light before extending it to other equipment. UV fit, roughness, normal detail and localized edge wear still need a mesh pass.

## First visual comparison · P01-A, P01-B and P01-D

First Sound remains a useful technical comparison. Its mesh detail, surface treatment, palette and water clarity are superseded. Flat colors are temporary aids for testing clearance and movement. Judge the look with one finished foreground prop, one section of fractured ice and one lit cabin corner before producing the remaining kit.

| View | Compare at the same camera position | Pass when |
| --- | --- | --- |
| Under the hatch | Lamp off, then on | The strobe stays local. The beam reveals the shelf and suspended material without revealing the floor. |
| Along the ice | Near fracture, receding shelf and open water in one frame | Foreground texture is crisp. The shelf loses contrast gradually and disappears before a visible cutoff. |
| Wrist raised underwater | Screen on, lamp off, then a slow turn | The glove, shell and glass separate visually. Text stays legible without a glowing silhouette. |
| Wrist raised in cabin | Same pose after entry | Warm light reveals paint, fabric and wear. The screen remains green and the viewport stays dark. |
| Rapid turn | Sweep the lamp across the ice and back | No lingering bright trail, abrupt fog boundary or exposure surge reveals distant terrain. |

GPT owns composition, material direction and visual review. Fable owns rendering integration and performance checks. Record comparisons with the build, quality setting, camera location and lamp state. Recheck the lowest supported quality for the same visibility limits.
