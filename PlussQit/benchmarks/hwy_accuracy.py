"""Measures the error, in ULPs (units in the last place), of the Highway vector maths functions and of the C library against a
high-precision reference, from the files hwy_accuracy writes. float32 results use a float64 reference (its own error is a
billionth of a float32 ULP); float64 results use mpmath at 60 digits.
Usage: hwy_accuracy.py <folder> [--f64-sample N]
Prints one line per function, type and region: the largest and the 99.9th-percentile error of Highway and of libm, how many
results Highway gets wrong by more than 4 ULP, and for the special-value region every input where Highway and libm disagree."""
import math
import sys
from pathlib import Path

import numpy as np

folder = Path(sys.argv[1])
sample = 8000
if "--f64-sample" in sys.argv:
    sample = int(sys.argv[sys.argv.index("--f64-sample") + 1])

import mpmath

mpmath.mp.dps = 60

F = {
    "exp": mpmath.exp, "exp2": lambda x: mpmath.power(2, x), "expm1": mpmath.expm1, "log": mpmath.log,
    "log2": lambda x: mpmath.log(x, 2), "log10": mpmath.log10, "log1p": mpmath.log1p, "sin": mpmath.sin,
    "cos": mpmath.cos, "tanh": mpmath.tanh, "sinh": mpmath.sinh,
}
NP = {
    "exp": np.exp, "exp2": np.exp2, "expm1": np.expm1, "log": np.log, "log2": np.log2, "log10": np.log10,
    "log1p": np.log1p, "sin": np.sin, "cos": np.cos, "tanh": np.tanh, "sinh": np.sinh,
}


WORST = []


def ulp_f32(ref64, got32):
    """Error in float32 ULPs of got32 against the float64 reference ref64 (arrays)."""
    ref32 = ref64.astype(np.float32)
    spacing = np.spacing(np.abs(ref32)).astype(np.float64)
    # Past the float32 range or at zero the spacing is not informative; use the smallest step.
    spacing = np.where(spacing == 0, 2.0 ** -149, spacing)
    with np.errstate(invalid="ignore", over="ignore"):
        err = np.abs(got32.astype(np.float64) - ref64) / spacing
    return err


def classify(x, got, ref_is_nan, ref_inf):
    return None


def f32_region(fn, x, h, l, s):
    xd = x.astype(np.float64)
    with np.errstate(all="ignore"):
        ref = NP[fn](xd)
    ok = np.isfinite(ref) & (np.abs(ref) <= np.finfo(np.float32).max)  # in range of the result type
    out = {}
    for name, got in (("hwy", h), ("libm", l), ("ship", s)):
        err = ulp_f32(ref[ok], got[ok])
        bad = ~np.isfinite(got[ok])  # a finite answer is required here
        err = np.where(bad, np.inf, err)
        out[name] = err
    # The inputs where the shipped kernel is worst, when it is not within 0.6 ULP.
    e = out["ship"]
    if e.size and np.max(e) > 0.6:
        idx = np.where(ok)[0]
        for k in np.argsort(-e)[:4]:
            i = idx[k]
            WORST.append(f"    worst {fn} f32: x={float(x[i])!r} shipped={float(s[i])!r} libm={float(l[i])!r} reference={float(ref[i])!r} -> {e[k]:.3f} ULP")
    return out, int((~ok).sum())


def f64_region(fn, x, h, l, s):
    xs, hs, ls, ss = x[:sample], h[:sample], l[:sample], s[:sample]
    out = {"hwy": [], "libm": [], "ship": []}
    skipped = 0
    for xv, hv, lv, sv in zip(xs, hs, ls, ss):
        try:
            ref = F[fn](mpmath.mpf(float(xv)))
        except Exception:
            skipped += 1
            continue
        if not mpmath.isfinite(ref) or abs(ref) > mpmath.mpf(np.finfo(np.float64).max) or ref == 0 and not math.isfinite(float(hv)):
            skipped += 1
            continue
        r64 = float(ref)
        ulp = math.ulp(r64) if r64 != 0 else 2.0 ** -1074
        if math.ulp(r64) == 0:
            ulp = 2.0 ** -1074
        for name, got in (("hwy", hv), ("libm", lv), ("ship", sv)):
            g = float(got)
            if not math.isfinite(g):
                out[name].append(math.inf)
            else:
                out[name].append(float(abs(mpmath.mpf(g) - ref) / mpmath.mpf(ulp)))
    return {k: np.array(v) for k, v in out.items()}, skipped


def summary(a, limit=4.0):
    if a.size == 0:
        return (math.nan, math.nan, 0)
    return (float(np.max(a)), float(np.percentile(a, 99.9)), int((a > limit).sum()))


rows = [line.split() for line in (folder / "index.txt").read_text().splitlines()]
print(f"{'fn':6} {'type':4} {'region':14} {'n':>6} | {'raw max':>9} {'raw p99.9':>9} {'raw>4':>8} | {'libm max':>9} {'libm p99.9':>10} | {'ship max':>9} {'ship p99.9':>9} {'ship>1':>7} | note")
special_lines = []
for fn, dt, region, count in rows:
    stem = f"{fn}_{dt}_{region}"
    T = np.float32 if dt == "f32" else np.float64
    x = np.fromfile(folder / f"{stem}.x.bin", dtype=T)
    h = np.fromfile(folder / f"{stem}.h.bin", dtype=T)
    l = np.fromfile(folder / f"{stem}.l.bin", dtype=T)
    s = np.fromfile(folder / f"{stem}.s.bin", dtype=T)
    if region == "special":
        for xv, hv, lv, sv in zip(x, h, l, s):
            same = (sv == lv) or (np.isnan(sv) and np.isnan(lv))
            if not same:
                special_lines.append(f"  {fn:6} {dt}  x={float(xv)!r:>22}  shipped={float(sv)!r:>24}  libm={float(lv)!r:>24}")
        continue
    res, skipped = f32_region(fn, x, h, l, s) if dt == "f32" else f64_region(fn, x, h, l, s)
    hm, hp, hb = summary(res["hwy"])
    lm, lp, _ = summary(res["libm"])
    sm, sp, sb = summary(res["ship"], 1.0)
    note = f"{skipped} skipped" if skipped else ""
    print(f"{fn:6} {dt:4} {region:14} {res['hwy'].size:6d} | {hm:9.2f} {hp:9.2f} {hb:8d} | {lm:9.2f} {lp:10.2f} | {sm:9.2f} {sp:9.2f} {sb:7d} | {note}")

print()
print("Inputs where the shipped kernel is worst (only rows above 0.6 ULP):")
print("\n".join(WORST) if WORST else "  none")
print()
print("Special values where the shipped kernel and the C library give different answers (float64 repeats the C library):")
print("\n".join(special_lines) if special_lines else "  none")
