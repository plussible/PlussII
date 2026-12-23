"""Mechanics and quantum benchmark driver: builds and runs natsci_mechanics_quantum_bench.cpp with pluss, recomputes every result
with numpy and scipy, and prints the accuracy and performance tables of NATSCI_MECHANICS_QUANTUM_BENCHMARKING.md.

    python3 PlussMa/benchmarks/natsci_mechanics_quantum_vs_numpy.py [--work /tmp/natsci_mq] [--pluss ./tool/pluss]
"""
import argparse, os, subprocess, time, pathlib
import numpy as np
from scipy import integrate, linalg

ap = argparse.ArgumentParser()
ap.add_argument("--work", default="/tmp/natsci_mq")
ap.add_argument("--pluss", default="./tool/pluss")
ap.add_argument("--build-dir", default="build_mq_bench")
ap.add_argument("--project", default=None, help="build against this checkout instead of the installed package")
ap.add_argument("--skip-run", action="store_true")
args = ap.parse_args()
work = pathlib.Path(args.work); work.mkdir(parents=True, exist_ok=True)
here = pathlib.Path(__file__).resolve().parent
if not args.skip_run:
    env = {k: v for k, v in os.environ.items() if k != "PLUSS_DEPS"}
    subprocess.run([args.pluss, "run", *(["--project", args.project] if args.project else []), "--build-dir", args.build_dir, str(here / "natsci_mechanics_quantum_bench.cpp"), "--", str(work)], check=True, env=env)
ld = lambda name: np.fromfile(work / f"{name}.bin")
cld = lambda name: ld(name + "_re") + 1j * ld(name + "_im")
pt = {l.split()[0]: float(l.split()[1]) for l in (work / "pluss_times.txt").read_text().splitlines()}

def timed(fn, rounds=5):
    fn(); t = []
    for _ in range(rounds):
        a = time.perf_counter(); out = fn(); t.append((time.perf_counter() - a) * 1e3)
    return float(np.median(t)), out

acc, perf = [], []

# 1. N-body gravity and energy
n = 1500
m, x, v = ld("nb_m"), ld("nb_x").reshape(n, 3), ld("nb_v").reshape(n, 3)
eps = 0.05
def gravity():
    d = x[None, :, :] - x[:, None, :]
    r2 = (d ** 2).sum(-1) + eps ** 2
    return (m[None, :, None] * d / r2[:, :, None] ** 1.5).sum(1)
ms, a_ref = timed(gravity)
a_got = ld("nb_acc").reshape(n, 3)
acc.append(("N-body gravity, 1500 bodies, softening 0.05", "numpy direct sum", "max abs(a - a_ref) / max abs(a_ref)", float(np.max(np.abs(a_got - a_ref)) / np.max(np.abs(a_ref)))))
perf.append(("N-body gravity, 1500 bodies", "numpy direct sum", ms, pt["gravity_1500"]))
def energy():
    kin = 0.5 * (m * (v ** 2).sum(1)).sum()
    r = np.sqrt(((x[None] - x[:, None]) ** 2).sum(-1) + eps ** 2)
    mm = m[:, None] * m[None, :] / r
    pot = -0.5 * (mm.sum() - np.trace(mm))
    return kin + pot, kin, pot
ms, e_ref = timed(energy)
e_got = ld("nb_energy")
for nm, g, r_ in zip(("total", "kinetic", "potential"), e_got, e_ref):
    acc.append((f"N-body energy, {nm}, 1500 bodies", "numpy direct sum", "relative difference", abs(g - r_) / abs(r_)))
perf.append(("N-body total energy, 1500 bodies", "numpy direct sum", ms, pt["energy_1500"]))

# 2. leapfrog on an eccentric two-body orbit
e, a_, mu, period, rp, vp = ld("lf_setup")
def two_body(_t, y):
    r1, r2, v1, v2 = y[0:3], y[3:6], y[6:9], y[9:12]
    d = r2 - r1; r3 = np.linalg.norm(d) ** 3
    return np.concatenate([v1, v2, d / r3, -d / r3])
y0 = np.array([-0.5 * rp, 0, 0, 0.5 * rp, 0, 0, 0, -0.5 * vp, 0, 0, 0.5 * vp, 0])
def dop():
    s = integrate.solve_ivp(two_body, (0, period), y0, method="DOP853", rtol=1e-13, atol=1e-14)
    return s.y[:, -1]
ms, y_ref = timed(dop, 3)
pos, vel = ld("lf_pos").reshape(2, 3), ld("lf_vel").reshape(2, 3)
acc.append(("leapfrog, eccentric two-body orbit (e = 0.6), 8000 steps per period", "scipy DOP853, rtol 1e-13", "max position difference after one period", float(np.max(np.abs(pos - y_ref[:6].reshape(2, 3))))))
acc.append(("leapfrog, eccentric two-body orbit (e = 0.6), 8000 steps per period", "scipy DOP853, rtol 1e-13", "max velocity difference after one period", float(np.max(np.abs(vel - y_ref[6:].reshape(2, 3))))))
e0, e1 = ld("lf_energy")
acc.append(("leapfrog, eccentric two-body orbit (e = 0.6), 8000 steps per period", "energy at the start", "relative energy change over one period", abs(e1 - e0) / abs(e0)))
perf.append(("leapfrog, 8000 steps of a two-body orbit", "scipy DOP853 (Python callback)", ms, pt["leapfrog_8000"]))

# 3. Hamiltonian flow of a pendulum by automatic differentiation
q, p = ld("hm_q"), ld("hm_p")
ms, (h_ref, dq_ref, dp_ref) = timed(lambda: (0.5 * p ** 2 + 1 - np.cos(q), p.copy(), -np.sin(q)))
acc.append(("Hamiltonian of a pendulum, 2e5 states", "closed form", "max difference of H", float(np.max(np.abs(ld("hm_h") - h_ref)))))
acc.append(("Hamiltonian flow by automatic differentiation, 2e5 states", "closed form (p, -sin q)", "max difference of dq/dt", float(np.max(np.abs(ld("hm_dq") - dq_ref)))))
acc.append(("Hamiltonian flow by automatic differentiation, 2e5 states", "closed form (p, -sin q)", "max difference of dp/dt", float(np.max(np.abs(ld("hm_dp") - dp_ref)))))
perf.append(("Hamiltonian value and flow, 2e5 states", "numpy closed form (no differentiation)", ms, pt["hamiltonian_2e5"]))

# 4. symplectic steps of the pendulum against the exact flow
q0, p0 = ld("sy_q"), ld("sy_p")
nn = len(q0)
def exact():
    f = lambda _t, y: np.concatenate([y[nn:], -np.sin(y[:nn])])
    s = integrate.solve_ivp(f, (0, 100 * 0.05), np.concatenate([q0, p0]), method="DOP853", rtol=1e-12, atol=1e-13)
    return s.y[:, -1]
ms, yr = timed(exact, 1)
q1, p1 = ld("sy_q1"), ld("sy_p1")
acc.append(("symplectic step of a pendulum, 2e4 states, 100 steps of 0.05", "scipy DOP853, rtol 1e-12 (exact flow)", "max abs(q - q_ref)", float(np.max(np.abs(q1 - yr[:nn])))))
acc.append(("symplectic step of a pendulum, 2e4 states, 100 steps of 0.05", "scipy DOP853, rtol 1e-12 (exact flow)", "max abs(p - p_ref)", float(np.max(np.abs(p1 - yr[nn:])))))
eh = lambda q_, p_: 0.5 * p_ ** 2 + 1 - np.cos(q_)
acc.append(("symplectic step of a pendulum, 2e4 states, 100 steps of 0.05", "energy at the start", "max abs(H - H0)", float(np.max(np.abs(eh(q1, p1) - eh(q0, p0))))))
perf.append(("symplectic step, 2e4 states x 100 steps", "scipy DOP853 on all 4e4 equations", ms, pt["symplectic_2e4x100"]))
q2, p2 = ld("sy_q2"), ld("sy_p2")
acc.append(("symplectic step with keep_graph and track_higher_order off", "the same steps with the defaults", "max abs(q - q_default)", float(np.max(np.abs(q2 - q1)))))
perf.append(("symplectic step, 2e4 states x 100 steps, keep_graph and track_higher_order off", "scipy DOP853 on all 4e4 equations", ms, pt["symplectic_lean_2e4x100"]))

# 5. Schrodinger evolution
N = 48
H = cld("sc_h").reshape(N, N); psi = cld("sc_psi"); ts = ld("sc_t")
ms, ref = timed(lambda: np.array([linalg.expm(-1j * H * t) @ psi for t in ts]), 3)
got = cld("sc_out").reshape(len(ts), N)
acc.append(("Schrodinger evolution, 48 levels, 40 times", "scipy.linalg.expm(-iHt) psi", "max amplitude difference", float(np.max(np.abs(got - ref)))))
acc.append(("Schrodinger evolution, 48 levels, 40 times", "the norm", "max abs(norm - 1)", float(np.max(np.abs(np.linalg.norm(got, axis=1) - 1)))))
perf.append(("Schrodinger evolution, 48 levels x 40 times", "scipy.linalg.expm, one time at a time", ms, pt["schrod_48x40"]))

# 6. Lindblad amplitude damping
tl, gamma = ld("ld_t"), ld("ld_gamma")[0]
rho = cld("ld_rho").reshape(len(tl), 2, 2)
exact_rho = np.zeros_like(rho)
exact_rho[:, 1, 1] = 0.5 * np.exp(-gamma * tl); exact_rho[:, 0, 0] = 1 - exact_rho[:, 1, 1]
exact_rho[:, 0, 1] = exact_rho[:, 1, 0] = 0.5 * np.exp(-gamma * tl / 2)
acc.append(("Lindblad amplitude damping of a qubit, 41 times to t = 8", "closed form", "max density-matrix difference", float(np.max(np.abs(rho - exact_rho)))))
acc.append(("Lindblad amplitude damping of a qubit, 41 times to t = 8", "the trace", "max abs(trace - 1)", float(np.max(np.abs(np.trace(rho, axis1=1, axis2=2) - 1)))))
L = np.array([[0, np.sqrt(gamma)], [0, 0]])
def lind():
    f = lambda _t, y: (lambda r: (L @ r @ L.conj().T - 0.5 * (L.conj().T @ L @ r + r @ L.conj().T @ L)).ravel())(y.reshape(2, 2))
    s = integrate.solve_ivp(f, (0, tl[-1]), (0.5 * np.ones((2, 2), dtype=complex)).ravel(), method="DOP853", t_eval=tl, rtol=1e-10, atol=1e-12)
    return s.y
ms, _ = timed(lind, 3)
perf.append(("Lindblad equation of a qubit, 41 times", "scipy DOP853 (Python callback)", ms, pt["lindblad_2x41"]))

# 7. spectrum, entropy, fidelity
Hs = cld("sp_h").reshape(200, 200)
ms, (w, _vecs) = timed(lambda: np.linalg.eigh(Hs))  # spectrum returns the eigenvectors too, so the reference computes them too
acc.append(("spectrum of a 200 x 200 Hermitian matrix", "numpy.linalg.eigh (values and vectors)", "max eigenvalue difference", float(np.max(np.abs(np.sort(ld("sp_values")) - w)))))
perf.append(("spectrum of a 200 x 200 Hermitian matrix", "numpy.linalg.eigh (values and vectors)", ms, pt["spectrum_200"]))
d = 12
M = cld("en_psi").reshape(d, d)
def reduced_entropy():
    r = M @ M.conj().T
    lam = np.linalg.eigvalsh(r); lam = lam[lam > 1e-12]
    return r, float(-(lam * np.log2(lam)).sum())
ms, (r_ref, s_ref) = timed(reduced_entropy)
acc.append(("partial trace of a pure 12 x 12 state", "numpy M M^dagger", "max difference of the reduced state", float(np.max(np.abs(cld("en_reduced").reshape(d, d) - r_ref)))))
acc.append(("entropy of the reduced state (bits)", "numpy eigenvalues", "absolute difference", abs(ld("en_entropy")[0] - s_ref)))
perf.append(("partial trace and entropy of a 12 x 12 pure state", "numpy", ms, pt["partial_trace_entropy_12x12"]))
A, B = cld("fi_a").reshape(16, 16), cld("fi_b").reshape(16, 16)
def fid():
    sa = linalg.sqrtm(A)
    return float(np.real(np.trace(linalg.sqrtm(sa @ B @ sa))) ** 2)
ms, f_ref = timed(fid, 3)
acc.append(("fidelity of two mixed 16 x 16 states", "scipy.linalg.sqrtm, (tr sqrt(sqrt(a) b sqrt(a)))^2", "absolute difference", abs(ld("fi_value")[0] - f_ref)))
perf.append(("fidelity of two mixed 16 x 16 states", "scipy.linalg.sqrtm", ms, pt["fidelity_16"]))

print("**Table 1. Accuracy: mechanics and quantum routines against independent computations**\n")
print("| Case | Reference | Measure | Value |\n|---|---|---|---|")
for c, rf, m_, v_ in acc: print(f"| {c} | {rf} | {m_} | {v_:.3e} |")
print("\n**Table 2. Performance: median time of one call, milliseconds**\n")
print("| Case | Reference | Reference (ms) | pluss (ms) | Ratio (reference / pluss) |\n|---|---|---|---|---|")
for c, rf, a, b in perf: print(f"| {c} | {rf} | {a:.2f} | {b:.2f} | {a / b:.2f} |")
