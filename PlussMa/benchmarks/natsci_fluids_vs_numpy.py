"""Fluids and common benchmark driver: builds and runs natsci_fluids_bench.cpp with pluss, recomputes every result with numpy,
and prints the accuracy and performance tables of NATSCI_FLUIDS_BENCHMARKING.md.

    python3 PlussMa/benchmarks/natsci_fluids_vs_numpy.py [--work /tmp/natsci_fluids] [--pluss ./tool/pluss]
"""
import argparse, os, subprocess, time, pathlib
import numpy as np

ap = argparse.ArgumentParser()
ap.add_argument("--work", default="/tmp/natsci_fluids")
ap.add_argument("--pluss", default="./tool/pluss")
ap.add_argument("--build-dir", default="build_fluids_bench")
ap.add_argument("--project", default=None, help="build against this checkout instead of the installed package")
ap.add_argument("--skip-run", action="store_true")
args = ap.parse_args()
work = pathlib.Path(args.work); work.mkdir(parents=True, exist_ok=True)
here = pathlib.Path(__file__).resolve().parent
if not args.skip_run:
    env = {k: v for k, v in os.environ.items() if k != "PLUSS_DEPS"}
    subprocess.run([args.pluss, "run", *(["--project", args.project] if args.project else []), "--build-dir", args.build_dir, str(here / "natsci_fluids_bench.cpp"), "--", str(work)], check=True, env=env)
ld = lambda name: np.fromfile(work / f"{name}.bin")
pt = {l.split()[0]: float(l.split()[1]) for l in (work / "pluss_times.txt").read_text().splitlines()}

def timed(fn, rounds=5):
    fn(); t = []
    for _ in range(rounds):
        a = time.perf_counter(); out = fn(); t.append((time.perf_counter() - a) * 1e3)
    return float(np.median(t)), out

acc, perf = [], []

# 1. spectral transform and Poisson solve, 512 x 512
n = 512; h = 1.0 / n
u = ld("sp_u").reshape(n, n)
ms, ref = timed(lambda: np.fft.rfft2(u))
got = (ld("sp_fwd_re") + 1j * ld("sp_fwd_im")).reshape(n, n // 2 + 1)
acc.append(("spectral::forward, 512 x 512", "numpy.fft.rfft2", "max abs(difference) / max abs(spectrum)", float(np.max(np.abs(got - ref)) / np.max(np.abs(ref)))))
perf.append(("spectral::forward, 512 x 512", "numpy.fft.rfft2", ms, pt["forward_512"]))
k0 = np.fft.fftfreq(n, 1.0 / n)[:, None]; k1 = np.fft.rfftfreq(n, 1.0 / n)[None, :]
lam = -(2.0 / h ** 2) * ((1 - np.cos(2 * np.pi * k0 / n)) + (1 - np.cos(2 * np.pi * k1 / n)))
lam[0, 0] = 1.0
def poisson(f):
    s = np.fft.rfft2(f) / lam; s[0, 0] = 0.0
    return np.fft.irfft2(s, s=(n, n))
rhs = ld("sp_rhs").reshape(n, n)
ms, ref = timed(lambda: poisson(rhs))
acc.append(("spectral::solve, 512 x 512, compact Laplacian", "numpy FFT division by the symbol of the five-point Laplacian", "max abs(difference) / max abs(solution)", float(np.max(np.abs(ld("sp_solve").reshape(n, n) - ref)) / np.max(np.abs(ref)))))
perf.append(("spectral::solve, 512 x 512", "numpy rfft2, division, irfft2", ms, pt["solve_512"]))
acc.append(("spectral::solve of the compact Laplacian of a field, 512 x 512", "the field without its mean", "max difference", float(np.max(np.abs(ld("sp_solve_roundtrip").reshape(n, n) - (u - u.mean()))))))

# 2. Taylor-Green vortex
N = 64; nu = 0.1; two_pi = 2 * np.pi
xs = (np.arange(N) + 0.5) * two_pi / N
X, Y = np.meshgrid(xs, xs, indexing="ij")
energy = ld("tg_energy")
t = 0.01 * np.arange(len(energy))
exact = 0.25 * np.exp(-4 * nu * t)
acc.append(("Taylor-Green vortex, 64 x 64, nu = 0.1, 100 steps", "exact kinetic energy 0.25 exp(-4 nu t)", "max relative difference over the run", float(np.max(np.abs(energy - exact) / exact))))
last = ld("tg_last").reshape(2, N, N)
dec = np.exp(-2 * nu * 1.0)
acc.append(("Taylor-Green vortex at t = 1", "exact field exp(-2 nu t)(-cos x sin y, sin x cos y)", "max velocity difference", float(max(np.max(np.abs(last[0] + np.cos(X) * np.sin(Y) * dec)), np.max(np.abs(last[1] - np.sin(X) * np.cos(Y) * dec))))))
perf.append(("Taylor-Green vortex, 64 x 64, 100 steps", "none (no comparable routine in numpy)", float("nan"), pt["taylor_green_64x100"]))

# 3. Sod shock tube against the exact Riemann solution
g = 1.4
def exact_sod(x, t, xd=0.5, left=(1.0, 0.0, 1.0), right=(0.125, 0.0, 0.1)):
    rl, ul, pl = left; rr, ur, pr = right
    cl, cr = np.sqrt(g * pl / rl), np.sqrt(g * pr / rr)
    def f(p, r, pk, c):
        if p > pk:
            a = 2 / ((g + 1) * r); b = (g - 1) / (g + 1) * pk
            return (p - pk) * np.sqrt(a / (p + b))
        return 2 * c / (g - 1) * ((p / pk) ** ((g - 1) / (2 * g)) - 1)
    lo, hi = 1e-8, 10.0
    for _ in range(200):
        mid = 0.5 * (lo + hi)
        (hi, lo) = (mid, lo) if f(mid, rl, pl, cl) + f(mid, rr, pr, cr) + ur - ul > 0 else (hi, mid)
    ps = 0.5 * (lo + hi); us = 0.5 * (ul + ur) + 0.5 * (f(ps, rr, pr, cr) - f(ps, rl, pl, cl))
    out = np.zeros((3, len(x)))
    for i, xi in enumerate(x):
        s = (xi - xd) / t
        if s < us:  # left of the contact
            if ps > pl:
                sl = ul - cl * np.sqrt((g + 1) / (2 * g) * ps / pl + (g - 1) / (2 * g))
                out[:, i] = (rl, ul, pl) if s < sl else (rl * ((ps / pl + (g - 1) / (g + 1)) / ((g - 1) / (g + 1) * ps / pl + 1)), us, ps)
            else:
                shl = ul - cl; cs = cl * (ps / pl) ** ((g - 1) / (2 * g)); stl = us - cs
                if s < shl: out[:, i] = (rl, ul, pl)
                elif s > stl: out[:, i] = (rl * (ps / pl) ** (1 / g), us, ps)
                else:
                    c = 2 / (g + 1) * (cl + (g - 1) / 2 * (ul - s)); out[:, i] = (rl * (c / cl) ** (2 / (g - 1)), 2 / (g + 1) * (cl + (g - 1) / 2 * ul + s), pl * (c / cl) ** (2 * g / (g - 1)))
        else:
            if ps > pr:
                sr = ur + cr * np.sqrt((g + 1) / (2 * g) * ps / pr + (g - 1) / (2 * g))
                out[:, i] = (rr, ur, pr) if s > sr else (rr * ((ps / pr + (g - 1) / (g + 1)) / ((g - 1) / (g + 1) * ps / pr + 1)), us, ps)
            else:
                shr = ur + cr; cs = cr * (ps / pr) ** ((g - 1) / (2 * g)); str_ = us + cs
                if s > shr: out[:, i] = (rr, ur, pr)
                elif s < str_: out[:, i] = (rr * (ps / pr) ** (1 / g), us, ps)
                else:
                    c = 2 / (g + 1) * (cr - (g - 1) / 2 * (ur - s)); out[:, i] = (rr * (c / cr) ** (2 / (g - 1)), 2 / (g + 1) * (-cr + (g - 1) / 2 * ur + s), pr * (c / cr) ** (2 * g / (g - 1)))
    return out
l1 = {}
for nc in (400, 800):
    xc = (np.arange(nc) + 0.5) / nc
    ex = exact_sod(xc, 0.2)
    for j, nm in enumerate(("density", "velocity", "pressure")):
        got = ld(f"sod{nc}_{('rho', 'u', 'p')[j]}")
        l1[(nc, nm)] = float(np.mean(np.abs(got - ex[j])))
        acc.append((f"Sod shock tube at t = 0.2, {nc} cells, HLLC with the MC limiter", "exact Riemann solution", f"L1 error of the {nm}", l1[(nc, nm)]))
    acc.append((f"Sod shock tube at t = 0.2, {nc} cells", "the closed tube", "total mass change", abs(float(ld(f"sod{nc}_mass")[0]))))
for nm in ("density", "velocity", "pressure"):
    acc.append(("Sod shock tube, cell size halved from 400 to 800 cells", "L1 error of 400 cells over L1 error of 800 cells", f"ratio for the {nm}", l1[(400, nm)] / l1[(800, nm)]))
perf.append(("Sod shock tube, 400 cells to t = 0.2 (434 steps)", "none (the exact solution is a formula, not a time-stepping solver)", float("nan"), pt["sod400"]))
perf.append(("Sod shock tube, 800 cells to t = 0.2 (868 steps)", "none (as above)", float("nan"), pt["sod800"]))

# 4. chemistry of one step, 10000 cells
yf = ld("re_yf"); cells = len(yf)
rho = 0.7; kf = 20.0; width = 0.004
def chem():
    c0 = rho * yf / 0.002
    c = c0 / (1 + kf * c0 * width)
    burnt = c0 - c
    pf, po, pp = 0.002 * c, 0.032 * (c0 - burnt), 0.034 * (rho * (1 - 17 * yf) / 0.034 + burnt)
    po = rho * 16 * yf - 0.032 * burnt
    pp = rho * (1 - 17 * yf) + 0.034 * burnt
    Y = np.array([pf, po, pp]) / rho
    R = 8.314462618 / np.array([0.002, 0.032, 0.034])[:, None]
    Y0 = np.array([yf, 16 * yf, 1 - 17 * yf])
    u0 = (Y0 * R).sum(0) * 2.5 * 1200 + Y0[2] * R[2] * (-3000)
    T = (u0 - Y[2] * R[2] * (-3000)) / (2.5 * (Y * R).sum(0))
    return np.array([pf, po, pp]), T
ms, (part, temp) = timed(chem)
gp = ld("re_partial").reshape(3, cells)
acc.append(("reacting::react, 1e4 cells, F + O -> P, 4 ms", "closed form c0 / (1 + k c0 t)", "max abs(partial density difference) / rho", float(np.max(np.abs(gp - part)) / rho)))
acc.append(("reacting::react, 1e4 cells, F + O -> P, 4 ms", "energy balance at constant energy", "max temperature difference (K)", float(np.max(np.abs(ld("re_temperature") - temp)))))
gt = ld("re_partial_tight").reshape(3, cells)
acc.append(("reacting::react, rtol 1e-10, 1e4 cells, 4 ms", "closed form c0 / (1 + k c0 t)", "max abs(partial density difference) / rho", float(np.max(np.abs(gt - part)) / rho)))
acc.append(("reacting::react, rtol 1e-10, 1e4 cells, 4 ms", "energy balance at constant energy", "max temperature difference (K)", float(np.max(np.abs(ld("re_temperature_tight") - temp)))))
perf.append(("reacting::react, 1e4 cells, 4 ms (57 steps)", "none (the closed form is not an integrator)", float("nan"), pt["react_1e4"]))

print("**Table 1. Accuracy: fluids and spectral routines against independent computations**\n")
print("| Case | Reference | Measure | Value |\n|---|---|---|---|")
for c, rf, m_, v_ in acc: print(f"| {c} | {rf} | {m_} | {v_:.3e} |")
print("\n**Table 2. Performance: median time of one call, milliseconds**\n")
print("| Case | Reference | Reference (ms) | pluss (ms) | Ratio (reference / pluss) |\n|---|---|---|---|---|")
for c, rf, a, b in perf: print(f"| {c} | {rf} | {a:.2f} | {b:.2f} | {a / b:.2f} |" if a == a else f"| {c} | {rf} | - | {b:.2f} | - |")
