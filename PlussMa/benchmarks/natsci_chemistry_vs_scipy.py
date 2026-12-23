"""Chemistry benchmark driver: builds and runs natsci_chemistry_bench.cpp with pluss, recomputes every result with numpy and scipy,
and prints the accuracy and performance tables of NATSCI_CHEMISTRY_BENCHMARKING.md.

    python3 PlussMa/benchmarks/natsci_chemistry_vs_scipy.py [--work /tmp/natsci_chemistry] [--pluss ./tool/pluss]
"""
import argparse, os, subprocess, time, pathlib
import numpy as np
from scipy import optimize

ap = argparse.ArgumentParser()
ap.add_argument("--work", default="/tmp/natsci_chemistry")
ap.add_argument("--pluss", default="./tool/pluss")
ap.add_argument("--build-dir", default="build_chemistry_bench")
ap.add_argument("--project", default=None, help="build against this checkout instead of the installed package")
ap.add_argument("--skip-run", action="store_true")
args = ap.parse_args()
work = pathlib.Path(args.work); work.mkdir(parents=True, exist_ok=True)
here = pathlib.Path(__file__).resolve().parent
if not args.skip_run:
    env = {k: v for k, v in os.environ.items() if k != "PLUSS_DEPS"}
    subprocess.run([args.pluss, "run", *(["--project", args.project] if args.project else []), "--build-dir", args.build_dir, str(here / "natsci_chemistry_bench.cpp"), "--", str(work)], check=True, env=env)
ld = lambda name: np.fromfile(work / f"{name}.bin")
pt = {l.split()[0]: float(l.split()[1]) for l in (work / "pluss_times.txt").read_text().splitlines()}

def timed(fn, rounds=5):
    fn(); t = []
    for _ in range(rounds):
        a = time.perf_counter(); out = fn(); t.append((time.perf_counter() - a) * 1e3)
    return float(np.median(t)), out

acc, perf = [], []
KB, H, NA = 1.380649e-23, 6.62607015e-34, 6.02214076e23
R = KB * NA

# 1. JMAK
t = ld("jm_t")
ms, ref = timed(lambda: 1 - np.exp(-2e-3 * t ** 3))
acc.append(("JMAK transformed fraction, 1e6 times, k = 2e-3, n = 3", "closed form 1 - exp(-k t^n)", "max difference", float(np.max(np.abs(ld("jm_x") - ref)))))
perf.append(("JMAK transformed fraction, 1e6 times", "numpy closed form", ms, pt["jmak_1e6"]))

# 2. Avrami fit, 1e4 curves of 20 points
cur, pts = 10000, 20
tt, xx = ld("av_t").reshape(cur, pts), ld("av_x").reshape(cur, pts)
def avrami():
    X = np.log(tt); Y = np.log(-np.log1p(-xx))
    xm, ym = X.mean(1, keepdims=True), Y.mean(1, keepdims=True)
    slope = ((X - xm) * (Y - ym)).sum(1) / ((X - xm) ** 2).sum(1)
    icpt = ym[:, 0] - slope * xm[:, 0]
    return slope, np.exp(icpt)
ms, (sl, kk) = timed(avrami)
acc.append(("Avrami fit, 1e4 noisy curves of 20 points, exponent", "least-squares line of ln(-ln(1 - X)) against ln t in numpy", "max relative difference", float(np.max(np.abs(ld("av_n") - sl) / np.abs(sl)))))
acc.append(("Avrami fit, 1e4 noisy curves of 20 points, constant", "least-squares line of ln(-ln(1 - X)) against ln t in numpy", "max relative difference", float(np.max(np.abs(ld("av_k") - kk) / kk))))
perf.append(("Avrami fit, 1e4 curves of 20 points", "numpy line fit over the rows", ms, pt["avrami_fit_1e4x20"]))

# 3. Eyring
dg, temp = ld("ey_dg"), ld("ey_t")
ms, ref = timed(lambda: KB * temp / H * np.exp(-dg / (R * temp)))
acc.append(("Eyring rate constant, 1e6 states", "closed form (k_B T / h) exp(-dG / R T)", "max relative difference", float(np.max(np.abs(ld("ey_k") - ref) / ref))))
perf.append(("Eyring rate constant, 1e6 states", "numpy closed form", ms, pt["eyring_rate_1e6"]))
et, ek = ld("ef_t"), ld("ef_k")
def eyring():
    X = 1.0 / et; Y = np.log(ek / et)
    res = np.polyfit(X, Y, 1, cov=True)
    (s, i), cov = res
    return s, i, cov
ms, (s_, i_, cov) = timed(eyring)
dH, dS = -s_ * R, (i_ - np.log(KB / H)) * R
got = ld("ef_out")
acc.append(("Eyring fit, 200 noisy rate constants, enthalpy and entropy", "numpy.polyfit of ln(k / T) against 1 / T", "max relative difference", float(max(abs(got[0] - dH) / abs(dH), abs(got[1] - dS) / abs(dS)))))
acc.append(("Eyring fit, 200 noisy rate constants, standard errors", "numpy.polyfit covariance", "max relative difference", float(max(abs(got[2] - R * np.sqrt(cov[0, 0])) / (R * np.sqrt(cov[0, 0])), abs(got[3] - R * np.sqrt(cov[1, 1])) / (R * np.sqrt(cov[1, 1]))))))
perf.append(("Eyring fit, 200 rate constants", "numpy.polyfit", ms, pt["eyring_fit_200"]))

# 4. Flory-Huggins binodal
chi = ld("fh_chi"); low, high = ld("fh_low"), ld("fh_high")
# bracket: f(p) < 0 near 0 and > 0 just below 1/2 for chi above 2 only when the root lies below the spinodal; use the stable bracket
def symmetric():
    out = np.empty((len(chi), 2))
    for i, c in enumerate(chi):
        f = lambda p: np.log(p / (1 - p)) - c * (2 * p - 1)
        spinodal = 0.5 - 0.5 * np.sqrt(1 - 2.0 / c)
        lo = optimize.brentq(f, 1e-300, spinodal)
        out[i] = (lo, 1 - lo)
    return out
ms, ref = timed(symmetric, 1)
acc.append(("Flory-Huggins binodal, 1e4 symmetric mixtures, chi from 2.1 to 4.5", "scipy.optimize.brentq on ln(p / (1 - p)) = chi (2 p - 1)", "max difference of the two compositions", float(max(np.max(np.abs(low - ref[:, 0])), np.max(np.abs(high - ref[:, 1]))))))
perf.append(("Flory-Huggins binodal, 1e4 symmetric mixtures", "scipy.optimize.brentq, one mixture at a time", ms, pt["fh_binodal_1e4"]))
n1, n2, chig, lg, hg = ld("fg_n1"), ld("fg_n2"), ld("fg_chi"), ld("fg_low"), ld("fg_high")
def free(p, a, b, c):
    return (1 - p) / a * np.log(1 - p) + p / b * np.log(p) + c * p * (1 - p)
def slope(p, a, b, c):
    return -np.log(1 - p) / a - 1 / a + np.log(p) / b + 1 / b + c * (1 - 2 * p)
def tangent(p, a, b, c):
    return free(p, a, b, c) - p * slope(p, a, b, c)
def unequal():
    out = np.empty((len(chig), 2))
    for i in range(len(chig)):
        a, b, c = n1[i], n2[i], chig[i]
        g = lambda v: [slope(v[0], a, b, c) - slope(v[1], a, b, c), tangent(v[0], a, b, c) - tangent(v[1], a, b, c)]
        out[i] = optimize.fsolve(g, [lg[i], hg[i]], xtol=1e-14)
    return out
ms, ref = timed(unequal, 1)
acc.append(("Flory-Huggins binodal, 2000 unequal mixtures", "scipy.optimize.fsolve on the equal-slope and common-tangent equations, started at the pluss compositions", "max distance the solver moves them", float(max(np.max(np.abs(lg - ref[:, 0])), np.max(np.abs(hg - ref[:, 1]))))))

# 5. surface
p, x, c = ld("su_p"), ld("su_x"), ld("su_c")
ms, ref = timed(lambda: 2.0 * p / (1 + 2.0 * p))
acc.append(("Langmuir coverage, 1e6 pressures, K = 2", "closed form K p / (1 + K p)", "max difference", float(np.max(np.abs(ld("su_langmuir") - ref)))))
perf.append(("Langmuir coverage, 1e6 pressures", "numpy closed form", ms, pt["langmuir_1e6"]))
ms, ref = timed(lambda: c * x / ((1 - x) * (1 - x + c * x)))
acc.append(("BET loading, 1e6 relative pressures and constants", "closed form c x / ((1 - x)(1 - x + c x))", "max relative difference", float(np.max(np.abs(ld("su_bet") - ref) / ref))))
perf.append(("BET loading, 1e6 relative pressures", "numpy closed form", ms, pt["bet_1e6"]))
cur, pts = 10000, 8
bx, bq = ld("bf_x").reshape(cur, pts), ld("bf_q").reshape(cur, pts)
def betfit():
    X = bx; Y = bx / (bq * (1 - bx))
    xm, ym = X.mean(1, keepdims=True), Y.mean(1, keepdims=True)
    sl = ((X - xm) * (Y - ym)).sum(1) / ((X - xm) ** 2).sum(1)
    ic = ym[:, 0] - sl * xm[:, 0]
    fit = ic[:, None] + sl[:, None] * X
    r2 = 1 - ((Y - fit) ** 2).sum(1) / ((Y - ym) ** 2).sum(1)
    return 1 / (sl + ic), sl / ic + 1, r2
ms, (qm, cc, r2) = timed(betfit)
acc.append(("BET fit, 1e4 noisy isotherms of 8 points, monolayer", "least-squares line of x / (q (1 - x)) against x in numpy", "max relative difference", float(np.max(np.abs(ld("bf_qm") - qm) / np.abs(qm)))))
acc.append(("BET fit, 1e4 noisy isotherms of 8 points, constant", "least-squares line of x / (q (1 - x)) against x in numpy", "max relative difference", float(np.max(np.abs(ld("bf_c") - cc) / np.abs(cc)))))
acc.append(("BET fit, 1e4 noisy isotherms of 8 points, R squared", "numpy", "max difference", float(np.max(np.abs(ld("bf_r2") - r2)))))
perf.append(("BET fit, 1e4 isotherms of 8 points", "numpy line fit over the rows", ms, pt["bet_fit_1e4x8"]))

print("**Table 1. Accuracy: chemistry routines against independent computations**\n")
print("| Case | Reference | Measure | Value |\n|---|---|---|---|")
for c_, rf, m_, v_ in acc: print(f"| {c_} | {rf} | {m_} | {v_:.3e} |")
print("\n**Table 2. Performance: median time of one call, milliseconds**\n")
print("| Case | Reference | Reference (ms) | pluss (ms) | Ratio (reference / pluss) |\n|---|---|---|---|---|")
for c_, rf, a_, b_ in perf: print(f"| {c_} | {rf} | {a_:.2f} | {b_:.2f} | {a_ / b_:.2f} |")
