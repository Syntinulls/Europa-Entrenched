"""Step 06 refill, director revision 2. Run with Python 3 from any folder.

Offline review only. No sample inputs, third-party libraries or game writes.
"""

from array import array
from hashlib import sha256
from math import cos, exp, log10, pi, sin, sqrt, tau
from pathlib import Path
from random import Random
import sys
import wave

ROOT = Path(__file__).resolve().parent
P02 = ROOT.parents[2]
REVIEW = P02 / "Reports/Step-06/refill"
RATE = 48000


def ramp(x):
    return .5 - .5 * cos(pi * min(1, max(0, x)))


def rms(x):
    return sqrt(sum(v * v for v in x) / len(x))


def level(x, peak):
    gain = peak / max(map(abs, x))
    return [v * gain for v in x]


def remove_dc(x):
    # Remove the slow pressure offset before joining the continuous air.
    low = 0.
    mix = 1 - exp(-tau * 28 / RATE)
    for i, v in enumerate(x):
        low += mix * (v - low)
        x[i] -= low
    return x


def band(source, center, width):
    """Bandpass biquad. Warm the filter on the preceding 0.25 s of the cycle."""
    omega = tau * center / RATE
    alpha = sin(omega) * width / (2 * center)
    b = alpha / (1 + alpha)
    a1 = 2 * cos(omega) / (1 + alpha)
    a2 = (alpha - 1) / (1 + alpha)
    y1 = y2 = 0.
    output = []
    for i in range(-RATE // 4, len(source)):
        y = b * (source[i] - source[i - 2]) + a1 * y1 + a2 * y2
        y1, y2 = y, y1
        if i >= 0:
            output.append(y)
    return output


def leak():
    rng = Random(63292)
    n = 6 * RATE
    noise = [rng.uniform(-1, 1) for _ in range(n)]
    # Three scales of turbulence in a pipe, valve throat and jet. Each has
    # independent slow movement with integer cycles across the full buffer.
    out = [0.] * n
    for freq, width, amount, motion in [(490, 380, .46, 5), (1740, 930, .74, 2),
                                        (4160, 2650, .66, 7), (6730, 2190, .28, 3)]:
        part = band(noise, freq, width)
        gain = amount / rms(part)
        for i, v in enumerate(part):
            phase = tau * i / n
            drift = .09 * sin(motion * phase) + .04 * cos((motion + 12) * phase)
            out[i] += gain * v * (1 + drift)
    out = level(out, .053)
    # Pick a quiet crossing without altering the samples or fading at the seam.
    k = min(range(1, n), key=lambda i: abs(out[i]) + abs(out[i - 1]))
    return out[k:] + out[:k]


def contact(t, pitch):
    if t < 0:
        return 0.
    # Metal valve body, retaining spring and fine seat ring.
    return ramp(t / .00065) * sum(
        amp * sin(tau * f * pitch * t) * exp(-decay * t)
        for f, amp, decay in [(296, .78, 74), (892, .61, 38), (2143, .4, 26),
                              (3512, .27, 48), (5840, .2, 92)])


def compression(air):
    n = round(RATE * .36)
    low = band(air, 740, 560)
    piston = []
    for i in range(n):
        t = i / RATE
        stroke = ramp(t / .025) * (1 - ramp((t - .069) / .19))
        phase = tau * (92 * t + 370 * t**2)
        puff = 36 * low[i] + 3 * air[i]
        body = .19 * sin(phase) + .072 * sin(2 * phase + .24)
        piston.append(stroke * (body + puff) + .38 * contact(t - .005, .69))
    # The last 60 ms continue into sample zero of the leak.
    return [v * (1 - ramp((i / RATE - .26) / .04)) + air[i - n] * ramp(i / RATE / .14)
            for i, v in enumerate(level(remove_dc(piston), .135))]


def release(air):
    n = round(RATE * 1.08)
    snap = []
    for i in range(n):
        t = i / RATE
        seat = contact(t - .002, 1) + .54 * contact(t - .018, 1.29)
        bite = air[i] * 50 * exp(-180 * t) * ramp(t / .001)
        snap.append((seat + bite) * (1 - ramp((t - .105) / .04)))
    out = [v + air[i] * (1 - ramp(i / RATE / .009)) for i, v in enumerate(level(remove_dc(snap), .14))]
    # A short low pickup, then Fab Ready's fifth in a longer answering rhythm.
    for at, hz, amp, decay in [(.142, 391.5, .071, 15), (.227, 522, .086, 8.7),
                               (.406, 783, .078, 6.9)]:
        start = round(at * RATE)
        for i in range(start, n):
            u = (i - start) / RATE
            phase = tau * hz * u
            bell = sin(phase) + .09 * exp(-18 * u) * sin(phase * 2.012)
            out[i] += bell * amp * exp(-decay * u) * ramp(u / .004) * ramp((n - 1 - i) / (.05 * RATE))
    return out


def render(path, samples):
    assert max(map(abs, samples)) < .2
    data = array("h", (round(v * 32767) for v in samples))
    if sys.byteorder == "big":
        data.byteswap()
    with wave.open(str(path), "wb") as f:
        f.setparams((1, 2, RATE, 0, "NONE", "NONE"))
        f.writeframes(data.tobytes())


def read(path):
    with wave.open(str(path), "rb") as f:
        assert f.getparams()[:3] == (1, 2, RATE) and f.getcomptype() == "NONE"
        data = array("h", f.readframes(f.getnframes()))
        assert len(data) == f.getnframes()
    if sys.byteorder == "big":
        data.byteswap()
    return data


def db(value):
    return 20 * log10(value / 32768)


def check(paths):
    start, loop, end, preview = clips = [read(p) for p in paths]
    assert preview == start + loop + loop + end
    assert start[0] == end[-1] == 0
    assert start[-1] == loop[-1] and end[0] == loop[0]
    assert abs(loop[0] - loop[-1]) <= 8
    levels = [db(rms(loop[i:i + 4800])) for i in range(0, len(loop), 4800)]
    assert max(levels) - min(levels) < 4
    lines = [
        "# Refill audio · director revision 2",
        "",
        "Review only. All four files passed mono, 48 kHz and 16-bit PCM checks.",
        "The preview joins Start, two full Loop passes and End at unity gain.",
        "The three joins occur at 0.36, 6.36 and 12.36 seconds. The preview matches",
        "the decoded masters sample for sample. Start and End have silent outer edges.",
        "",
        "| File | Frames | Seconds | Peak dBFS | RMS dBFS | DC in PCM units |",
        "|---|---:|---:|---:|---:|---:|",
    ]
    for path, clip in zip(paths, clips):
        peak = db(max(map(abs, clip)))
        dc = sum(clip) / len(clip)
        assert peak < -14 and abs(dc) < 2
        lines.append(f"| {path.name} | {len(clip)} | {len(clip)/RATE:.2f} | {peak:.2f} | "
                     f"{db(rms(clip)):.2f} | {dc:.3f} |")
    lines.extend([
        "",
        f"All three joins cross from {loop[-1]} to {loop[0]} in signed PCM units.",
        f"Loop RMS in 100 ms windows ranges from {min(levels):.2f} to {max(levels):.2f} dBFS.",
        "The leak repeats without a fade. For a mid-loop cutoff, fade the outgoing",
        "air over 9 ms under the snap. Keep the masters at their relative levels.",
        "",
        "The valve closes immediately. The completion sound begins 142 ms later.",
        "A low 391.5 Hz pickup leads into the fabricator's 522 and 783 Hz notes.",
        "All three sounds use original synthesis. The review has no game mix or spatial processing.",
        "",
        "Rebuild from the workspace root with `python -B P02/Art/Filtration/Refill/Refill.py`.",
        "The SHA-256 manifest uses paths relative to P02.",
    ])
    (REVIEW / "QA.md").write_bytes(("\n".join(lines) + "\n").encode())
    files = paths + [REVIEW / "QA.md", Path(__file__).resolve()]
    hashes = "".join(f"{sha256(p.read_bytes()).hexdigest()}  {p.relative_to(P02).as_posix()}\n" for p in files)
    (ROOT / "SHA256.txt").write_bytes(hashes.encode())


if __name__ == "__main__":
    REVIEW.mkdir(parents=True, exist_ok=True)
    loop = leak()
    start = compression(loop)
    end = release(loop)
    paths = [ROOT / f"Refill_{name}.wav" for name in ("Start", "Loop", "End")]
    paths.append(REVIEW / "Refill_Preview.wav")
    for path, signal in zip(paths, [start, loop, end, start + loop + loop + end]):
        render(path, signal)
    check(paths)
