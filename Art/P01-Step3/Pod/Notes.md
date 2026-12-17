# P01-A · Identification plate

[Original and revised paint at native resolution](Compare.png) · [Revised plate](Plate.png) · [Pod with embedded plate](Pod.glb)

The ER / 07 marking keeps the original lettering, border, registration and colors under subdued wear. Scattered clusters cut through the stencil. Diagonal scoring carries across the substrate and paint. The worn rim takes more damage than the center. The existing [equipment tag](tag-study.png) informed the scale of the edge wear.

For review, inspect the full-size crop and then the mark at approach distance. After approval Fable can refresh the Plate base color on Panel_Plate from the 1024 × 256 sRGB PNG or the embedded version. Both contain identical PNG bytes. Keep the live displays, hatch tracks and glazing as integrated. Verify legibility under the lamp and on approach through the current water. No runtime review yet.

[Source](wear.py) uses Python 3.13 and Pillow 12.1 or newer, with the project’s Plex font and original [P01-Final pod files](../../P01-Final/Pod/). The deterministic pass removes more than half the pigment at 21.57% of originally painted pixels including the rim. The script checks the original embedded pixels against the prior PNG, the output against the new PNG, and all GLB buffer view payloads against the original. Only view 825 of 2,323 changes. Geometry, materials, animation and other image data are preserved.
