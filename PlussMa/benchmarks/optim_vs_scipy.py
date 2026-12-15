#!/usr/bin/env python3
"""PlussMa solvers against scipy.optimize on identical problems.

    optim_vs_scipy.py <optim_bench executable> [--work DIR] [--only case,case] [--json out.json]

Run it with the cpp_env python. It writes the problem data (fixed seeds) to DIR, runs the C++ program, solves the same
problems with scipy.optimize (HiGHS for linprog and milp, L-BFGS-B / SLSQP / brentq / newton elsewhere), and prints
medians in milliseconds with the objective each solver reached. MATLAB and Octave are not used.
"""
import json, os, platform, subprocess, sys, tempfile, time
import numpy as np
import scipy
from scipy import optimize

args = [a for a in sys.argv[1:] if not a.startswith("--")]
exe = args[0]


def opt(name, default=None):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else default


work = opt("--work") or tempfile.mkdtemp(prefix="optim_bench_")
only = opt("--only").split(",") if opt("--only") else None
os.makedirs(work, exist_ok=True)


def save(name, a): np.ascontiguousarray(a, dtype=np.float64).tofile(os.path.join(work, name + ".f64"))


def median(reps, fn):
    fn()
    t = []
    for _ in range(reps):
        t0 = time.perf_counter(); fn(); t.append((time.perf_counter() - t0) * 1e3)
    t.sort()
    return t[len(t) // 2]


rows = {}  # case -> {lib: dict}


def rec(case, lib, ms, objective, iters, ok):
    rows.setdefault(case, {})[lib] = dict(ms=ms, objective=float(objective), iterations=float(iters), ok=bool(ok))


def go(case): return only is None or case in only


rng = np.random.default_rng(0)

# ---- linear programs ----------------------------------------------------------------------------------------------
for m, n in [(50, 100), (200, 400), (500, 1000)]:
    tag = f"{m}x{n}"
    A = rng.uniform(0, 1, (m, n)); x0 = rng.uniform(0, 5, n); b = A @ x0 + rng.uniform(0.5, 1.5, m); c = -rng.uniform(0, 1, n)
    save(f"lp_{tag}_A", A); save(f"lp_{tag}_b", b); save(f"lp_{tag}_c", c)
    for lib, method, key in (("scipy highs-ipm", "highs-ipm", "lp_ipm_"), ("scipy highs-ds", "highs-ds", "lp_simplex_")):
        if not (go(key + tag)): continue
        res = optimize.linprog(c, A_ub=A, b_ub=b, bounds=(0, 10), method=method)
        rec(key + tag, lib, median(3 if m >= 500 else 7, lambda: optimize.linprog(c, A_ub=A, b_ub=b, bounds=(0, 10), method=method)),
            res.fun, res.nit, res.status == 0)

# ---- knapsack MILP ------------------------------------------------------------------------------------------------
for n in (24, 40):
    cost = rng.integers(20, 80, n).astype(float); payoff = cost + 5 + rng.integers(0, 3, n)
    cap = np.floor(cost.sum() / 2)
    save(f"milp_{n}_c", -payoff); save(f"milp_{n}_a", cost); save(f"milp_{n}_b", [cap])
    case = f"milp_knapsack_{n}"
    if not go(case): continue
    cons = optimize.LinearConstraint(cost[None, :], -np.inf, cap)
    solve = lambda: optimize.milp(-payoff, constraints=cons, integrality=np.ones(n), bounds=optimize.Bounds(0, 1))
    res = solve()
    rec(case, "scipy highs", median(5, solve), res.fun, getattr(res, "mip_node_count", 0), res.status == 0)

# ---- quadratic programs -------------------------------------------------------------------------------------------
for n in (50, 200):
    M = rng.standard_normal((n, n)); P = M.T @ M / n + 0.1 * np.eye(n); q = rng.standard_normal(n)
    save(f"qp_{n}_P", P); save(f"qp_{n}_q", q)
    f = lambda x: 0.5 * x @ P @ x + q @ x
    g = lambda x: P @ x + q
    if go(f"qp_box_{n}"):
        run = lambda: optimize.minimize(f, np.zeros(n), jac=g, bounds=[(-1, 1)] * n, method="L-BFGS-B", options=dict(ftol=1e-14, gtol=1e-10, maxiter=1000))
        res = run(); rec(f"qp_box_{n}", "scipy L-BFGS-B", median(5 if n >= 200 else 15, run), res.fun, res.nit, res.success)
    if go(f"qp_simplex_{n}"):
        run = lambda: optimize.minimize(f, np.full(n, 1.0 / n), jac=g, bounds=[(0, None)] * n, method="SLSQP",
                                        constraints=[{"type": "eq", "fun": lambda x: x.sum() - 1, "jac": lambda x: np.ones(n)}],
                                        options=dict(ftol=1e-12, maxiter=500))
        res = run(); rec(f"qp_simplex_{n}", "scipy SLSQP", median(5 if n >= 200 else 15, run), res.fun, res.nit, res.success)

# ---- roots --------------------------------------------------------------------------------------------------------
for lanes in (1, 1000, 100000):
    k = 0.5 + 500.0 * np.arange(lanes) / max(1, lanes - 1)
    tag = str(lanes)
    if go(f"roots_illinois_{tag}"):
        def brent():
            return np.array([optimize.brentq(lambda x, kk=kk: x ** 3 - x - kk, 1.0, 10.0, xtol=1e-12, rtol=1e-14) for kk in k]) if lanes <= 1000 else None
        if lanes <= 1000:
            r = brent(); rec(f"roots_illinois_{tag}", "scipy brentq loop", median(20, brent), np.abs(r ** 3 - r - k).max(), 0, True)
        else:  # a Python loop over 100000 lanes: time one pass only
            t0 = time.perf_counter()
            r = np.array([optimize.brentq(lambda x, kk=kk: x ** 3 - x - kk, 1.0, 10.0, xtol=1e-12, rtol=1e-14) for kk in k])
            rec(f"roots_illinois_{tag}", "scipy brentq loop", (time.perf_counter() - t0) * 1e3, np.abs(r ** 3 - r - k).max(), 0, True)
    if go(f"roots_newton_{tag}"):
        fn = lambda x: x ** 3 - x - k; dfn = lambda x: 3 * x ** 2 - 1
        run = lambda: optimize.newton(fn, np.full(lanes, 5.0), fprime=dfn, tol=1e-12, maxiter=100) if lanes > 1 else \
            optimize.newton(lambda x: x ** 3 - x - k[0], 5.0, fprime=lambda x: 3 * x ** 2 - 1, tol=1e-12, maxiter=100)
        r = np.atleast_1d(run()); rec(f"roots_newton_{tag}", "scipy newton", median(5 if lanes >= 100000 else 20, run), np.abs(r ** 3 - r - k).max(), 0, True)

# ---- Rosenbrock ---------------------------------------------------------------------------------------------------
for n in (10, 100):
    x0 = np.where(np.arange(n) % 2 == 0, -1.2, 1.0)
    f = lambda x: optimize.rosen(x); g = lambda x: optimize.rosen_der(x)
    for lib, method, case in (("scipy L-BFGS-B", "L-BFGS-B", f"rosenbrock_septima_lbfgs_{n}"), ("scipy BFGS", "BFGS", f"rosenbrock_optima_{n}")):
        if not go(case): continue
        run = lambda: optimize.minimize(f, x0, jac=g, method=method, options=dict(maxiter=2000, gtol=1e-8))
        res = run(); rec(case, lib, median(7 if method == "L-BFGS-B" else 5, run), res.fun, res.nfev, res.success)

# ---- ball-constrained quadratic -----------------------------------------------------------------------------------
if go("ball_constrained_10_optima"):
    t = (np.arange(10) + 1) / 5.0
    run = lambda: optimize.minimize(lambda x: ((x - t) ** 2).sum(), np.zeros(10), jac=lambda x: 2 * (x - t), method="SLSQP",
                                    constraints=[{"type": "ineq", "fun": lambda x: 1 - x @ x, "jac": lambda x: -2 * x}], options=dict(ftol=1e-12))
    res = run(); rec("ball_constrained_10_optima", "scipy SLSQP", median(7, run), res.fun, res.nit, res.success)

# ---- Pluss ---------------------------------------------------------------------------------------------------------
cmd = [exe, work] + (only or [])
for line in subprocess.run(cmd, capture_output=True, text=True, check=True).stdout.splitlines():
    d = json.loads(line)
    rec(d["case"], "pluss", d["ms"], d["objective"], d["iterations"], d["ok"])

print(f"machine: {platform.platform()} {platform.processor()}; cores {os.cpu_count()}; scipy {scipy.__version__}, numpy {np.__version__}")
print("| case | solver | ms | objective | iterations | converged |\n|---|---|---:|---:|---:|---|")
for case, libs in rows.items():
    for lib, v in sorted(libs.items(), key=lambda kv: kv[0] != "pluss"):
        print(f"| {case} | {'pluss' if lib == 'pluss' else lib} | {v['ms']:.4g} | {v['objective']:.8g} | {v['iterations']:.0f} | {'yes' if v['ok'] else 'no'} |")
if opt("--json"): json.dump(rows, open(opt("--json"), "w"), indent=1)
