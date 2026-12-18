# Visor lens concepts for the director (18 December, 11:14 note). Draws each proposed look on flat captures of the Step 02 package, so the
# variants can be compared before any of them is built. Nothing here is engine code. Run with a Python that has numpy and Pillow:
#   <blender>/5.2/python/bin/python.exe -B P02/Verification/Step-02/LensConcepts/concept.py
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
P02 = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
SHOTS = os.path.join(P02, "Builds", "Prototype02-Step02", "Windows", "EuropaP02", "Saved", "Screenshots", "Windows")
W, H = 1280, 720
INSET, RADIUS = 12.0, 96.0          # the rim's inner outline as measured on the captures: a rounded rectangle

yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
PX, PY = xx + .5 - W / 2, yy + .5 - H / 2


def load(name):
    return np.asarray(Image.open(os.path.join(SHOTS, name)).convert("RGB"), np.float32) / 255


def rim(px, py):
    """How far a place lies beyond the rim's inner outline in pixels (negative inside), and the way straight out through it."""
    bx, by = W / 2 - INSET - RADIUS, H / 2 - INSET - RADIUS
    qx, qy = np.abs(px) - bx, np.abs(py) - by
    ox, oy = np.maximum(qx, 0), np.maximum(qy, 0)
    far = np.hypot(ox, oy)
    sd = far + np.minimum(np.maximum(qx, qy), 0) - RADIUS
    corner = far > 1e-4
    nx = np.where(corner, ox / np.maximum(far, 1e-4), (qx >= qy).astype(np.float32))
    ny = np.where(corner, oy / np.maximum(far, 1e-4), (qx < qy).astype(np.float32))
    return sd, nx * np.sign(px), ny * np.sign(py)


SD, NX, NY = rim(PX, PY)
DEPTH = -SD                          # pixels inward from the rim


def box(a, r):
    """Mean over 2r+1 pixels each way."""
    for axis in (0, 1):
        pad = [(0, 0)] * a.ndim
        pad[axis] = (r + 1, r)
        c = np.cumsum(np.pad(a, pad, mode="edge"), axis=axis, dtype=np.float64)
        n = a.shape[axis]
        hi = np.take(c, np.arange(2 * r + 1, 2 * r + 1 + n), axis=axis)
        lo = np.take(c, np.arange(0, n), axis=axis)
        a = ((hi - lo) / (2 * r + 1)).astype(np.float32)
    return a


def blur(a, r):
    return box(box(box(a, r), r), r) if r > 0 else a


def sample(img, spx, spy):
    """The picture at places given from its middle in pixels. Beyond the rim it is carried on, folded back on itself."""
    if callable(img):
        return img(spx, spy)
    sd, nx, ny = rim(spx, spy)
    over = np.maximum(sd + 3, 0)
    spx, spy = spx - 2 * over * nx, spy - 2 * over * ny
    fx = np.clip(spx + W / 2 - .5, 0, W - 1.001)
    fy = np.clip(spy + H / 2 - .5, 0, H - 1.001)
    x0, y0 = fx.astype(np.int32), fy.astype(np.int32)
    ax, ay = (fx - x0)[..., None], (fy - y0)[..., None]
    return (img[y0, x0] * (1 - ax) + img[y0, x0 + 1] * ax) * (1 - ay) + (img[y0 + 1, x0] * (1 - ax) + img[y0 + 1, x0 + 1] * ax) * ay


def split(shot):
    """Takes the green readings off the capture, so the view behind them can be bent without them."""
    r, g, b = shot[..., 0], shot[..., 1], shot[..., 2]
    ink = ((g > .2) & (g > 1.3 * r) & (g > 1.1 * b)).astype(np.float32)
    ink = (box(ink, 2) > .02).astype(np.float32)
    keep = 1 - ink
    filled = shot
    for r_ in (4, 10, 24):
        den = blur(keep, r_)[..., None]
        num = blur(shot * keep[..., None], r_)
        guess = num / np.maximum(den, 1e-3)
        filled = np.where((den > .05), guess, filled) if r_ == 4 else np.where((den > .05) & (done < .5)[..., None], guess, filled)
        done = np.maximum((den[..., 0] > .05).astype(np.float32), done) if r_ != 4 else (den[..., 0] > .05).astype(np.float32)
    world = shot * keep[..., None] + filled * ink[..., None]
    return world, np.clip(blur(ink, 1), 0, 1)[..., None]


def band(width):
    """0 where the band begins, 1 at the rim."""
    return np.clip(1 - DEPTH / width, 0, 1)


def look(shot, dome=0.0, power=6, reach=0.0, width=40.0, fringe=0.0, split_px=0.0, soft=0.0, sheen=0.0, dusk=0.0, cue=None, readings=True):
    """One variant.
    dome, power: a smooth bend growing with a high power of the distance from the middle (share of the half width drawn in at the rim).
    reach, width: a band along the rim that takes its picture from up to reach pixels further out, growing smoothly from nothing.
    fringe: how far red and blue part from green, as a share of the bend. split_px: the same in pixels, for glass that bends nothing.
    soft: share of blur at the rim. sheen: light caught by the turn of the glass. dusk: light lost there. cue: width of those three.
    """
    world, ink = split(shot) if readings else (shot, None)
    if callable(shot):
        shot = shot(PX, PY)
    cue = cue or width
    a, b = W / 2 - INSET, H / 2 - INSET
    rho = (np.abs(PX / a) ** 6 + np.abs(PY / b) ** 6) ** (1 / 6)
    zoom = 1 / (1 + dome) - 1
    bend = dome * rho ** power / (1 + dome)
    e = band(width) ** 2
    c = band(cue) ** 2
    glow = band(cue * 1.6) ** 1.6                        # light on the glass reaches further in than the bend does
    out = np.empty_like(shot)
    for ch, s in ((0, -1.0), (1, 0.0), (2, 1.0)):
        k = zoom + bend * (1 + fringe * s)
        d = reach * e * (1 + fringe * s) + split_px * c * s
        out[..., ch] = sample(world, PX * (1 + k) + NX * d, PY * (1 + k) + NY * d)[..., ch]
    if soft:
        out += (blur(out, 2) - out) * (soft * c)[..., None]
    if dusk:
        out *= (1 - dusk * glow)[..., None]
    if sheen:
        lit = .3 + .7 * np.clip(NX * -.45 + NY * -.89, 0, 1)
        out += (sheen * glow * lit)[..., None] * np.array([.55, .78, .9], np.float32)
    if ink is not None:
        out = out * (1 - ink) + shot * ink
    frame = np.clip((SD + 1.5) / 2, 0, 1)[..., None]      # the rim itself stays as captured
    return np.clip(out * (1 - frame) + shot * frame, 0, 1)


def grid(spx, spy):
    """A square grid with slanted lines that goes on beyond the view, so the diagram needs no folded picture."""
    def near(v, step):
        return np.clip(1.3 - np.abs((v + step / 2) % step - step / 2), 0, 1)
    line = np.maximum(near(spx, 20), near(spy, 20))
    slant = near((spx + spy) * .7071, 56)
    return .04 + line[..., None] * np.array([.2, .5, .46], np.float32) + slant[..., None] * np.array([.7, .55, .25], np.float32)


VARIANTS = [
    ("Flat", "Flat glass, for comparison", {}),
    ("A-Dome", "A · Dome: a smooth bulge, no line, strongest at the rim", dict(dome=.06, power=6, fringe=.03, sheen=.1, dusk=.15, cue=60)),
    ("B-GlassRim", "B · Glass rim: a thin band where the glass turns, soft onset", dict(reach=36, width=50, fringe=.1, soft=.5, sheen=.16, dusk=.3)),
    ("C-FlatWorld", "C · Flat world: nothing bends, the rim catches light and colour", dict(split_px=1.8, soft=.7, sheen=.24, dusk=.4, cue=44)),
    ("D-DomeAndRim", "D · A and B together at about half strength each", dict(dome=.035, power=5, reach=20, width=40, fringe=.1, soft=.4, sheen=.14, dusk=.25)),
]


def font(size):
    for name in ("segoeui.ttf", "arial.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            pass
    return ImageFont.load_default()


def picture(a):
    return Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8))


def lifted(im):
    """Shadows raised for the detail sheets only, so the bend can be seen on a bright desk."""
    return im.point(lambda v: int((v / 255) ** .7 * 255))


def sheet(rows, crops, scale, path, note):
    f, small = font(22), font(15)
    cw = sum(int((c[2] - c[0]) * scale) for c in crops) + 12 * (len(crops) - 1)
    ch = int((crops[0][3] - crops[0][1]) * scale)
    out = Image.new("RGB", (cw + 48, 24 + len(rows) * (ch + 46) + 34), (14, 17, 20))
    d = ImageDraw.Draw(out)
    y = 16
    for label, im in rows:
        d.text((24, y), label, font=f, fill=(222, 230, 232))
        x = 24
        for c in crops:
            part = lifted(im.crop(c)).resize((int((c[2] - c[0]) * scale), ch), Image.LANCZOS)
            out.paste(part, (x, y + 32))
            x += part.width + 12
        y += ch + 46
    d.text((24, y + 2), note, font=small, fill=(150, 164, 168))
    out.save(path, quality=90)


def main():
    scenes = {"hatch": load("P02-L4-pod-flat.png"), "water": load("P02-L2-water-flat.png")}
    now = Image.open(os.path.join(SHOTS, "P02-L3-pod-curved.png")).convert("RGB")
    made = {}
    for scene, shot in scenes.items():
        for key, title, v in VARIANTS:
            im = picture(look(shot, **v))
            made[scene, key] = im
            if key != "Flat" or scene == "hatch":
                im.save(os.path.join(HERE, f"{key}-{scene}.webp"), quality=92)
    rows = [(t, picture(look(grid, readings=False, **{k: x for k, x in v.items() if k in ("dome", "power", "reach", "width")}))) for key, t, v in VARIANTS[1:]]
    sheet(rows, [(0, 0, 640, 360)], 1.5, os.path.join(HERE, "Sheet-grid.webp"), "Upper left quarter of the view, enlarged 1.5 times. A square grid behind the glass shows where each variant moves the picture.")
    rows = [("Hard-edged band, 90 px (the package captured at 11:05)", now)] + [(t, made["hatch", key]) for key, t, v in VARIANTS]
    note = "Left: upper left corner. Right: lower right corner. Enlarged 1.5 times, shadows raised for viewing. Drawn on a flat capture, not built."
    sheet(rows, [(0, 0, 440, 250), (840, 470, 1280, 720)], 1.5, os.path.join(HERE, "Sheet-hatch.webp"), note)
    rows = [(t, made["water", key]) for key, t, v in VARIANTS]
    sheet(rows, [(0, 0, 440, 250), (840, 470, 1280, 720)], 1.5, os.path.join(HERE, "Sheet-water.webp"), note)
    print("written to", HERE)


if __name__ == "__main__":
    main()
