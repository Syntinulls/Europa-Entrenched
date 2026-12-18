# Panel Meter · production glyph masks

[Proof](Proof.png) · [White RGBA atlas](PanelMeter.png) · [Metrics](Metrics.csv) · [Offline art source](Atlas.py)

The 2048 × 2048 PNG stores coverage in straight alpha. Read only alpha, tint once, then apply the selected phosphor and raster treatment. Each CSV row identifies a face and decimal Unicode code point. The sample rectangle starts at Left, Top in pixels from the upper left. Width and Height exclude the padding. Advance includes side space. Use the line top as the vertical origin.

- **Panel** covers 56 characters including space. Use uppercase ASCII, straight apostrophes and the regular 2 in O2. The original [lettering](../../Letters.py) uses a 188 × 200 cell. For a cap height of 40 px, the ordinary advance is 37.6 px. Narrow the cell to the specified advance on constrained lines. For a reversed label, the lit block extends 0.135 cap heights to either side and 0.165 above and below. Knock the glyph out of that block.
- **Clock** covers ten digits and a colon. Use the native dimensions on the 1080 × 336 countdown face. Begin at (40,136) and advance 145 pixels for each digit and 68 for each colon. Keep the complete HH:MM:SS field fixed, including leading zeroes.

The atlas carries original Europa artwork and uses no external fonts. The four clock states reassemble pixel-for-pixel against [the approved drawing](../../Studies.py) at full mask strength before tint and phosphor. Digits 6–9 extend the same segment design to support a live timer. The proof sheet is for review only. Test small moving readings in the engine.
