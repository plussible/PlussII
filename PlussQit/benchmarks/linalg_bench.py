import json, subprocess, sys, time, numpy as np, torch
exe = sys.argv[1]
rows = {}
def med(f, reps):
    for _ in range(3): f()
    ts = []
    for _ in range(reps):
        t = time.perf_counter(); f(); ts.append((time.perf_counter() - t) * 1000)
    ts.sort(); return ts[len(ts)//2]
for n in (128, 512, 1024):
    g = np.random.default_rng(1); a = g.standard_normal((n, n)); b = g.standard_normal((n, n)); spd = a @ a.T + n*np.eye(n)
    ta, tb, ts = torch.from_numpy(a.copy()), torch.from_numpy(b.copy()), torch.from_numpy(spd.copy())
    r = 30 if n <= 128 else (11 if n <= 512 else 5)
    ops = {"matmul": (lambda: ta@tb, lambda: a@b), "inverse": (lambda: torch.linalg.inv(ta), lambda: np.linalg.inv(a)),
           "det": (lambda: torch.linalg.det(ta), lambda: np.linalg.det(a)), "cholesky": (lambda: torch.linalg.cholesky(ts), lambda: np.linalg.cholesky(spd)),
           "lu_solve": (lambda: torch.linalg.solve(ta, tb), lambda: np.linalg.solve(a, b)), "qr_r": (lambda: torch.linalg.qr(ta, mode="r"), lambda: np.linalg.qr(a, mode="r"))}
    ops["svd_s"] = (lambda: torch.linalg.svdvals(ta), lambda: np.linalg.svd(a, compute_uv=False))
    ops["eigvalsh"] = (lambda: torch.linalg.eigvalsh(ts), lambda: np.linalg.eigvalsh(spd))
    ops["svd_u"] = (lambda: torch.linalg.svd(ta, full_matrices=False), lambda: np.linalg.svd(a, full_matrices=False))
    ops["eigh"] = (lambda: torch.linalg.eigh(ts), lambda: np.linalg.eigh(spd))
    for k, (ft, fn) in ops.items():
        rows.setdefault((k, n), {})["torch"] = med(ft, r); rows[(k, n)]["numpy"] = med(fn, r)
for line in subprocess.run([exe], capture_output=True, text=True, check=True).stdout.splitlines():
    d = json.loads(line); rows.setdefault((d["op"], d["n"]), {})["series"] = d.get("ms", d.get("error"))
print(f"torch threads {torch.get_num_threads()}; numpy {np.__version__}; torch {torch.__version__}")
print("| op | n | numpy ms | torch ms | Series ms | Series / torch |\n|---|---:|---:|---:|---:|---:|")
for (op, n), v in rows.items():
    s = v.get("series"); ok = isinstance(s, float)
    print(f"| {op} | {n} | {v['numpy']:.4g} | {v['torch']:.4g} | {('%.4g' % s) if ok else s} | {('%.2f' % (s/v['torch'])) if ok else 'n/a'} |")
