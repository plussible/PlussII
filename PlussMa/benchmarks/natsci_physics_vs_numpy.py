"""Physics benchmark driver: builds and runs natsci_physics_bench.cpp with pluss, recomputes every result with numpy and scipy,
and prints the accuracy and performance tables of NATSCI_PHYSICS_BENCHMARKING.md.

    python3 PlussMa/benchmarks/natsci_physics_vs_numpy.py [--work /tmp/natsci_physics] [--pluss ./tool/pluss]
"""
import argparse, os, subprocess, sys, time, pathlib
import numpy as np
from scipy import constants, optimize, integrate

ap = argparse.ArgumentParser()
ap.add_argument("--work", default="/tmp/natsci_physics")
ap.add_argument("--pluss", default="./tool/pluss")
ap.add_argument("--build-dir", default="build_physics_bench")
ap.add_argument("--project", default=None, help="build against this checkout instead of the installed package")
ap.add_argument("--skip-run", action="store_true")
args = ap.parse_args()
work = pathlib.Path(args.work); work.mkdir(parents=True, exist_ok=True)
here = pathlib.Path(__file__).resolve().parent
if not args.skip_run:
    env = {k: v for k, v in os.environ.items() if k != "PLUSS_DEPS"}
    subprocess.run([args.pluss, "run", *(["--project", args.project] if args.project else []), "--build-dir", args.build_dir, str(here / "natsci_physics_bench.cpp"), "--", str(work)], check=True, env=env)
ld = lambda name: np.fromfile(work / f"{name}.bin")
pt = {l.split()[0]: float(l.split()[1]) for l in (work / "pluss_times.txt").read_text().splitlines()}
MU = 3.986004418e14
R = constants.R

def timed(fn, rounds=5):
    fn(); t = []
    for _ in range(rounds):
        a = time.perf_counter(); out = fn(); t.append((time.perf_counter() - a) * 1e3)
    return float(np.median(t)), out

acc, perf = [], []
def rel(a, b): return float(np.max(np.abs(a - b) / np.maximum(np.abs(b), 1e-300)))

# 1. ideal gas
n, T, V, p = ld("ig_n"), ld("ig_t"), ld("ig_v"), ld("ig_p")
ms, ref = timed(lambda: n * R * T / V)
acc.append(("ideal gas pressure, 1e6 states", "n R T / V with the CODATA constant", "max relative difference", rel(p, ref)))
perf.append(("ideal gas pressure, 1e6 states", "numpy", ms, pt["ideal_gas_pressure"]))
# 2. NASA polynomials
t = ld("nasa_t")
low = np.array([3.29867700, 1.40824040e-3, -3.96322200e-6, 5.64151500e-9, -2.44485400e-12, -1.02089990e3, 3.95037200])
high = np.array([2.92664000, 1.48797680e-3, -5.68476000e-7, 1.00970380e-10, -6.75335100e-15, -9.22797700e2, 5.98052800])
def nasa():
    c = np.where((t < 1000.0)[:, None], low, high)
    cp = c[:, 0] + c[:, 1] * t + c[:, 2] * t**2 + c[:, 3] * t**3 + c[:, 4] * t**4
    h = c[:, 0] + c[:, 1] * t / 2 + c[:, 2] * t**2 / 3 + c[:, 3] * t**3 / 4 + c[:, 4] * t**4 / 5 + c[:, 5] / t
    s = c[:, 0] * np.log(t) + c[:, 1] * t + c[:, 2] * t**2 / 2 + c[:, 3] * t**3 / 3 + c[:, 4] * t**4 / 4 + c[:, 6]
    return cp * R, h * R * t, s * R, (h * R * t) - t * s * R
ms, (cp, h, s, g) = timed(nasa)
for name, got, ref in (("cp", ld("nasa_cp"), cp), ("h", ld("nasa_h"), h), ("s", ld("nasa_s"), s), ("g", ld("nasa_g"), g)):
    acc.append((f"NASA polynomials of N2, {name}, 1e6 temperatures", "numpy evaluation of the published formula", "max relative difference", rel(got, ref)))
perf.append(("NASA polynomials of N2, 4 properties, 1e6 temperatures", "numpy", ms, pt["nasa_props"]))
# 3. Kepler's equation
e, m, E = ld("kep_e"), ld("kep_m"), ld("kep_anomaly")
def kepler():
    lo, hi = np.zeros_like(m), np.full_like(m, 2 * np.pi)       # E - e sin E - M is increasing in E on [0, 2 pi]
    for _ in range(40):                                          # bisection to 2 pi / 2^40
        mid = 0.5 * (lo + hi)
        up = mid - e * np.sin(mid) - m > 0
        hi = np.where(up, mid, hi); lo = np.where(up, lo, mid)
    x = 0.5 * (lo + hi)
    for _ in range(3):                                           # Newton polish
        x = x - (x - e * np.sin(x) - m) / (1 - e * np.cos(x))
    return x
ms, ref = timed(kepler, 3)
acc.append(("Kepler's equation, 1e6 cases, e up to 0.95", "numpy bisection then Newton", "max abs(E - E_ref)", float(np.max(np.abs(E - ref)))))
acc.append(("Kepler's equation, 1e6 cases, e up to 0.95", "the equation itself", "max abs(E - e sin E - M)", float(np.max(np.abs(E - e * np.sin(E) - m)))))
perf.append(("Kepler's equation, 1e6 cases", "numpy bisection then Newton", ms, pt["kepler_solve"]))
# 4. elements
a0, e0, i0, nd0, pe0, nu0 = (ld(k) for k in ("oe_a", "oe_e", "oe_i", "oe_node", "oe_peri", "oe_nu"))
r, v = ld("oe_r").reshape(-1, 3), ld("oe_v").reshape(-1, 3)
def perifocal():
    p = a0 * (1 - e0**2); rr = p / (1 + e0 * np.cos(nu0))
    xp, yp = rr * np.cos(nu0), rr * np.sin(nu0)
    vxp, vyp = -np.sqrt(MU / p) * np.sin(nu0), np.sqrt(MU / p) * (e0 + np.cos(nu0))
    co, so, cw, sw, ci, si = np.cos(nd0), np.sin(nd0), np.cos(pe0), np.sin(pe0), np.cos(i0), np.sin(i0)
    rot = np.stack([np.stack([co * cw - so * sw * ci, -co * sw - so * cw * ci, so * si], -1),
                    np.stack([so * cw + co * sw * ci, -so * sw + co * cw * ci, -co * si], -1),
                    np.stack([sw * si, cw * si, ci], -1)], -2)
    return np.einsum("nij,nj->ni", rot, np.stack([xp, yp, np.zeros_like(xp)], -1)), np.einsum("nij,nj->ni", rot, np.stack([vxp, vyp, np.zeros_like(xp)], -1))
ms, (rr, vv) = timed(perifocal)
acc.append(("elements to state, 1e5 orbits", "textbook perifocal rotation in numpy", "max position difference (m)", float(np.max(np.linalg.norm(r - rr, axis=1)))))
acc.append(("elements to state, 1e5 orbits", "textbook perifocal rotation in numpy", "max velocity difference (m/s)", float(np.max(np.linalg.norm(v - vv, axis=1)))))
perf.append(("elements to state, 1e5 orbits", "numpy", ms, pt["from_elem"]))
def to_elem():
    h = np.cross(r, v); hm = np.linalg.norm(h, axis=1); rm = np.linalg.norm(r, axis=1)
    ev = np.cross(v, h) / MU - r / rm[:, None]; ec = np.linalg.norm(ev, axis=1)
    a = 1 / (2 / rm - np.sum(v * v, 1) / MU); inc = np.arccos(h[:, 2] / hm)
    nv = np.stack([-h[:, 1], h[:, 0], np.zeros_like(hm)], 1); nm = np.linalg.norm(nv, axis=1)
    node = np.arctan2(nv[:, 1], nv[:, 0]) % (2 * np.pi)
    per = np.arccos(np.clip(np.sum(nv * ev, 1) / (nm * ec), -1, 1)); per = np.where(ev[:, 2] < 0, 2 * np.pi - per, per)
    nu = np.arccos(np.clip(np.sum(ev * r, 1) / (ec * rm), -1, 1)); nu = np.where(np.sum(r * v, 1) < 0, 2 * np.pi - nu, nu)
    return a, ec, inc, node, per, nu
ms, ref = timed(to_elem)
wrap = lambda d: np.abs((d + np.pi) % (2 * np.pi) - np.pi)
for nm_, got, rf, ang in zip(("axis", "eccentricity", "inclination", "node", "periapsis angle", "true anomaly"),
                             (ld("oe_back_a"), ld("oe_back_e"), ld("oe_back_i"), ld("oe_back_node"), ld("oe_back_peri"), ld("oe_back_nu")), ref, (0, 0, 0, 1, 1, 1)):
    acc.append((f"state to elements, {nm_}, 1e5 orbits", "textbook vector algorithm in numpy", "max difference" + (" (rad)" if ang else ""), float(np.max(wrap(got - rf) if ang else np.abs(got - rf) / (np.abs(rf) if nm_ == "axis" else 1)))))
perf.append(("state to elements, 1e5 orbits", "numpy", ms, pt["to_elem"]))
# 5. propagation
r0, v0, tt = ld("adv_r0").reshape(-1, 3), ld("adv_v0").reshape(-1, 3), ld("adv_t")
def integrate_all():
    out = []
    for k in range(len(tt)):
        f = lambda _t, y: np.concatenate([y[3:], -MU * y[:3] / np.linalg.norm(y[:3])**3])
        sol = integrate.solve_ivp(f, (0, tt[k]), np.concatenate([r0[k], v0[k]]), method="DOP853", rtol=1e-13, atol=1e-6)
        out.append(sol.y[:, -1])
    return np.array(out)
ms, y = timed(integrate_all, 1)
r1, v1 = ld("adv_r1").reshape(-1, 3), ld("adv_v1").reshape(-1, 3)
acc.append(("propagation of 500 orbits, 1000 to 20000 s", "scipy DOP853 integration, rtol 1e-13", "max position difference (m)", float(np.max(np.linalg.norm(r1 - y[:, :3], axis=1)))))
acc.append(("propagation of 500 orbits, 1000 to 20000 s", "scipy DOP853 integration, rtol 1e-13", "max velocity difference (m/s)", float(np.max(np.linalg.norm(v1 - y[:, 3:], axis=1)))))
perf.append(("propagation of 500 orbits", "scipy DOP853, one orbit at a time", ms, pt["advance_state_500"]))
# 6. Lambert
conv, fr, fv = ld("lam_conv"), ld("lam_flown_r").reshape(-1, 3), ld("lam_flown_v").reshape(-1, 3)
l_r2, l_v2 = ld("lam_r2").reshape(-1, 3), ld("lam_v2").reshape(-1, 3)
fconv = ld("lam_flown_conv")
ok = (conv > 0.5) & (fconv > 0.5)
acc.append(("Lambert transfers, 1e5 random", "converged flag", "share of transfers that converged", float((conv > 0.5).mean())))
acc.append(("Flying the departure states of 1e5 transfers", "converged flag", "share of propagations that converged", float((fconv > 0.5).mean())))
acc.append(("Lambert transfers, 1e5 random (converged)", "departure state flown to the target", "max miss distance (m)", float(np.max(np.linalg.norm(fr - l_r2, axis=1)[ok]))))
acc.append(("Lambert transfers, 1e5 random (converged)", "departure state flown to the target", "max arrival velocity difference (m/s)", float(np.max(np.linalg.norm(fv - l_v2, axis=1)[ok]))))
perf.append(("Lambert transfers, 1e5", "none (no comparable routine in numpy or scipy)", float("nan"), pt["lambert_1e5"]))

print("**Table 1. Accuracy: physics routines against independent computations**\n")
print("| Case | Reference | Measure | Value |\n|---|---|---|---|")
for c, rf, m_, v in acc: print(f"| {c} | {rf} | {m_} | {v:.3e} |")
print("\n**Table 2. Performance: median time of one call, milliseconds**\n")
print("| Case | Reference | Reference (ms) | pluss (ms) | Ratio (reference / pluss) |\n|---|---|---|---|---|")
for c, rf, a, b in perf: print(f"| {c} | {rf} | {a:.2f} | {b:.2f} | {a / b:.2f} |" if a == a else f"| {c} | {rf} | - | {b:.2f} | - |")
