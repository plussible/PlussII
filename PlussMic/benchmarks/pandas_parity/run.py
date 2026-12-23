"""Compares pandas Series/DataFrame calls with the PlussMic Shelf/DataFrame calls on the same inputs.

    python3 PlussMic/benchmarks/pandas_parity/run.py --rows 1000000 --repeats 5 --out PlussMic/benchmarks/pandas_parity/results.json

The inputs are written once by this script and read by both sides, so the two libraries see identical numbers. Every
result is compared value by value; every call is timed as the median of `--repeats` runs after one warm-up run.
"""
import argparse, json, os, platform, struct, subprocess, sys, tempfile, time
import numpy as np
import pandas as pd

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))


def make_inputs(folder, n):
    i = np.arange(n, dtype=np.float64)
    a = np.sin(i * 0.001) * 100.0 + (np.arange(n) % 97)
    b = np.cos(i * 0.002) * 50.0 + (np.arange(n) % 13)
    k = (np.arange(n, dtype=np.int64) * 7919) % 1000
    a_null = (np.arange(n) % 31 == 7).astype(np.uint8)
    a.tofile(os.path.join(folder, "a.bin")); b.tofile(os.path.join(folder, "b.bin"))
    k.tofile(os.path.join(folder, "k.bin")); a_null.tofile(os.path.join(folder, "a_null.bin"))
    an = a.copy(); an[a_null == 1] = np.nan
    return an, b, k


def read_pluss(folder, group, op):
    path = os.path.join(folder, f"pluss_{group}_{op}.bin")
    if not os.path.exists(path):
        return None
    with open(path, "rb") as f:
        nc = struct.unpack("q", f.read(8))[0]
        cols = {}
        for _ in range(nc):
            ln = struct.unpack("q", f.read(8))[0]; name = f.read(ln).decode()
            m = struct.unpack("q", f.read(8))[0]
            cols[name] = np.frombuffer(f.read(8 * m), dtype=np.float64)
        return cols


def timed(fn, repeats):
    res = fn()
    ts = []
    for _ in range(repeats):
        t0 = time.perf_counter(); fn(); ts.append((time.perf_counter() - t0) * 1000.0)
    ts.sort()
    return res, ts[len(ts) // 2]


def pandas_ops(an, b, k):
    s, sb = pd.Series(an), pd.Series(b)
    df = pd.DataFrame({"a": an, "b": b, "k": k})
    right = pd.DataFrame({"k": np.arange(1000, dtype=np.int64), "v": np.arange(1000) * 0.5})
    ab = df[["a", "b"]]
    one = lambda x: {"value": np.atleast_1d(np.asarray(x, dtype=np.float64))}
    ser = lambda x: {"value": np.asarray(x, dtype=np.float64)}
    frm = lambda d: {c: d[c].to_numpy(dtype=np.float64) for c in d.columns}
    return {
        ("series", "sum"): lambda: one(s.sum()), ("series", "mean"): lambda: one(s.mean()),
        ("series", "std"): lambda: one(s.std()), ("series", "var"): lambda: one(s.var()),
        ("series", "min"): lambda: one(s.min()), ("series", "max"): lambda: one(s.max()),
        ("series", "median"): lambda: one(s.median()), ("series", "nunique"): lambda: one(pd.Series(k).nunique()),
        ("series", "corr"): lambda: one(s.corr(sb)),
        ("series", "cumsum"): lambda: ser(s.cumsum()), ("series", "shift"): lambda: ser(s.shift(1)),
        ("series", "diff"): lambda: ser(s.diff()), ("series", "abs"): lambda: ser(s.abs()),
        ("series", "add"): lambda: ser(s + sb), ("series", "mul_scalar"): lambda: ser(s * 2.5),
        ("series", "clip"): lambda: ser(s.clip(-50.0, 50.0)), ("series", "fillna"): lambda: ser(s.fillna(0.0)),
        ("series", "dropna"): lambda: ser(s.dropna()), ("series", "filter"): lambda: ser(sb[sb > 0.0]),
        ("series", "sort"): lambda: ser(s.sort_values(na_position="last")), ("series", "rank"): lambda: ser(s.rank()),
        ("series", "quantile"): lambda: ser(s.quantile([0.25, 0.5, 0.75])),
        ("series", "rolling_mean"): lambda: ser(s.rolling(10, min_periods=1).mean()),
        ("series", "ewm_mean"): lambda: ser(s.ewm(alpha=0.1).mean()),
        ("frame", "sum"): lambda: {c: one(v)["value"] for c, v in ab.sum().items()},
        ("frame", "mean"): lambda: {c: one(v)["value"] for c, v in ab.mean().items()},
        ("frame", "std"): lambda: {c: one(v)["value"] for c, v in ab.std().items()},
        ("frame", "corr"): lambda: frm(ab.corr()),
        ("frame", "group_sum"): lambda: frm(df.groupby("k", as_index=False).sum()),
        ("frame", "group_mean"): lambda: frm(df.groupby("k", as_index=False).mean()),
        ("frame", "group_count"): lambda: frm(df.groupby("k", as_index=False).count()),
        ("frame", "sort"): lambda: frm(df.sort_values("b")),
        ("frame", "filter"): lambda: frm(df[df["b"] > 0.0]),
        ("frame", "merge"): lambda: frm(df.merge(right, on="k", how="left")),
        ("frame", "dropna"): lambda: frm(df.dropna()), ("frame", "fillna"): lambda: frm(df.fillna(0.0)),
        ("frame", "cumsum"): lambda: frm(ab.cumsum()), ("frame", "shift"): lambda: frm(ab.shift(1)),
        ("frame", "rank"): lambda: frm(ab.rank()), ("frame", "drop_duplicates"): lambda: frm(df.drop_duplicates(subset=["k"])),
    }


SORT_ROWS = {"group_sum", "group_mean", "group_count", "merge"}


def compare(op, mine, theirs):
    """Returns (status, max_abs, max_rel, note)."""
    if mine is None:
        return "no result", None, None, "the PlussMic call raised an error"
    if op in SORT_ROWS:
        keys = list(theirs)
        def order(cols):
            ks = [cols[c] for c in keys if c in cols]
            return np.lexsort(tuple(np.nan_to_num(x, nan=1e300) for x in reversed(ks)))
    note = ""
    names = list(theirs.keys())
    common = [c for c in names if c in mine]
    if op.startswith("quantile") or (len(common) == 0 and len(mine) == 1 and len(theirs) == 1):
        common = [(list(theirs)[0], list(mine)[0])]
    else:
        common = [(c, c) for c in common]
        if op == "corr" or op in {"sum", "mean", "std"}:
            pass
    if not common:
        return "no result", None, None, "no common columns: " + ",".join(mine)
    # merge/group: align rows by sorting on the key columns
    perm_t = perm_m = None
    if op in SORT_ROWS:
        kcols = [c for c, _ in common if c in ("k",)] or [common[0][0]]
        perm_t = np.lexsort(tuple(np.nan_to_num(theirs[c], nan=1e300) for c in reversed(kcols)))
        perm_m = np.lexsort(tuple(np.nan_to_num(mine[c], nan=1e300) for c in reversed(kcols)))
    worst_abs = worst_rel = 0.0
    for ct, cm in common:
        x = mine[cm]; y = theirs[ct]
        if perm_m is not None:
            if len(x) != len(y): return "length differs", None, None, f"{cm}: {len(x)} vs {len(y)}"
            x = x[perm_m]; y = y[perm_t]
        if len(x) != len(y):
            return "length differs", None, None, f"{cm}: {len(x)} vs {len(y)}"
        nx, ny = np.isnan(x), np.isnan(y)
        if (nx != ny).any():
            return "missing differs", None, None, f"{cm}: {int((nx != ny).sum())} entries"
        m = ~nx
        if m.any():
            d = np.abs(x[m] - y[m]); worst_abs = max(worst_abs, float(d.max()))
            worst_rel = max(worst_rel, float((d / np.maximum(1.0, np.abs(y[m]))).max()))
    return ("match" if worst_rel <= 1e-8 else "differs"), worst_abs, worst_rel, note


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--rows", type=int, default=1000000)
    ap.add_argument("--repeats", type=int, default=5)
    ap.add_argument("--build-dir", default=os.path.join(tempfile.gettempdir(), "pandas_parity_build"))
    ap.add_argument("--folder", default=None, help="keep inputs and results here (default: a temporary folder)")
    ap.add_argument("--target", default="pandas_parity_bench")
    ap.add_argument("--project", default=ROOT, help="folder holding plussmap.toml that lists the target")
    ap.add_argument("--out", default=os.path.join(HERE, "results.json"))
    args = ap.parse_args()
    folder = args.folder or tempfile.mkdtemp(prefix="pandas_parity_")
    os.makedirs(folder, exist_ok=True)
    an, b, k = make_inputs(folder, args.rows)
    env = dict(os.environ); env.pop("PLUSS_DEPS", None)
    pluss = os.path.join(ROOT, "tool", "pluss")
    build = subprocess.run([pluss, "build", args.target, "--build-dir", args.build_dir], cwd=args.project, env=env,
                           capture_output=True, text=True)
    if build.returncode != 0:
        sys.stderr.write((build.stdout + build.stderr)[-3000:])
        sys.exit("the PlussMic benchmark did not build")
    sub = subprocess.run([os.path.join(args.build_dir, "bin", args.target), folder, str(args.rows), str(args.repeats)],
                         capture_output=True, text=True)
    sys.stdout.write(sub.stdout[-3000:]); sys.stderr.write(sub.stderr[-3000:])
    if sub.returncode != 0:
        sys.exit("the PlussMic benchmark did not run")
    ptimes = {}
    with open(os.path.join(folder, "pluss_timings.csv")) as f:
        for line in f:
            g, op, v = line.strip().split(",")
            ptimes[(g, op)] = None if v == "error" else float(v)
    rows = []
    for (g, op), fn in pandas_ops(an, b, k).items():
        theirs, t_pd = timed(fn, args.repeats)
        mine = read_pluss(folder, g, op) if ptimes.get((g, op)) is not None else None
        status, mabs, mrel, note = compare(op, mine, theirs)
        rows.append({"group": g, "op": op, "pandas_ms": t_pd, "pluss_ms": ptimes.get((g, op)), "status": status,
                     "max_abs": mabs, "max_rel": mrel, "note": note,
                     "length": int(len(next(iter(theirs.values()))))})
    meta = {"rows": args.rows, "repeats": args.repeats, "pandas": pd.__version__, "numpy": np.__version__,
            "python": platform.python_version(), "machine": platform.machine(), "system": platform.system(),
            "processor": platform.processor()}
    with open(args.out, "w") as f:
        json.dump({"meta": meta, "rows": rows}, f, indent=1)
    print("wrote", args.out)


if __name__ == "__main__":
    main()
