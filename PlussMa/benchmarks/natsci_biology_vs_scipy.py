"""Biology benchmark driver: builds and runs natsci_biology_bench.cpp with pluss, recomputes every result with numpy and scipy,
and prints the accuracy and performance tables of NATSCI_BIOLOGY_BENCHMARKING.md.

    python3 PlussMa/benchmarks/natsci_biology_vs_scipy.py [--work /tmp/natsci_biology] [--pluss ./tool/pluss]
"""
import argparse, os, subprocess, time, pathlib
import numpy as np
from scipy import optimize, special

ap = argparse.ArgumentParser()
ap.add_argument("--work", default="/tmp/natsci_biology")
ap.add_argument("--pluss", default="./tool/pluss")
ap.add_argument("--build-dir", default="build_biology_bench")
ap.add_argument("--project", default=None, help="build against this checkout instead of the installed package")
ap.add_argument("--skip-run", action="store_true")
args = ap.parse_args()
work = pathlib.Path(args.work); work.mkdir(parents=True, exist_ok=True)
here = pathlib.Path(__file__).resolve().parent
if not args.skip_run:
    env = {k: v for k, v in os.environ.items() if k != "PLUSS_DEPS"}
    subprocess.run([args.pluss, "run", *(["--project", args.project] if args.project else []), "--build-dir", args.build_dir, str(here / "natsci_biology_bench.cpp"), "--", str(work)], check=True, env=env)
ld = lambda name: np.fromfile(work / f"{name}.bin")
pt = {l.split()[0]: float(l.split()[1]) for l in (work / "pluss_times.txt").read_text().splitlines()}

def timed(fn, rounds=5):
    fn(); t = []
    for _ in range(rounds):
        a = time.perf_counter(); out = fn(); t.append((time.perf_counter() - a) * 1e3)
    return float(np.median(t)), out

acc, perf = [], []

# 1. logistic and Gompertz growth
t, n0 = ld("gr_t"), ld("gr_n0")
r, K = 0.7, 10.0
ms, ref = timed(lambda: n0 * K * np.exp(r * t) / (K + n0 * (np.exp(r * t) - 1)))
acc.append(("logistic growth, 1e6 times", "closed form N0 K e^(rt) / (K + N0 (e^(rt) - 1))", "max relative difference", float(np.max(np.abs(ld("gr_logistic") - ref) / ref))))
perf.append(("logistic growth, 1e6 times", "numpy closed form", ms, pt["logistic_1e6"]))
ms, ref = timed(lambda: K * np.exp(np.log(n0 / K) * np.exp(-r * t)))
acc.append(("Gompertz growth, 1e6 times", "closed form K exp(ln(N0 / K) e^(-rt))", "max relative difference", float(np.max(np.abs(ld("gr_gompertz") - ref) / ref))))
perf.append(("Gompertz growth, 1e6 times", "numpy closed form", ms, pt["gompertz_1e6"]))

# 2. delayed growth
a, b, tau = ld("dl_a"), ld("dl_b"), ld("dl_tau")
ms, w = timed(lambda: special.lambertw(-b * tau * np.exp(a * tau), 0) / tau - a)
re, im = ld("dl_re"), ld("dl_im")
acc.append(("rightmost root of lambda + a + b e^(-lambda tau), 1e5 triples", "scipy.special.lambertw, principal branch", "max difference of the real part", float(np.max(np.abs(re - w.real)))))
acc.append(("rightmost root of lambda + a + b e^(-lambda tau), 1e5 triples", "scipy.special.lambertw, principal branch", "max difference of the imaginary part", float(np.max(np.abs(np.abs(im) - np.abs(w.imag))))))
res = np.abs((re + 1j * im) + a + b * np.exp(-(re + 1j * im) * tau))
acc.append(("rightmost root of lambda + a + b e^(-lambda tau), 1e5 triples", "the characteristic equation", "max abs of the residual", float(np.max(res))))
perf.append(("rightmost root, 1e5 triples", "scipy.special.lambertw", ms, pt["dl_rightmost_dummy"] if "dl_rightmost_dummy" in pt else pt["rightmost_root_1e5"]))
rr = ld("dl_r")
acc.append(("Hutchinson critical delay, 5 growth rates", "closed form pi / (2 r)", "max relative difference", float(np.max(np.abs(ld("dl_crit") - np.pi / (2 * rr)) / (np.pi / (2 * rr))))))

# 3. enzyme progress curves
times, s, s0, clean = ld("en_t"), ld("en_s").reshape(4, 10), ld("en_s0"), ld("en_clean").reshape(4, 10)
def model(p, S0, tt):
    vmax, km = p
    return km * special.lambertw(S0 / km * np.exp((S0 - vmax * tt) / km)).real
acc.append(("integrated Michaelis-Menten curves, 4 x 10 points", "Lambert W closed form with Vmax = 2, Km = 5", "max difference", float(np.max(np.abs(model((2.0, 5.0), s0[:, None], times[None, :]) - clean)))))
def lsq():
    f = lambda p: (model(p, s0[:, None], times[None, :]) - s).ravel()
    return optimize.least_squares(f, ld("en_guess"), xtol=1e-14, ftol=1e-14, gtol=1e-14)
ms, sol = timed(lsq, 3)
beta, se = ld("en_beta"), ld("en_se")
acc.append(("progress-curve fit, 4 curves x 10 points, noise 0.02", "scipy.optimize.least_squares from the same start", "max difference of the fitted Vmax and Km", float(np.max(np.abs(beta - sol.x)))))
J = sol.jac; cov = np.linalg.inv(J.T @ J) * (2 * sol.cost / (s.size - 2))
acc.append(("progress-curve fit, standard errors", "(J^T J)^-1 s^2 from the scipy solution", "max relative difference", float(np.max(np.abs(se - np.sqrt(np.diag(cov))) / np.sqrt(np.diag(cov))))))
perf.append(("progress-curve fit, 4 x 10 points", "scipy.optimize.least_squares", ms, pt["fit_integrated_4x10"]))

# 4. flux balance
m, nr, count = 40, 80, 20
allv = ld("fb_all"); got, status = ld("fb_objective"), ld("fb_status")
blocks = allv.reshape(count, m * nr + 2 * nr)
def solve_all():
    out = []
    for k in range(count):
        S = blocks[k, :m * nr].reshape(m, nr); hi = blocks[k, m * nr:m * nr + nr]; c = blocks[k, m * nr + nr:]
        res = optimize.linprog(-c, A_eq=S, b_eq=np.zeros(m), bounds=list(zip(np.zeros(nr), hi)), method="highs")
        out.append(-res.fun)
    return np.array(out)
ms, ref = timed(solve_all, 3)
acc.append(("flux balance, 20 random networks of 40 metabolites x 80 reactions", "scipy.optimize.linprog (HiGHS)", "max relative difference of the objective", float(np.max(np.abs(got - ref) / np.maximum(np.abs(ref), 1e-12)))))
perf.append(("flux balance, 20 random networks of 40 x 80", "scipy.optimize.linprog (HiGHS)", ms, pt["flux_balance_20x40x80"]))
perf.append(("flux balance, 20 random networks of 40 x 80, one network per core (parfor)", "scipy.optimize.linprog (HiGHS), one core", ms, pt["flux_balance_20x40x80_parfor"]))

print("**Table 1. Accuracy: biology routines against independent computations**\n")
print("| Case | Reference | Measure | Value |\n|---|---|---|---|")
for c, rf, m_, v_ in acc: print(f"| {c} | {rf} | {m_} | {v_:.3e} |")
print("\n**Table 2. Performance: median time of one call, milliseconds**\n")
print("| Case | Reference | Reference (ms) | pluss (ms) | Ratio (reference / pluss) |\n|---|---|---|---|---|")
for c, rf, a_, b_ in perf: print(f"| {c} | {rf} | {a_:.2f} | {b_:.2f} | {a_ / b_:.2f} |")
