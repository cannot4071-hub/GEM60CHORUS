#!/usr/bin/env python3
"""Print the wet-path response of each mode in 1/3-octave bands (dB, relative to the input).

    python3 analyze.py <tag> [<tag2> ...]     # reads <tag>_0.raw, <tag>_1.raw, <tag>_2.raw

Comparing against a reference plug-in / hardware:
  1. Render ~20 s of white noise (about -23 dBFS RMS) through the reference with the chorus in
     one mode, Mix fully WET, Noise fader at minimum, and record the output.
  2. Save the input and the (left) output as a 2-column float32 .raw file named <tag>_<mode>.raw
     (mode 0 = I, 1 = II, 2 = I+II) and run this script on both tags to see the curves side by side.
Then adjust kTrebleCutHz / kTrebleCutAmount in Source/ChorusDSP.h until mode II matches.
"""
import sys
import numpy as np
from scipy.signal import welch

FS = 44100
NAMES = ["I", "II", "I+II"]
BANDS = [250, 500, 1000, 2000, 3000, 4000, 5000, 6000, 8000, 10000, 12000, 14000, 16000, 18000]


def response(path):
    a = np.fromfile(path, dtype=np.float32).reshape(-1, 2)[int(FS * 2):]   # skip start-up
    f, p_in = welch(a[:, 0], FS, nperseg=8192)
    _, p_out = welch(a[:, 1], FS, nperseg=8192)
    return f, 10 * np.log10(p_out / p_in + 1e-20)


def band(f, db, fc):
    m = (f >= fc / 2 ** (1 / 6)) & (f < fc * 2 ** (1 / 6))
    return 10 * np.log10(np.mean(10 ** (db[m] / 10)))


def main(tags):
    cols = [response(f"{t}_{m}.raw") for t in tags for m in range(3)]
    print("%-6s" % "Hz" + "".join("%14s" % f"{n} {t}" for t in tags for n in NAMES))
    for b in BANDS:
        print("%-6d" % b + "".join("%14.1f" % band(f, db, b) for f, db in cols))


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    main(sys.argv[1:])
