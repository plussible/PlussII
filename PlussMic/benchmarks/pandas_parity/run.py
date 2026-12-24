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


def pandas_ops(an, b, k, family="core"):
    s, sb = pd.Series(an), pd.Series(b)
    df = pd.DataFrame({"a": an, "b": b, "k": k})
    right = pd.DataFrame({"k": np.arange(1000, dtype=np.int64), "v": np.arange(1000) * 0.5})
    ab = df[["a", "b"]]
    one = lambda x: {"value": np.atleast_1d(np.asarray(x, dtype=np.float64))}
    ser = lambda x: {"value": np.asarray(x, dtype=np.float64)}
    frm = lambda d: {c: d[c].to_numpy(dtype=np.float64) for c in d.columns}
    core = {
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
        ("frame", "group_sum"): lambda: frm(df.groupby("k", as_index=False).sum().rename(columns=lambda c: c if c == "k" else c + "_sum")),
        ("frame", "group_mean"): lambda: frm(df.groupby("k", as_index=False).mean().rename(columns=lambda c: c if c == "k" else c + "_mean")),
        ("frame", "group_count"): lambda: frm(df.groupby("k", as_index=False).count().rename(columns=lambda c: c if c == "k" else c + "_count")),
        ("frame", "sort"): lambda: frm(df.sort_values("b")),
        ("frame", "filter"): lambda: frm(df[df["b"] > 0.0]),
        ("frame", "merge"): lambda: frm(df.merge(right, on="k", how="left")),
        ("frame", "dropna"): lambda: frm(df.dropna()), ("frame", "fillna"): lambda: frm(df.fillna(0.0)),
        ("frame", "cumsum"): lambda: frm(ab.cumsum()), ("frame", "shift"): lambda: frm(ab.shift(1)),
        ("frame", "rank"): lambda: frm(ab.rank()), ("frame", "drop_duplicates"): lambda: frm(df.drop_duplicates(subset=["k"])),
    }
    return {"core": lambda: core, "elementwise": lambda: elementwise_ops(an, b, k), "reductions": lambda: reduction_ops(an, b, k),
            "text": lambda: text_ops(an, b, k), "calendar": lambda: calendar_ops(an, b, k), "missing": lambda: missing_ops(an, b, k), "group": lambda: group_ops(an, b, k), "sort": lambda: sort_ops(an, b, k), "window": lambda: window_ops(an, b, k), "reshape": lambda: reshape_ops(an, b, k), "merge": lambda: merge_ops(an, b, k), "labels": lambda: labels_ops(an, b, k), "sql": lambda: sql_ops(an, b, k), "ts": lambda: ts_ops(an, b, k), "access": lambda: access_ops(an, b, k), "io": lambda: io_ops(an, b, k)}[family]()


class Lazy:
    def __init__(self, resolve):
        self.resolve = resolve


def reshape_ops(an, b, k):
    rows = min(len(an), 200000)
    i = np.arange(rows)
    r = (i % 1000).astype(np.float64); c = ((i // 1000) % 10).astype(np.float64)
    v = ((i * 37) % 1009) / 7.0
    w = ((i * 91) % 1013) / 3.0
    w = np.where((i % 31) == 5, np.nan, w)
    df = pd.DataFrame({"r": r, "c": c, "v": v, "w": w})
    uniq = df.iloc[:10000]
    wide = pd.DataFrame({"x%d" % j: ((np.arange(2000) * (j + 3)) % 997) / 5.0 for j in range(50)})
    name = lambda x: str(int(x)) if float(x).is_integer() else str(x)
    wideframe = lambda d: {name(c): d[c].to_numpy(dtype=np.float64) for c in d.columns}
    def pt(values, agg):
        d = df.pivot_table(index="r", columns="c", values=values, aggfunc=agg)
        return wideframe(d)
    def pt2():
        d = df.pivot_table(index="r", columns="c", values=["v", "w"], aggfunc="sum")
        return {"%s_sum :: %s" % (a, name(cc)): d[(a, cc)].to_numpy(dtype=np.float64) for a, cc in d.columns}
    def stack():
        d = df[["v", "w"]]
        return {"value": np.concatenate([d["v"].to_numpy(), d["w"].to_numpy()])}
    def lengthen():
        m = df.melt(id_vars=["r", "c"], value_vars=["v", "w"], var_name="feature", value_name="value")
        return {x: m[x].to_numpy(dtype=np.float64) for x in ("r", "c", "value")}
    ops = {}
    F = lambda nm, fn: ops.__setitem__(("frame", nm), fn)
    F("pivot_table__sum", lambda: pt("v", "sum"))
    F("pivot_table__mean", lambda: pt("v", "mean"))
    F("pivot_table__count", lambda: pt("w", "count"))
    F("pivot_table__min", lambda: pt("v", "min"))
    F("pivot_table__max", lambda: pt("v", "max"))
    F("pivot_table__two_values", pt2)
    F("pivot__plain", lambda: wideframe(uniq.pivot(index="r", columns="c", values="v")))
    F("stack__plain", stack)
    F("lengthen__plain", lengthen)
    F("transpose__plain", lambda: {str(j): wide.T[j].to_numpy(dtype=np.float64) for j in wide.T.columns})
    F("contingency__plain", lambda: wideframe(pd.crosstab(df["r"], df["c"])))
    return ops


def merge_ops(an, b, k):
    rows = min(len(an), 200000)
    i = np.arange(rows, dtype=np.int64)
    lv = ((i * 37) % 1009) / 7.0
    lv = np.where((i % 11) == 3, np.nan, lv)
    left = pd.DataFrame({"id": i, "k": (i * 7919) % 25000, "j": i % 4, "v": lv, "w": ((i * 91) % 1013) / 3.0})
    key = np.arange(5000, 30000, dtype=np.int64)
    right = pd.DataFrame({"k": key, "v": key * 0.25, "x": key * 0.5 + 1.0})
    right_named = right.rename(columns={"k": "rk", "v": "rv"})
    pk = np.repeat(key, 4); pj = np.tile(np.arange(4, dtype=np.int64), len(key))
    right_pairs = pd.DataFrame({"k": pk, "j": pj, "y": (pk * 4 + pj).astype(np.float64)})
    dk = np.repeat(key, 2)
    right_twice = pd.DataFrame({"k": dk, "z": dk.astype(np.float64) + np.tile([0.0, 0.5], len(key))})
    small_left, small_right = left.head(300), right.head(300)
    top = left.head(100000)[["id", "k", "v"]]
    bi = np.arange(100000)
    bottom = pd.DataFrame({"k": (bi % 977).astype(np.int64), "v": bi * 0.125, "z": (bi % 13).astype(np.float64)})
    qv = ((i * 53) % 997) / 3.0
    qv = np.where((i % 13) == 6, np.nan, qv)
    qpart = pd.DataFrame({"v": qv, "x": i * 0.5})
    lpart = left[["id", "v"]]
    frm = lambda d: {c: d[c].to_numpy(dtype=np.float64) for c in d.columns}
    sfx = ("", "_right")
    def left_only():
        m = left.merge(right[["k"]], on="k", how="left", indicator=True)
        return frm(m[m["_merge"] == "left_only"].drop(columns="_merge"))
    def right_only():
        m = left.merge(right, on="k", how="right", suffixes=sfx, indicator=True)
        m = m[m["_merge"] == "right_only"].drop(columns="_merge")
        return frm(m)
    def update(overwrite):
        d = lpart.copy(); d.update(qpart, overwrite=overwrite); return frm(d)
    ops = {}
    F = lambda nm, fn: ops.__setitem__(("frame", nm), fn)
    F("unify__inner", lambda: frm(left.merge(right, on="k", how="inner", suffixes=sfx)))
    F("unify__left", lambda: frm(left.merge(right, on="k", how="left", suffixes=sfx)))
    F("unify__right", lambda: frm(left.merge(right, on="k", how="right", suffixes=sfx)))
    F("unify__outer", lambda: frm(left.merge(right, on="k", how="outer", suffixes=sfx)))
    F("unify__left_only", left_only)
    F("unify__right_only", right_only)
    F("unify__cross", lambda: frm(small_left.merge(small_right, how="cross", suffixes=sfx)))
    F("unify__two_keys", lambda: frm(left.merge(right_pairs, on=["k", "j"], how="left", suffixes=sfx)))
    F("unify__renamed_keys", lambda: frm(left.merge(right_named, left_on="k", right_on="rk", how="left", suffixes=sfx)))
    F("unify__repeated_keys", lambda: frm(left.merge(right_twice, on="k", how="inner", suffixes=sfx)))
    F("extend__unite", lambda: frm(pd.concat([top, bottom], ignore_index=True, sort=False)))
    F("extend__common", lambda: frm(pd.concat([top, bottom], ignore_index=True, join="inner")))
    F("extend__keep_left", lambda: frm(pd.concat([top, bottom], ignore_index=True, sort=False)[list(top.columns)]))
    F("extend__keep_right", lambda: frm(pd.concat([top, bottom], ignore_index=True, sort=False)[list(bottom.columns)]))
    F("extend__fresh_cases", lambda: frm(pd.concat([top, bottom], ignore_index=True, sort=False)))
    F("join__plain", lambda: frm(lpart.join(qpart, lsuffix="", rsuffix="_right")))
    F("combine__features", lambda: frm(lpart.join(qpart, lsuffix="", rsuffix="_right")))
    F("combine__update", lambda: update(True))
    F("combine__update_fill", lambda: update(False))
    return ops


def sql_ops(an, b, k):
    import sqlite3
    rows = min(len(an), 200000)
    i = np.arange(rows, dtype=np.int64)
    lv = ((i * 37) % 1009) / 7.0
    lv = np.where((i % 11) == 3, np.nan, lv)
    df = pd.DataFrame({"id": i, "k": (i * 7919) % 25000, "v": lv, "w": ((i * 91) % 1013) / 3.0})
    key = np.arange(5000, 30000, dtype=np.int64)
    r = pd.DataFrame({"k": key, "x": key * 0.5 + 1.0})
    frm = lambda d: {c: d[c].to_numpy(dtype=np.float64) for c in d.columns}
    def run(statement, second=False):
        def call():
            con = sqlite3.connect(":memory:")
            try:
                df.to_sql("df", con, index=False)
                if second:
                    r.to_sql("r", con, index=False)
                return frm(pd.read_sql_query(statement, con))
            finally:
                con.close()
        return call
    ops = {}
    F = lambda nm, st, second=False: ops.__setitem__(("frame", nm), run(st, second))
    F("select__filter", "SELECT id, v FROM df WHERE w > 500 ORDER BY id")
    F("select__expression", "SELECT id, w * 2 + 1 AS y, CASE WHEN w > 500 THEN 1 ELSE 0 END AS f FROM df ORDER BY id")
    F("select__order_limit", "SELECT id, w FROM df ORDER BY w DESC, id LIMIT 1000")
    F("aggregate__whole", "SELECT AVG(w) AS a, MAX(v) AS m, COUNT(v) AS c, SUM(w) AS s FROM df")
    F("aggregate__group", "SELECT k, SUM(v) AS s, COUNT(*) AS n FROM df GROUP BY k ORDER BY k")
    F("aggregate__having", "SELECT k, AVG(w) AS a FROM df GROUP BY k HAVING COUNT(*) > 7 ORDER BY k")
    F("select__distinct", "SELECT DISTINCT k FROM df ORDER BY k")
    F("join__second_source", "SELECT df.id AS id, r.x AS x FROM df JOIN r ON df.k = r.k ORDER BY df.id", True)
    F("join__left", "SELECT df.id AS id, r.x AS x FROM df LEFT JOIN r ON df.k = r.k ORDER BY df.id", True)
    return ops


def ts_ops(an, b, k):
    rows = min(len(an), 200000)
    i = np.arange(rows, dtype=np.int64)
    left_ns = (1600000000 + i * 60 + (i * 7) % 13 + (i // 1000) * 3000) * 10**9
    av = ((i * 37) % 1009) / 7.0 + 1.0
    bv = ((i * 91) % 1013) / 3.0 + 1.0
    av = np.where((i % 13) == 5, np.nan, av)
    j = np.arange(rows // 2, dtype=np.int64)
    right_ns = left_ns[2 * j]
    off_ns = right_ns + 25 * 10**9
    wv = ((j * 53) % 997) / 5.0 + 1.0
    p = (i * 7919) % rows
    ix = lambda ns: pd.DatetimeIndex(pd.to_datetime(ns, unit="ns"))
    L, R, O, U = ix(left_ns), ix(right_ns), ix(off_ns), ix(left_ns[p])
    a_s, b_s = pd.Series(av, index=L), pd.Series(bv, index=L)
    w_s, w_o = pd.Series(wv, index=R), pd.Series(wv, index=O)
    half = rows // 2
    a_h = a_s.iloc[:half]
    shuf = pd.Series(bv[p], index=U)
    lf = pd.DataFrame({"a": av, "b": bv}, index=L)
    rf = pd.DataFrame({"a": wv, "b": wv * 2.0}, index=R)
    of = pd.DataFrame({"a": wv, "b": wv * 2.0}, index=O)
    uf = pd.DataFrame({"v": bv[p]}, index=U)
    val = lambda x: {"value": np.asarray(x, dtype=np.float64)}
    frm = lambda d: {c: d[c].to_numpy(dtype=np.float64) for c in d.columns}
    ops = {}
    S = lambda nm, fn: ops.__setitem__(("series", nm), fn)
    F = lambda nm, fn: ops.__setitem__(("frame", nm), fn)
    other = lambda: w_s.reindex(a_h.index)
    for nm, fn in [("add", lambda x, y: x + y), ("sub", lambda x, y: x - y), ("mul", lambda x, y: x * y), ("div", lambda x, y: x / y),
                   ("eq", lambda x, y: x == y), ("ne", lambda x, y: x != y), ("lt", lambda x, y: x < y), ("le", lambda x, y: x <= y),
                   ("gt", lambda x, y: x > y), ("ge", lambda x, y: x >= y)]:
        cmp_op = nm in ("eq", "ne", "lt", "le", "gt", "ge")
        keep = (lambda res, x, y: res.astype(np.float64).where(x.notna() & y.notna())) if cmp_op else (lambda res, x, y: res)
        S(nm + "__exact", (lambda fn=fn, keep=keep: (lambda y: val(keep(fn(a_h, y), a_h, y)))(other())))
        F(nm + "__exact", (lambda fn=fn, keep=keep: (lambda r: {c: keep(fn(lf[c], r[c]), lf[c], r[c]).to_numpy(dtype=np.float64) for c in lf.columns})(rf.reindex(L))))
    S("add__backward", lambda: val(a_h + w_o.reindex(a_h.index, method="ffill")))
    F("add__backward", lambda: (lambda r: {c: (lf[c] + r[c]).to_numpy() for c in lf.columns})(of.reindex(L, method="ffill")))
    S("align_to__exact", lambda: val(w_s.reindex(L))); S("align_to__backward", lambda: val(w_o.reindex(L, method="ffill")))
    S("align_to__forward", lambda: val(w_o.reindex(L, method="bfill"))); S("align_to__nearest", lambda: val(w_o.reindex(L, method="nearest")))
    F("align_to__exact", lambda: frm(rf.reindex(L))); F("align_to__backward", lambda: frm(of.reindex(L, method="ffill")))
    F("align_to__forward", lambda: frm(of.reindex(L, method="bfill"))); F("align_to__nearest", lambda: frm(of.reindex(L, method="nearest")))
    S("fill_gaps__forward", lambda: val(a_s.ffill())); S("fill_gaps__backward", lambda: val(a_s.bfill()))
    S("fill_gaps__zero", lambda: val(a_s.fillna(0.0))); S("fill_gaps__constant", lambda: val(a_s.fillna(2.5)))
    F("fill_gaps__forward", lambda: frm(lf.ffill())); F("fill_gaps__backward", lambda: frm(lf.bfill())); F("fill_gaps__zero", lambda: frm(lf.fillna(0.0)))
    S("sort__ascending", lambda: val(shuf.sort_index())); S("sort__descending", lambda: val(shuf.sort_index(ascending=False)))
    F("sort__ascending", lambda: frm(uf.sort_index())); F("sort__descending", lambda: frm(uf.sort_index(ascending=False)))
    def zscore(x):
        r = x.rolling(20, min_periods=1)
        s = r.std()
        return ((x - r.mean()) / s).where(s > 1e-12)
    S("zscore_rolling__plain", lambda: val(zscore(b_s)))
    F("zscore_rolling__plain", lambda: {"b": zscore(b_s).to_numpy()})
    def weigh():
        w = [1.0, 2.0, 3.0, 4.0, 5.0]
        x = bv
        num = np.zeros(rows); den = np.zeros(rows)
        for back in range(5):
            wt = w[4 - back]
            num[back:] += wt * x[: rows - back]; den[back:] += wt
        return {"b": num / den}
    F("weigh__mean", weigh)
    for nm, fn in [("sum", "sum"), ("mean", "mean"), ("count", "count"), ("first", "first")]:
        S("resample__" + nm, (lambda fn=fn: val(getattr(a_s.resample("5min"), fn)())))
    S("resample__max", lambda: val(a_s.resample("1h").max()))
    F("resample__sum", lambda: frm(lf.resample("5min").sum())); F("resample__mean", lambda: frm(lf.resample("5min").mean()))
    F("asfreq__last", lambda: frm(lf.resample("5min").last().ffill()))
    F("insert_gaps__plain", lambda: frm(lf.reindex(lf.resample("5min").asfreq().index)))
    gid = i % 2000
    gdf = pd.DataFrame({"g": gid, "value": bv, "t": L})
    def window(agg):
        tmax = gdf.groupby("g")["t"].transform("max")
        inside = gdf[gdf["t"] > tmax - pd.Timedelta(hours=2)]
        out = getattr(inside.groupby("g")["value"], agg)()
        return {"g": out.index.to_numpy(dtype=np.float64), agg + "_value": out.to_numpy(dtype=np.float64)}
    for agg in ("mean", "sum", "min", "max", "count"):
        F("window__" + agg, (lambda agg=agg: window(agg)))
    for nm in ("sum", "mean", "min", "max", "first", "last", "count"):
        F("resampler__" + nm, (lambda nm=nm: frm(getattr(lf.resample("5min"), nm)())))
    F("resampler__asfreq", lambda: frm(lf.resample("5min").asfreq())); F("resampler__ffill", lambda: frm(lf.resample("5min").ffill()))
    F("resampler__bfill", lambda: frm(lf.resample("5min").bfill())); F("resampler__nearest", lambda: frm(lf.resample("5min").nearest()))
    return ops


def access_ops(an, b, k):
    R = min(len(an), 200000)
    i = np.arange(R, dtype=np.int64)
    qty = (i * 13) % 50 + 1
    grp = (i * 7) % 1000
    amount = ((i * 37) % 1009) / 7.0 + 0.5
    price = ((i * 91) % 1013) / 3.0
    amount_nan = np.where((i % 17) == 3, np.nan, amount)
    city = np.array(["c%02d" % (j % 50) for j in range(R)], dtype=object)
    num_text = np.array(["%.3f" % x for x in amount], dtype=object)
    two_text = np.array(["%.2f" % x for x in price], dtype=object)
    secs = 1600000000 + i * 61
    iso = pd.Series(pd.to_datetime(secs, unit="s")).dt.strftime("%Y-%m-%dT%H:%M:%SZ")
    dur_ns = i * 1500000000
    tf = pd.DataFrame({"id": i, "city": city, "amount": amount_nan, "qty": qty, "grp": grp})
    tn = tf[["id", "amount", "qty"]]
    f64 = lambda x: np.asarray(x, dtype=np.float64)
    import zlib
    def code(x):
        raw = str(x).encode("utf-8")
        return float(zlib.crc32(raw)) + 4294967296.0 * (len(raw) % 4096)
    class Deferred:
        # a conversion done after the timing: the call itself is timed, its text checksum or epoch conversion is not
        def __init__(self, arr, fn=None):
            self.arr, self.fn = arr, fn
        def resolve(self):
            return self.fn(self.arr) if self.fn else np.array([code(x) for x in self.arr], dtype=np.float64)
    text = lambda arr: Deferred(arr)
    val = lambda x: {"value": f64(x)}
    ops = {}
    S = lambda nm, fn: ops.__setitem__(("series", nm), fn)
    F = lambda nm, fn: ops.__setitem__(("frame", nm), fn)
    cols = lambda d: {c: f64(d[c]) for c in d.columns}
    epoch_s = lambda x: f64((pd.to_datetime(x, utc=True) - pd.Timestamp("1970-01-01", tz="UTC")).dt.total_seconds())
    # casts
    S("cast_series__text", lambda: val(pd.to_numeric(pd.Series(num_text))))
    S("cast_note__integers", lambda: {"value": text(pd.Series(i).astype(str))})
    S("cast_timeline__iso", lambda: val(epoch_s(iso)))
    S("cast_duration__nanos", lambda: val(pd.to_timedelta(dur_ns, unit="ns").total_seconds() * 1e9))
    F("cast_series__text", lambda: {"first": f64(pd.to_numeric(pd.Series(num_text))), "second": f64(pd.to_numeric(pd.Series(two_text)))})
    F("cast_note__integers", lambda: {"first": text(pd.Series(i).astype(str)), "second": text(pd.Series(qty).astype(str))})
    F("cast_timeline__iso", lambda: {"first": epoch_s(iso), "second": epoch_s(iso)})
    F("cast_duration__nanos", lambda: {"first": f64(dur_ns), "second": f64(dur_ns)})
    # Shelf methods
    ps = pd.Series(price)
    S("bucketize__bins", lambda: val(pd.cut(ps, [0.0, 50.0, 100.0, 200.0, 337.0], labels=[0, 1, 2, 3], right=True, include_lowest=True).astype(float)))
    S("select__conditions", lambda: val(np.select([ps < 100.0, ps < 250.0], [ps * 0.0, ps * 0.0 + 1.0], default=2.0)))
    def weigh():
        w = [1.0, 2.0, 3.0, 4.0]
        num = np.zeros(R); den = np.zeros(R)
        for back in range(4):
            wt = w[3 - back]
            num[back:] += wt * price[: R - back]; den[back:] += wt
        return val(num / den)
    S("weigh__trailing", weigh)
    for nm, fn in [("sum", "sum"), ("mean", "mean"), ("min", "min"), ("max", "max")]:
        S("window__" + nm, (lambda fn=fn: val(getattr(ps.rolling(10, min_periods=1), fn)())))
    S("append__plain", lambda: val(np.concatenate([amount_nan, price])))
    S("astype__float32", lambda: val(ps.astype(np.float32)))
    S("astype__float64", lambda: val(pd.Series(i).astype(np.float64)))
    S("framerize__plain", lambda: val(ps.to_frame("price")["price"]))
    S("has__value", lambda: val(pd.Series(qty).isin([7]).astype(float)))
    S("has__values", lambda: val(pd.Series(qty).isin([3, 7, 11]).astype(float)))
    S("has__text", lambda: val(pd.Series(city).isin(["c07"]).astype(float)))
    S("length__text", lambda: val(pd.Series(city).str.len()))
    S("fillnull___zero", lambda: (lambda t: val(t.fillna(0.0)))(pd.Series(amount_nan).copy()))
    S("transform__column", lambda: val(ps * 2.0))
    # per-cell callbacks: 20,000 rows
    M = min(R, 20000)
    jm = np.arange(M, dtype=np.int64)
    mx = ((jm * 37) % 1009) / 7.0
    my = ((jm * 91) % 1013) / 3.0
    small = pd.DataFrame({"x": mx, "y": my})
    S("map__cells", lambda: val(pd.Series(mx).map(lambda x: x * 2.0)))
    S("transform__cells", lambda: val(pd.Series(mx).map(lambda x: x * 2.0)))
    F("map__cells", lambda: cols(small.map(lambda x: x * 2.0)))
    # DataFrame methods
    mask = tf["qty"] > 25
    perm_a = (i * 7919) % R
    perm_b = (i * 104729 + 13) % R
    lf_df = tn.set_axis(perm_a)
    lfb_df = tn.set_axis(perm_b)
    ordered_df = tf[["qty", "amount", "id"]].set_axis(perm_a)
    anycols = lambda d: {c: (f64(d[c]) if d[c].dtype.kind in "fiub" else (text(d[c]) if d[c].dtype == object else f64(d[c]))) for c in d.columns}
    F("aggregate__three", lambda: {"total": f64([tn["amount"].sum()]), "avg": f64([tn["amount"].mean()]), "n": f64([tn["qty"].count()])})
    F("align__labels", lambda: cols(lf_df.reindex(perm_b[: R // 2])))
    F("assign__column", lambda: cols(tn.assign(total=tn["amount"] * tn["qty"])))
    F("astype__float32", lambda: cols(tn.astype(np.float32)))
    F("bucketize__bins", lambda: {c: f64(pd.cut(tn[c], [0.0, 10.0, 50.0, 100.0, 150.0], labels=[0, 1, 2, 3], right=True, include_lowest=True).astype(float)) for c in ("amount", "qty")})
    F("conform__reference", lambda: cols(ordered_df.reindex(index=perm_b, columns=["id", "amount", "qty"])))
    F("copy__plain", lambda: anycols(tf.copy()))
    F("drop__two", lambda: anycols(tf.drop(columns=["city", "grp"])))
    F("encode__onehot", lambda: anycols(pd.get_dummies(tf, columns=["city"], prefix="city", dtype=float)))
    F("encode__ordinal", lambda: {"city": f64(tf["city"].astype("category").cat.codes)})
    tf_changed = tf.copy(); tf_changed["qty"] = tf_changed["qty"] + 1
    tf_same = tf.copy()
    F("equals__same", lambda: {"value": f64([float(tf.equals(tf_same))])})
    F("equals__different", lambda: {"value": f64([float(tf.equals(tf_changed))])})
    F("factor__city", lambda: (lambda cu: {"codes": f64(cu[0]), "levels": text(cu[1])})(pd.factorize(tf["city"])))
    F("fillnull___zero", lambda: (lambda t: (t.fillna(0.0, inplace=True), cols(t))[1])(tn.copy()))
    S("get__column", lambda: val(tf.get("amount")))
    F("has__number", lambda: cols(tn.isin([7.0]).astype(float).where(tn.notna())))
    F("has__text", lambda: {"city": f64(tf["city"].isin(["c07"]).astype(float))})
    F("insert__column", lambda: (lambda t: (t.insert(1, "double", t["amount"] * 2.0), anycols(t))[1])(tf.copy()))
    def put_mask():
        t = tn.copy(); t.loc[mask, "amount"] = 999.0
        return cols(t)
    F("put___mask", put_mask)
    F("query__expression", lambda: cols(tn.query("amount > 50 and qty < 20")))
    F("rename__one", lambda: anycols(tf.rename(columns={"amount": "revenue"})))
    F("rename___one", lambda: (lambda t: (t.rename(columns={"amount": "revenue"}, inplace=True), anycols(t))[1])(tf.copy()))
    F("reorder__names", lambda: anycols(tf[["qty", "amount", "id", "city", "grp"]]))
    F("set__column", lambda: (lambda t: (t.__setitem__("profit", tf["amount"] * 0.1), anycols(t))[1])(tf.copy()))
    F("set___column", lambda: (lambda t: (t.__setitem__("amount", tf["qty"] * 1.5), anycols(t))[1])(tf.copy()))
    F("transform__clip", lambda: cols(tn.clip(0.0, 100.0)))
    F("where__mask", lambda: cols(tn[mask]))
    F("zoom__block", lambda: anycols(tf.iloc[1000:101000, 1:4]))
    F("tally__grp", lambda: (lambda vc: {"grp": f64(vc.index), "count": f64(vc.values)})(tf["grp"].value_counts().sort_index().sort_values(ascending=False, kind="stable")))
    F("window__specs", lambda: {"s": f64(tn["amount"].rolling(10, min_periods=1).sum())})
    upd_df = pd.DataFrame({"id": i, "amount": amount_nan * 0.5, "qty": qty * 2.0}).set_axis(perm_b)
    def update_other():
        t = lf_df.astype(float).copy(); t.update(upd_df.astype(float))
        return cols(t)
    F("update__other", update_other)
    F("match__unite", lambda: cols(lf_df.align(lfb_df)[0].reindex(lf_df.index)))
    cx = (i % 97).astype(np.float64); cy = (i % 89).astype(np.float64)
    pa = pd.DataFrame({"x": cx, "y": cy}); pb = pa * 10.0; pd_ = pa * 0.0 - 1.0
    c1 = (tf["qty"] < 10).to_numpy(); c2 = (tf["qty"] < 30).to_numpy()
    F("select__conditions", lambda: {c: f64(np.select([c1, c2], [pa[c].to_numpy(), pb[c].to_numpy()], default=pd_[c].to_numpy())) for c in ("x", "y")})
    F("matrix__floats", lambda: {"value": f64(pa.to_numpy().ravel())})
    # ---- column selection, case selection, contingency tables, labels, builders
    channels = np.array(["Cash", "Card", "Mobile", "Bank"], dtype=object)
    channel = channels[(i * 7 + i // 3) % 4]
    weekend = np.where((i // 7) % 3 == 0, "yes", "no").astype(object)
    region = np.array(["r%d" % (j % 10) for j in range(R)], dtype=object)
    acct = np.array(["a%06d" % j for j in range(R)], dtype=object)
    student = np.array(["s%05d" % (j // 5) for j in range(R)], dtype=object)
    term = np.array(["t%d" % (j % 5) for j in range(R)], dtype=object)
    sf = pd.DataFrame({"region": region, "channel": channel, "weekend": weekend, "city_name": city, "sales_qty": qty, "sales_amount": price,
                       "price_unit": price * 0.5, "when_at": pd.to_datetime(secs, unit="s"), "took_for": pd.to_timedelta(dur_ns, unit="ns")})
    def mixcols(d):
        out = {}
        for c in d.columns:
            col = d[c]
            if col.dtype.kind == "M": out[c] = Deferred(col.to_numpy(), lambda a: a.astype("datetime64[ns]").astype("int64").astype(np.float64) / 1e9)
            elif col.dtype.kind == "m": out[c] = Deferred(col.to_numpy(), lambda a: a.astype("timedelta64[ns]").astype("int64").astype(np.float64))
            elif col.dtype.kind in "fiub": out[c] = f64(col)
            else: out[c] = text(col)
        return out
    def labcols(d, label):
        out = mixcols(d)
        out["label"] = text(label) if len(label) and isinstance(label[0], str) else f64(label)
        return out
    F("feataxis_like__text", lambda: mixcols(sf.filter(like="sales")))
    F("feataxis_prefix__text", lambda: mixcols(sf.add_prefix("sales_")))
    F("feataxis_suffix__text", lambda: mixcols(sf.add_suffix("_at")))
    F("feataxis_match__text", lambda: mixcols(sf.filter(regex="^(sales|price)_")))
    F("feataxis_series__text", lambda: mixcols(sf.select_dtypes(["integer", "floating"], exclude=["timedelta"])))
    F("feataxis_note__text", lambda: mixcols(sf.select_dtypes(include=["object", "string"])))
    F("feataxis_timeline__text", lambda: mixcols(sf.select_dtypes("datetime")))
    F("feataxis_duration__text", lambda: mixcols(sf.select_dtypes("timedelta")))
    picks = (np.arange(5000, dtype=np.int64) * 7907) % R
    F("case_at__row", lambda: mixcols(sf.iloc[[1234]]))
    F("case_slice__range", lambda: mixcols(sf.iloc[1000:101000]))
    F("case_take__rows", lambda: mixcols(sf.take(picks)))
    F("case_where__mask", lambda: mixcols(sf[sf["sales_qty"] > 25]))
    F("case_labels__one", lambda: mixcols(sf[sf["region"] == "r3"]))
    F("case_pick__one", lambda: mixcols(sf[sf["region"] == "r3"]))
    cityS = pd.Series(city, name="city_name"); chanS = pd.Series(channel, name="channel"); weekS = pd.Series(weekend, name="weekend")
    def ct_frame(x):
        return mixcols(x.reset_index())
    F("contingency_freq__plain", lambda: ct_frame(pd.crosstab(cityS, chanS)))
    F("contingency_share__plain", lambda: ct_frame(pd.crosstab(cityS, chanS, normalize=True)))
    F("contingency_to_frame__rows", lambda: ct_frame(pd.crosstab([cityS, weekS], chanS)))
    F("contingency_marginalize__one", lambda: ct_frame(pd.crosstab(cityS, chanS)))
    yes = (weekend == "yes")
    all_cities = np.unique(city); all_channels = np.unique(channel)
    F("contingency_slice__one", lambda: ct_frame(pd.crosstab(cityS[yes], chanS[yes]).reindex(index=all_cities, columns=all_channels, fill_value=0).rename_axis(index="city_name", columns="channel")))
    S("contingency_to_array__plain", lambda: val(pd.crosstab(cityS, chanS).to_numpy().ravel()))
    S("label_set__text", lambda: {"value": text(pd.Series(price, index=region).index.to_numpy())})
    S("label_pos__one", lambda: val(np.flatnonzero(pd.Series(price, index=region).index.to_numpy() == "r3")))
    S("labels_isnull__plain", lambda: val(pd.Index(acct).isna().astype(float)))
    S("labels_notnull__plain", lambda: val(pd.Index(acct).notna().astype(float)))
    S("labels_fillnull__text", lambda: {"value": text(pd.Index(acct).fillna("none").to_numpy())})
    S("labels_pos__one", lambda: val(np.flatnonzero(pd.Index(acct).to_numpy() == "a004321")))
    feats = sf.drop(columns=["region", "channel"])
    lab2 = np.array([a + "/" + b for a, b in zip(region, channel)], dtype=object)
    F("labels_codes__plain", lambda: {"region": f64(pd.factorize(region)[0]), "channel": f64(pd.factorize(channel)[0]), "label": text(lab2)})
    def levels():
        ra, ch = pd.unique(region), pd.unique(channel)
        n = max(len(ra), len(ch))
        pad = lambda v: text(list(v) + [""] * (n - len(v)))
        return {"region": pad(ra), "channel": pad(ch), "label": f64(np.arange(n))}
    F("labels_levels__plain", levels)
    joined = lambda m: np.array([code("/".join(t)) for t in m], dtype=np.float64)
    def mi_ops(fn):
        # the table's features go through unchanged; the labels are rebuilt from the two levels as pandas does with a MultiIndex
        def run():
            mi = fn(pd.MultiIndex.from_arrays([region, channel], names=["region", "channel"]))
            out = mixcols(feats)
            out["label"] = Deferred(mi, (lambda m: np.array([code(x) for x in m], dtype=np.float64)) if mi.nlevels == 1 else joined)
            return out
        return run
    F("labels_drop__level", mi_ops(lambda m: m.droplevel("region")))
    F("labels_order__levels", mi_ops(lambda m: m.reorder_levels(["channel", "region"])))
    F("labels_swap__levels", mi_ops(lambda m: m.swaplevel("region", "channel")))
    F("labels_rename__level", mi_ops(lambda m: m.set_names(["area", "channel"])))
    M2 = min(R, 20000)
    sv = pd.DataFrame({"v": price[:M2]})
    tagged = np.array([a + "!" for a in acct[:M2]], dtype=object)
    S("label_map__tag", lambda: {"value": text(pd.Series(price[:M2], index=acct[:M2]).index.map(lambda x: x + "!").to_numpy())})
    F("labels_map__tag", lambda: labcols(sv, np.array([a + "!" for a in acct[:M2]], dtype=object)))
    stu = pd.DataFrame({"student": student, "term": term, "score": ((i * 53) % 101).astype(float)})
    def unstack():
        w = stu.set_index(["student", "term"])["score"].unstack("term")
        w = w.loc[pd.unique(student)]
        return labcols(w.reset_index(drop=True), np.array(w.index, dtype=object))
    F("unstack__term", unstack)
    S("sort_asc__plain", lambda: val(np.sort(price, kind="stable")))
    S("sort_desc__plain", lambda: val(pd.Series(price).sort_values(ascending=False, kind="stable")))
    F("sort_within__city", lambda: mixcols(sf.sort_values(["city_name", "sales_amount"], ascending=[True, False], kind="stable")))
    own = (i * 7919) % 200003; want = (i * 104729) % 210000
    S("align__labels", lambda: val(pd.Series(price, index=own).reindex(want)))
    def settle(fn):
        def run():
            res = fn()
            if any(isinstance(v, Deferred) for v in res.values()):
                return Lazy(lambda: {k: (v.resolve() if isinstance(v, Deferred) else v) for k, v in res.items()})
            return res
        return run
    return {key: settle(fn) for key, fn in ops.items()}


FOLDER = None


def io_frame(rows):
    i = np.arange(rows, dtype=np.int64)
    amount = ((i * 37) % 1009) / 7.0 + 0.5
    amount[(i % 17) == 3] = np.nan
    return pd.DataFrame({"id": i, "city": np.array(["c%02d" % (j % 50) for j in range(rows)], dtype=object), "amount": amount, "qty": (i * 13) % 50 + 1})


def write_io_inputs(folder, rows):
    d = io_frame(min(rows, 200000))
    d.to_csv(os.path.join(folder, "io_in.csv"), index=False)
    d.to_csv(os.path.join(folder, "io_in.txt"), index=False, sep="\t")
    d.to_json(os.path.join(folder, "io_in.json"), orient="records")


def io_ops(an, b, k):
    import zlib
    inp = lambda name: os.path.join(FOLDER, name)
    out = lambda name: os.path.join(FOLDER, name)
    def code(x):
        raw = str(x).encode("utf-8")
        return float(zlib.crc32(raw)) + 4294967296.0 * (len(raw) % 4096)
    def table(d):
        # numbers are read as they are; the checksum of the text happens after the timing
        plain = {c: d[c].to_numpy(dtype=np.float64) for c in d.columns if d[c].dtype.kind in "fiub"}
        words = {c: d[c].tolist() for c in d.columns if d[c].dtype.kind not in "fiub"}
        return Lazy(lambda: {**plain, **{c: np.array([code(x) for x in v], dtype=np.float64) for c, v in words.items()}}) if words else plain
    ops = {}
    F = lambda nm, fn: ops.__setitem__(("frame", nm), fn)
    F("load_csv__plain", lambda: table(pd.read_csv(inp("io_in.csv"))))
    F("load__csv", lambda: table(pd.read_csv(inp("io_in.csv"))))
    F("load_txt__tab", lambda: table(pd.read_csv(inp("io_in.txt"), sep="\t")))
    F("load_json__records", lambda: table(pd.read_json(inp("io_in.json"), orient="records")))
    source = pd.read_csv(inp("io_in.csv"))
    # the pandas writers write their own files; the values compared are what pandas reads back from the file PlussMic wrote
    def saving(write, name, read):
        def run():
            write(out("pandas_io_" + name))
            return Lazy(lambda: (lambda t: t.resolve() if isinstance(t, Lazy) else t)(table(read(out("pluss_io_" + name)))))
        return run
    F("save_csv__plain", saving(lambda p: source.to_csv(p, index=False), "save.csv", pd.read_csv))
    F("save_as__csv", saving(lambda p: source.to_csv(p, index=False), "save_as.csv", pd.read_csv))
    F("save_txt__tab", saving(lambda p: source.to_csv(p, index=False, sep="\t"), "save.txt", lambda p: pd.read_csv(p, sep="\t")))
    F("save_json__records", saving(lambda p: source.to_json(p, orient="records"), "save.json", lambda p: pd.read_json(p, orient="records")))
    return ops


def labels_ops(an, b, k):
    rows = min(len(an), 200000)
    i = np.arange(rows, dtype=np.int64)
    lab = (i * 7919) % 150000
    ulab = (i * 7919) % 200003
    nlab = lab.astype(np.float64)
    nlab = np.where((i % 31) == 9, np.nan, nlab)
    av = ((i * 37) % 1009) / 7.0
    bv = ((i * 91) % 1013) / 3.0
    glab, hlab = i % 500, (i // 500) % 400
    other = np.array([j * 5 if j < 30000 else 150000 + j for j in range(60000)], dtype=np.int64)
    targets = np.array([j * 37 if j % 2 == 0 else 160000 + j for j in range(3000)], dtype=np.int64)
    positions = (np.arange(5000, dtype=np.int64) * 7907) % rows
    new = (np.arange(rows, dtype=np.int64) * 104729) % 210000
    idx = pd.Index(lab)
    nidx = pd.Index(nlab)
    col = pd.Series(bv, index=lab)
    ucol = pd.Series(bv, index=ulab)
    tab = pd.DataFrame({"a": av, "b": bv}, index=lab)
    utab = pd.DataFrame({"a": av, "b": bv}, index=ulab)
    gtab = pd.DataFrame({"g": glab, "h": hlab, "a": av, "b": bv}).set_index(["g", "h"])
    sorted_lab = np.sort(lab, kind="stable")
    val = lambda x: {"value": np.asarray(x, dtype=np.float64)}
    one = lambda x: {"value": np.atleast_1d(np.asarray(x, dtype=np.float64))}
    frm = lambda d: {c: d[c].to_numpy(dtype=np.float64) for c in d.columns}
    uniq = pd.unique(lab)
    uother = pd.unique(other)
    def find():
        first = pd.Series(np.arange(rows), index=idx)
        first = first[~idx.duplicated()]
        return val(first.reindex(targets).fillna(-1).to_numpy())
    def freq():
        counts = pd.Series(lab).value_counts(sort=False).reindex(uniq)
        return val(counts.sort_values(ascending=False, kind="stable").to_numpy())
    ops = {}
    def both(name, fn, shelf=True, frame=True):
        if shelf: ops[("series", name)] = fn
        if frame: ops[("frame", name)] = fn
    both("duplicated__first", lambda: val(idx.duplicated(keep="first")))
    both("duplicated__last", lambda: val(idx.duplicated(keep="last")))
    both("repeated__plain", lambda: val(idx.duplicated(keep=False)))
    both("distinct__plain", lambda: val(idx.unique()))
    ops[("series", "distinct__keep_null")] = lambda: val(nidx.unique())
    ops[("series", "isnull__plain")] = lambda: val(nidx.isna())
    ops[("series", "notnull__plain")] = lambda: val(~nidx.isna())
    ops[("series", "fillnull__plain")] = lambda: val(bv.copy())
    both("has__values", lambda: val(idx.isin(other)))
    both("find__targets", find)
    both("intersect__plain", lambda: val(uniq[np.isin(uniq, other)]))
    both("diff__plain", lambda: val(uniq[~np.isin(uniq, other)]))
    both("symdiff__plain", lambda: val(np.concatenate([uniq[~np.isin(uniq, other)], uother[~np.isin(uother, uniq)]])))
    both("unite__plain", lambda: val(np.concatenate([uniq, uother[~np.isin(uother, uniq)]])))
    both("take__plain", lambda: val(idx.take(positions)))
    both("slice__position", lambda: val(idx[1000:151000]))
    both("values__plain", lambda: val(idx.to_numpy()))
    both("freq__plain", freq)
    ops[("series", "sort__ascending")] = lambda: val(col.sort_index(kind="stable"))
    ops[("series", "sort__descending")] = lambda: val(col.sort_index(ascending=False, kind="stable"))
    ops[("series", "reset__plain")] = lambda: val(col.reset_index(drop=True))
    ops[("series", "monotonic__unsorted")] = lambda: one(idx.is_monotonic_increasing)
    ops[("series", "monotonic__sorted")] = lambda: one(pd.Index(sorted_lab).is_monotonic_increasing)
    ops[("series", "align__plain")] = lambda: val(ucol.reindex(new))
    ops[("frame", "part__level")] = lambda: val(gtab.index.get_level_values("h"))
    ops[("frame", "sort__ascending")] = lambda: frm(tab.sort_index(kind="stable"))
    ops[("frame", "sort__descending")] = lambda: frm(tab.sort_index(ascending=False, kind="stable"))
    ops[("frame", "sort__two_levels")] = lambda: frm(gtab.sort_index(kind="stable"))
    ops[("frame", "set__shelf")] = lambda: frm(tab)
    ops[("frame", "reset__plain")] = lambda: frm(tab.reset_index(drop=True))
    ops[("frame", "align__plain")] = lambda: frm(utab.reindex(new))
    ops[("frame", "monotonic__unsorted")] = lambda: one(idx.is_monotonic_increasing)
    return ops


def window_ops(an, b, k):
    s, sb = pd.Series(an), pd.Series(b)
    above = sb.abs() + 1.0
    ab = pd.DataFrame({"a": an, "b": b})
    above2 = pd.DataFrame({"a": above.to_numpy(), "b": (above * 2.0).to_numpy()})
    ser = lambda x: {"value": np.asarray(x, dtype=np.float64)}
    frm = lambda d: {c: d[c].to_numpy(dtype=np.float64) for c in d.columns}
    ops = {}
    S = lambda name, fn: ops.__setitem__(("series", name), fn)
    F = lambda name, fn: ops.__setitem__(("frame", name), fn)
    one = dict(min_periods=1)
    S("lag__one", lambda: ser(s.shift(1))); S("lag__five", lambda: ser(s.shift(5)))
    S("lead__one", lambda: ser(s.shift(-1))); S("lead__five", lambda: ser(s.shift(-5)))
    S("diff__three", lambda: ser(s.diff(3)))
    S("returns__positive", lambda: ser(above.pct_change())); S("returns__five", lambda: ser(above.pct_change(5)))
    S("log_returns__positive", lambda: ser(np.log(above).diff()))
    S("rolling__sum", lambda: ser(s.rolling(10, **one).sum()))
    S("rolling__min", lambda: ser(s.rolling(10, **one).min())); S("rolling__max", lambda: ser(s.rolling(10, **one).max()))
    S("rolling__std", lambda: ser(s.rolling(10, min_periods=2).std())); S("rolling__var", lambda: ser(s.rolling(10, min_periods=2).var()))
    S("rolling__mean_wide", lambda: ser(s.rolling(1000, **one).mean()))
    S("rolling__sum_min_count", lambda: ser(s.rolling(10, min_periods=8).sum()))
    S("expanding__mean", lambda: ser(s.expanding(**one).mean())); S("expanding__sum", lambda: ser(s.expanding(**one).sum()))
    S("expanding__max", lambda: ser(s.expanding(**one).max()))
    S("ewm__std", lambda: ser(sb.ewm(alpha=0.1).std())); S("ewm__var", lambda: ser(sb.ewm(alpha=0.1).var()))
    S("ewm__not_adjusted", lambda: ser(sb.ewm(alpha=0.1, adjust=False).mean()))
    S("ewm__ignore_nulls", lambda: ser(s.ewm(alpha=0.1, ignore_na=True).mean()))
    S("ewm__alpha_large", lambda: ser(s.ewm(alpha=0.9).mean()))
    F("lag__one", lambda: frm(ab.shift(1))); F("lead__five", lambda: frm(ab.shift(-5))); F("diff__one", lambda: frm(ab.diff()))
    F("returns__positive", lambda: frm(above2.pct_change())); F("log_returns__positive", lambda: frm(np.log(above2).diff()))
    F("rolling__mean", lambda: frm(ab.rolling(10, **one).mean())); F("rolling__sum", lambda: frm(ab.rolling(10, **one).sum()))
    F("rolling__min", lambda: frm(ab.rolling(10, **one).min())); F("rolling__max", lambda: frm(ab.rolling(10, **one).max()))
    F("expanding__mean", lambda: frm(ab.expanding(**one).mean()))
    F("ewm__mean", lambda: frm(ab.ewm(alpha=0.1).mean()))
    return ops


def sort_ops(an, b, k):
    import zlib
    rows = min(len(an), 200000)
    names = pd.Series(["item-%d" % ((i * 7919) % 5000) for i in range(rows)], dtype=object)
    tf = pd.DataFrame({"t": names, "row": np.arange(rows, dtype=np.float64)})
    s, sb, sk = pd.Series(an), pd.Series(b), pd.Series(k)
    df = pd.DataFrame({"a": an, "b": b, "k": k})
    ab = df[["a", "b"]]
    ser = lambda x: {"value": np.asarray(x, dtype=np.float64)}
    frm = lambda d: {c: d[c].to_numpy(dtype=np.float64) for c in d.columns}
    pos = lambda d: {"value": d.index.to_numpy(dtype=np.float64)}

    def code(x):
        raw = str(x).encode("utf-8")
        return float(zlib.crc32(raw)) + 4294967296.0 * (len(raw) % 4096)

    # The checksum of each string is computed after the clock stops: the call returns a Lazy and main() resolves it.
    tvec = lambda series: Lazy(lambda: {"value": np.array([code(x) for x in series], dtype=np.float64)})
    tcols = lambda d: Lazy(lambda: {str(c): (np.array([code(x) for x in d[c]], dtype=np.float64) if d[c].dtype == object else d[c].to_numpy(dtype=np.float64)) for c in d.columns})
    ops = {}
    S = lambda name, fn: ops.__setitem__(("series", name), fn)
    F = lambda name, fn: ops.__setitem__(("frame", name), fn)
    st = dict(kind="stable")
    S("arrange__plain", lambda: ser(sb.sort_values(**st))); S("arrange__descending", lambda: ser(sb.sort_values(ascending=False, **st)))
    S("arrange__ties", lambda: ser(sk.sort_values(**st))); S("arrange__ties_descending", lambda: ser(sk.sort_values(ascending=False, **st)))
    S("arrange__nulls_last", lambda: ser(s.sort_values(na_position="last", **st))); S("arrange__nulls_first", lambda: ser(s.sort_values(na_position="first", **st)))
    S("arrange__descending_nulls_last", lambda: ser(s.sort_values(ascending=False, na_position="last", **st)))
    S("arrange__descending_nulls_first", lambda: ser(s.sort_values(ascending=False, na_position="first", **st)))
    S("arrange__text", lambda: tvec(names.sort_values(**st))); S("arrange__text_descending", lambda: tvec(names.sort_values(ascending=False, **st)))
    S("order__plain", lambda: pos(df.sort_values("b", **st))); S("order__ties", lambda: pos(df.sort_values("k", **st)))
    S("order__nulls_first", lambda: pos(df.sort_values("a", na_position="first", **st)))
    S("order__two_keys", lambda: pos(df.sort_values(["k", "b"], **st)))
    F("sort__plain", lambda: frm(df.sort_values("b", **st))); F("sort__descending", lambda: frm(df.sort_values("b", ascending=False, **st)))
    F("sort__ties", lambda: frm(df.sort_values("k", **st))); F("sort__ties_descending", lambda: frm(df.sort_values("k", ascending=False, **st)))
    F("sort__nulls_last", lambda: frm(df.sort_values("a", na_position="last", **st)))
    F("sort__ascending", lambda: frm(df.sort_values("b", **st)))
    F("sort__nulls_first", lambda: frm(df.sort_values("a", na_position="first", **st)))
    F("sort__descending_nulls_first", lambda: frm(df.sort_values("a", ascending=False, na_position="first", **st)))
    F("sort__two_keys", lambda: frm(df.sort_values(["k", "b"], **st)))
    F("sort__two_keys_descending", lambda: frm(df.sort_values(["k", "b"], ascending=False, **st)))
    F("sort__then", lambda: frm(df.sort_values(["k", "b"], **st)))
    F("sort__then_descending", lambda: frm(df.sort_values(["k", "b"], ascending=[True, False], **st)))
    F("sort__head", lambda: frm(df.sort_values("b", **st).head(1000))); F("sort__tail", lambda: frm(df.sort_values("b", **st).tail(1000)))
    F("sort__two_keys_head", lambda: frm(df.sort_values(["k", "b"], **st).head(1000)))
    F("arrange__frame", lambda: frm(df.sort_values("b", **st))); F("arrange__frame_two", lambda: frm(df.sort_values(["k", "b"], **st)))
    F("arrange__frame_specs", lambda: frm(df.sort_values(["k", "b"], ascending=[True, False], **st)))
    F("arrange__frame_nulls_first", lambda: frm(ab.sort_values("a", na_position="first", **st)))
    F("sort__text", lambda: tcols(tf.sort_values("t", **st))); F("sort__text_descending", lambda: tcols(tf.sort_values("t", ascending=False, **st)))
    return ops


def missing_ops(an, b, k):
    n = len(an)
    idx = np.arange(n)
    a_clean = np.sin(idx * 0.001) * 100.0 + (idx % 97)
    cx = a_clean.copy(); cy = a_clean.copy()
    cx[idx % 53 == 3] = np.nan; cx[idx % 59 == 5] = np.inf; cx[idx % 61 == 11] = -np.inf
    cy = cx.copy(); cy[(idx % 53 != 3) & (idx % 11 == 0)] = np.nan
    mixed_values = cx.copy(); mixed_values[np.isnan(an)] = np.nan
    s, sb, sk = pd.Series(an), pd.Series(b), pd.Series(k)
    scx, smix = pd.Series(cx), pd.Series(mixed_values)
    ab = pd.DataFrame({"a": an, "b": b}); kf = pd.DataFrame({"k": k})
    xf = pd.DataFrame({"x": cx, "y": cy}); mf = pd.DataFrame({"m": mixed_values, "b": b})
    rounded = sb.round(0)
    picks = (np.arange(100000) * 7919) % n
    m_big = (sb > 10.0)
    cond2 = np.repeat(m_big.to_numpy()[:, None], 2, axis=1)
    kval = sk.astype("float64")
    one = lambda x: {"value": np.atleast_1d(np.asarray(x, dtype=np.float64))}
    ser = lambda x: {"value": np.asarray(x, dtype=np.float64)}
    frm = lambda d: {c: d[c].to_numpy(dtype=np.float64) for c in d.columns}
    bad = lambda x: x.isna() | np.isinf(x)
    ops = {}
    S = lambda name, fn: ops.__setitem__(("series", name), fn)
    F = lambda name, fn: ops.__setitem__(("frame", name), fn)
    S("isnull__plain", lambda: ser(s.isna())); S("notnull__plain", lambda: ser(s.notna()))
    S("isnan__plain", lambda: ser(np.isnan(scx))); S("notnan__plain", lambda: ser(~np.isnan(scx)))
    S("isinf__plain", lambda: ser(np.isinf(scx))); S("notinf__plain", lambda: ser(~np.isinf(scx)))
    S("isposinf__plain", lambda: ser(np.isposinf(scx))); S("isneginf__plain", lambda: ser(np.isneginf(scx)))
    S("isfinite__plain", lambda: ser(np.isfinite(scx))); S("invalid__plain", lambda: ser(bad(smix)))
    S("nnull__plain", lambda: one(s.isna().sum())); S("nnan__plain", lambda: one(np.isnan(scx).sum()))
    S("nposinf__plain", lambda: one(np.isposinf(scx).sum())); S("nneginf__plain", lambda: one(np.isneginf(scx).sum()))
    S("fillnan__plain", lambda: ser(scx.where(~np.isnan(scx), 0.0))); S("fillinf__plain", lambda: ser(scx.where(~np.isinf(scx), 0.0)))
    S("fillposinf__plain", lambda: ser(scx.where(~np.isposinf(scx), 1.0))); S("fillneginf__plain", lambda: ser(scx.where(~np.isneginf(scx), -1.0)))
    S("fillinvalid__plain", lambda: ser(smix.where(~bad(smix), 7.0)))
    S("dropnan__plain", lambda: ser(scx[~np.isnan(scx)])); S("dropinf__plain", lambda: ser(scx[~np.isinf(scx)]))
    S("dropposinf__plain", lambda: ser(scx[~np.isposinf(scx)])); S("dropneginf__plain", lambda: ser(scx[~np.isneginf(scx)]))
    S("dropinvalid__plain", lambda: ser(smix[~bad(smix)]))
    S("ffill__plain", lambda: ser(s.ffill())); S("ffill__limit", lambda: ser(s.ffill(limit=2)))
    S("bfill__plain", lambda: ser(s.bfill())); S("bfill__limit", lambda: ser(s.bfill(limit=2)))
    S("interp__plain", lambda: ser(s.interpolate())); S("interp__limit", lambda: ser(s.interpolate(limit=2)))
    runs = pd.Series(np.where((idx % 101 >= 10) & (idx % 101 <= 14), np.nan, a_clean))
    S("ffill__run", lambda: ser(runs.ffill())); S("ffill__run_limit", lambda: ser(runs.ffill(limit=2)))
    S("bfill__run", lambda: ser(runs.bfill())); S("bfill__run_limit", lambda: ser(runs.bfill(limit=2)))
    S("interp__run", lambda: ser(runs.interpolate())); S("interp__run_limit", lambda: ser(runs.interpolate(limit=2)))
    S("replace__number", lambda: ser(sk.replace(5, 500)))
    S("put__shelf", lambda: ser(sb.mask(m_big, kval))); S("put__scalar", lambda: ser(sb.mask(m_big, -1.0)))
    S("put__null", lambda: ser(sb.mask(m_big)))
    S("duplicated__first", lambda: ser(rounded.duplicated())); S("duplicated__last", lambda: ser(rounded.duplicated(keep="last")))
    S("repeated__plain", lambda: ser(rounded.duplicated(keep=False))); S("distinct__plain", lambda: ser(rounded.drop_duplicates()))
    S("freq__plain", lambda: ser(rounded.value_counts().sort_values(ascending=False)))
    S("take__plain", lambda: ser(sb.iloc[picks])); S("head__plain", lambda: ser(sb.head(100000))); S("tail__plain", lambda: ser(sb.tail(100000)))
    S("slice__plain", lambda: ser(sb.iloc[1000:900000])); S("view__plain", lambda: ser(sb.iloc[1000:900000]))
    S("top__plain", lambda: ser(sb.nlargest(1000))); S("bottom__plain", lambda: ser(sb.nsmallest(1000)))
    F("isnull__plain", lambda: frm(ab.isna())); F("notnull__plain", lambda: frm(ab.notna()))
    F("isnan__plain", lambda: frm(np.isnan(xf))); F("notnan__plain", lambda: frm(~np.isnan(xf)))
    F("isinf__plain", lambda: frm(np.isinf(xf))); F("notinf__plain", lambda: frm(~np.isinf(xf)))
    F("isposinf__plain", lambda: frm(np.isposinf(xf))); F("isneginf__plain", lambda: frm(np.isneginf(xf)))
    F("invalid__plain", lambda: frm(bad(mf)))
    F("fillnan__plain", lambda: frm(xf.where(~np.isnan(xf), 0.0))); F("fillinf__plain", lambda: frm(xf.where(~np.isinf(xf), 0.0)))
    F("fillposinf__plain", lambda: frm(xf.where(~np.isposinf(xf), 1.0))); F("fillneginf__plain", lambda: frm(xf.where(~np.isneginf(xf), -1.0)))
    F("fillinvalid__plain", lambda: frm(mf.where(~bad(mf), 7.0)))
    F("fillnull__features", lambda: frm(ab.fillna({"a": 0.0})))
    F("dropnan__any", lambda: frm(xf[~np.isnan(xf).any(axis=1)])); F("dropnan__all", lambda: frm(xf[~np.isnan(xf).all(axis=1)]))
    F("dropinf__any", lambda: frm(xf[~np.isinf(xf).any(axis=1)])); F("dropposinf__any", lambda: frm(xf[~np.isposinf(xf).any(axis=1)]))
    F("dropneginf__any", lambda: frm(xf[~np.isneginf(xf).any(axis=1)])); F("dropinvalid__any", lambda: frm(mf[~bad(mf).any(axis=1)]))
    F("dropnull__all", lambda: frm(ab.dropna(how="all"))); F("dropnull__threshold", lambda: frm(ab.dropna(thresh=2)))
    F("dropnull__subset", lambda: frm(ab.dropna(subset=["a"])))
    F("ffill__plain", lambda: frm(ab.ffill())); F("ffill__limit", lambda: frm(ab.ffill(limit=2)))
    F("bfill__plain", lambda: frm(ab.bfill())); F("bfill__limit", lambda: frm(ab.bfill(limit=2)))
    F("interp__plain", lambda: frm(ab.interpolate())); F("interp__limit", lambda: frm(ab.interpolate(limit=2)))
    F("replace__number", lambda: frm(kf.replace(5, 500)))
    F("mask__plain", lambda: frm(ab.mask(cond2))); F("put__shelf", lambda: frm(ab.mask(cond2, np.repeat(kval.to_numpy()[:, None], 2, axis=1))))
    F("put__scalar", lambda: frm(ab.mask(cond2, -1.0)))
    F("drop_duplicates__first", lambda: frm(kf.drop_duplicates())); F("drop_duplicates__last", lambda: frm(kf.drop_duplicates(keep="last")))
    F("duplicated__first", lambda: ser(kf.duplicated())); F("duplicated__last", lambda: ser(kf.duplicated(keep="last")))
    F("repeated__plain", lambda: ser(kf.duplicated(keep=False)))
    F("freq__plain", lambda: ser(kf.value_counts().sort_values(ascending=False)))
    F("take__plain", lambda: frm(ab.iloc[picks])); F("head__plain", lambda: frm(ab.head(100000))); F("tail__plain", lambda: frm(ab.tail(100000)))
    F("slice__plain", lambda: frm(ab.iloc[1000:900000])); F("view__plain", lambda: frm(ab.iloc[1000:900000]))
    F("top__plain", lambda: frm(ab.nlargest(1000, "b"))); F("bottom__plain", lambda: frm(ab.nsmallest(1000, "b")))
    return ops


GROUP_SORTED = set()


def group_ops(an, b, k):
    n = len(an)
    idx = np.arange(n)
    t = idx // 1000
    mu = np.where(t % 2 == 0, 7, (t % 5) + 10).astype(np.int64)
    r3 = (t % 2).astype(np.int64)
    j = idx % 3
    null = np.isnan(an)
    kn = pd.array(np.where(null, np.nan, k.astype(np.float64)))
    df = pd.DataFrame({"a": an, "b": b, "k": k, "j": j, "mu": mu, "r3": r3, "kn": kn})
    gf_a = df[["a", "b", "k"]]
    keep_flags = (np.arange(1000) % 3) != 0
    frm = lambda d: {c: d[c].to_numpy(dtype=np.float64) for c in d.columns}
    ops = {}
    def G(name, fn, sort=True):
        ops[("frame", name)] = fn
        if sort: GROUP_SORTED.add(name)
    def H(name, fn, sort=True):
        ops[("series", name)] = fn
        if sort: GROUP_SORTED.add(name)
    keycols = {"k", "j", "kn"}
    def named(d, op):  # the value columns are named feature_op, as PlussMic names them
        d = d.rename(columns={c: f"{c}_{op}" for c in d.columns if c not in keycols})
        return frm(d)
    cols = ["a", "b"]
    G("count__plain", lambda: named(gf_a.groupby("k", as_index=False)[cols].count(), "count"))
    G("ndistinct__plain", lambda: named(gf_a.groupby("k", as_index=False)[cols].nunique(), "ndistinct"))
    G("sum__plain", lambda: named(gf_a.groupby("k", as_index=False)[cols].sum(), "sum"))
    G("mean__plain", lambda: named(gf_a.groupby("k", as_index=False)[cols].mean(), "mean"))
    G("median__plain", lambda: named(gf_a.groupby("k", as_index=False)[cols].median(), "median"))
    G("min__plain", lambda: named(gf_a.groupby("k", as_index=False)[cols].min(), "min"))
    G("max__plain", lambda: named(gf_a.groupby("k", as_index=False)[cols].max(), "max"))
    G("std__plain", lambda: named(gf_a.groupby("k", as_index=False)[cols].std(), "std"))
    G("var__plain", lambda: named(gf_a.groupby("k", as_index=False)[cols].var(), "var"))
    G("mode__plain", lambda: frm(df.groupby("k")["mu"].agg(lambda x: x.mode().iloc[0]).rename("mu_mode").reset_index()))
    def ties():
        vc = df.groupby("k")["r3"].value_counts()
        mx = vc.groupby(level=0).transform("max")
        out = vc[vc == mx].reset_index()
        return frm(out[["k", "r3"]].rename(columns={"r3": "r3_mode_ties"}))
    G("mode_ties__plain", ties)
    G("sum__two_keys", lambda: named(df.groupby(["k", "j"], as_index=False)[cols].sum(), "sum"))
    G("mean__sorted", lambda: named(gf_a.groupby("k", as_index=False, sort=True)[cols].mean(), "mean"))
    # A sum over no values is a missing cell in PlussMic and 0 in pandas (min_count=0): compared with pandas min_count=1.
    G("sum__keepnull", lambda: named(df.groupby("kn", as_index=False, dropna=False)[["a"]].sum(min_count=1), "sum"))
    G("sum__dropnull", lambda: named(df.groupby("kn", as_index=False, dropna=True)[["a"]].sum(min_count=1), "sum"))
    G("agg__specs", lambda: frm(gf_a.groupby("k", as_index=False).agg(total=("a", "sum"), avg=("b", "mean"), n=("a", "count"))))
    G("transform__specs", lambda: frm(pd.DataFrame({"a_mean": gf_a.groupby("k")["a"].transform("mean"), "b_max": gf_a.groupby("k")["b"].transform("max")})), sort=False)
    def filt():
        keys = np.unique(k)  # groups in first-seen order of k: k[0..999] covers every key once
        first_seen = pd.unique(k)
        keep_keys = first_seen[keep_flags]
        return frm(gf_a[np.isin(k, keep_keys)])
    G("filter__groups", filt, sort=False)
    sa, sb, sm = df["a"], df["b"], df["mu"]
    sg = lambda s: s.groupby(df["k"])
    def _shelf_frame(fn, name):
        r = fn().reset_index()
        r.columns = ["k", name]
        return {c: r[c].to_numpy(dtype=np.float64) for c in r.columns}
    for name, op in [("count", "count"), ("ndistinct", "nunique"), ("sum", "sum"), ("mean", "mean"), ("median", "median"),
                     ("min", "min"), ("max", "max"), ("std", "std"), ("var", "var")]:
        H(name + "__plain", (lambda op=op, name=name: _shelf_frame(lambda: getattr(sg(sa), op)(), "a_" + name)))
    H("mode__plain", lambda: _shelf_frame(lambda: sg(sm).agg(lambda x: x.mode().iloc[0]), "mu_mode"))
    H("agg__specs", lambda: frm(sb.groupby(df["k"]).agg(total="sum", avg="mean").reset_index()))
    H("transform__op", lambda: {"value": sg(sb).transform("mean").to_numpy(dtype=np.float64)}, sort=False)
    H("transform__specs", lambda: {"b_sum": sg(sb).transform("sum").to_numpy(dtype=np.float64), "b_n": sg(sb).transform("count").to_numpy(dtype=np.float64)}, sort=False)
    H("filter__groups", lambda: {"value": sb[np.isin(k, pd.unique(k)[keep_flags])].to_numpy(dtype=np.float64)}, sort=False)
    return ops



def calendar_ops(an, b, k):
    import zlib, zoneinfo
    rows = min(len(an), 500000)
    ns = (1600000000 + np.arange(rows, dtype=np.int64) * 2113) * 1000000000
    stamp = pd.to_datetime(ns, unit="ns")
    gone = (np.arange(rows) % 40) == 39
    ev = pd.Series(stamp).mask(gone)
    ev2 = pd.Series(stamp + pd.Timedelta(hours=36)).mask(gone)
    ef = pd.DataFrame({"first": ev, "second": ev2})
    nat = ev.isna()
    num = lambda x: {"value": np.asarray(x, dtype=np.float64)}

    def seconds(x):
        x = pd.Series(x)
        out = (x.astype("int64") // 1000000000).astype(np.float64) if x.dt.tz is None else (x.dt.tz_convert("UTC").astype("int64") // 1000000000).astype(np.float64)
        return out.mask(x.isna()).to_numpy()

    def code(x):
        if x is None or (isinstance(x, float) and np.isnan(x)):
            return np.nan
        raw = str(x).encode("utf-8")
        return float(zlib.crc32(raw)) + 4294967296.0 * (len(raw) % 4096)

    text = lambda series: Lazy(lambda: {"value": np.array([code(x) for x in series], dtype=np.float64)})
    flag = lambda series: num(series.astype("float64").mask(nat))
    ops = {}
    S = lambda name, fn: ops.__setitem__(("series", name), fn)
    F = lambda name, fn: ops.__setitem__(("frame", name), fn)
    S("isnat__plain", lambda: num(ev.isna())); S("valid__plain", lambda: num(ev.notna()))
    S("year__plain", lambda: num(ev.dt.year)); S("month__plain", lambda: num(ev.dt.month)); S("day__plain", lambda: num(ev.dt.day))
    S("hour__plain", lambda: num(ev.dt.hour)); S("minute__plain", lambda: num(ev.dt.minute)); S("second__plain", lambda: num(ev.dt.second))
    S("weekday__plain", lambda: num(ev.dt.weekday)); S("yearday__plain", lambda: num(ev.dt.dayofyear)); S("quarter__plain", lambda: num(ev.dt.quarter))
    S("week__plain", lambda: num(ev.dt.isocalendar().week.astype("float64")))
    S("weekend__plain", lambda: flag(ev.dt.weekday >= 5)); S("month_start__plain", lambda: flag(ev.dt.is_month_start))
    S("month_end__plain", lambda: flag(ev.dt.is_month_end)); S("leap__plain", lambda: flag(ev.dt.is_leap_year))
    S("weekday_name__plain", lambda: text(ev.dt.day_name())); S("month_name__plain", lambda: text(ev.dt.month_name()))
    S("fmt__plain", lambda: text(ev.dt.strftime("%Y-%m-%d %H:%M:%S")))
    S("iso__plain", lambda: text(ev.dt.strftime("%Y-%m-%dT%H:%M:%S") + ".000000000+00:00"))
    S("epoch__seconds", lambda: num(seconds(ev))); S("epoch__millis", lambda: num(seconds(ev) * 1000.0))
    S("epoch__days", lambda: num(np.floor(seconds(ev) / 86400.0)))
    S("span__days", lambda: num((ev2 - ev).dt.days.astype("float64"))); S("span__seconds", lambda: num((ev2 - ev).dt.total_seconds()))
    for name, unit in [("hour", "h"), ("day", "D")]:
        S("floor__" + name, (lambda unit=unit: num(seconds(ev.dt.floor(unit)))))
        S("ceil__" + name, (lambda unit=unit: num(seconds(ev.dt.ceil(unit)))))
        S("round__" + name, (lambda unit=unit: num(seconds(ev.dt.round(unit)))))
    S("date__plain", lambda: num(seconds(ev.dt.normalize())))
    S("time__plain", lambda: num((ev.dt.hour * 3600 + ev.dt.minute * 60 + ev.dt.second).astype("float64")))
    S("shift__days", lambda: num(seconds(ev + pd.DateOffset(days=3)))); S("shift__months", lambda: num(seconds(ev + pd.DateOffset(months=2))))
    S("shift__years", lambda: num(seconds(ev + pd.DateOffset(years=1)))); S("shift__hours", lambda: num(seconds(ev - pd.Timedelta(hours=5))))
    S("period__month", lambda: num(seconds(ev.dt.to_period("M").dt.start_time))); S("period__year", lambda: num(seconds(ev.dt.to_period("Y").dt.start_time)))
    S("tz__hour", lambda: num(ev.dt.tz_localize("UTC").dt.tz_convert(zoneinfo.ZoneInfo("America/New_York")).dt.hour))
    S("tz__date", lambda: num(seconds(ev.dt.tz_localize("UTC").dt.tz_convert(zoneinfo.ZoneInfo("Asia/Kolkata")).dt.normalize())))
    S("utc__hour", lambda: num(ev.dt.tz_localize("UTC").dt.tz_convert(zoneinfo.ZoneInfo("Europe/Paris")).dt.tz_convert("UTC").dt.hour))
    F("year__plain", lambda: {c: ef[c].dt.year.to_numpy(dtype=np.float64) for c in ef}); F("month__plain", lambda: {c: ef[c].dt.month.to_numpy(dtype=np.float64) for c in ef})
    F("weekday__plain", lambda: {c: ef[c].dt.weekday.to_numpy(dtype=np.float64) for c in ef})
    F("floor__hour", lambda: {c: seconds(ef[c].dt.floor("h")) for c in ef})
    F("fmt__plain", lambda: (lambda formatted: Lazy(lambda: {c: np.array([code(x) for x in v], dtype=np.float64) for c, v in formatted.items()}))({c: ef[c].dt.strftime("%Y-%m-%d") for c in ef}))
    F("shift__days", lambda: {c: seconds(ef[c] + pd.DateOffset(days=3)) for c in ef}); F("epoch__seconds", lambda: {c: seconds(ef[c]) for c in ef})
    ef2 = pd.DataFrame({"first": ev2, "second": ev2})
    each = lambda fn: {c: np.asarray(fn(ef[c]), dtype=np.float64) for c in ef}
    flagc = lambda fn: {c: fn(ef[c]).astype("float64").mask(ef[c].isna()).to_numpy() for c in ef}
    def textc(fn):
        made = {c: fn(ef[c]) for c in ef}  # the text is made inside the timed call; only its checksum is taken afterwards
        return Lazy(lambda: {c: np.array([code(x) for x in v], dtype=np.float64) for c, v in made.items()})
    ny = zoneinfo.ZoneInfo("America/New_York")
    local = lambda x: x.dt.tz_localize(ny, ambiguous=np.ones(len(x), dtype=bool), nonexistent="shift_forward")
    S("localize__new_york", lambda: num(seconds(local(ev))))
    S("span__days_reversed", lambda: num((ev - ev2).dt.days.astype("float64")))
    F("localize__new_york", lambda: {c: seconds(local(ef[c])) for c in ef})
    F("isnat__plain", lambda: {c: ef[c].isna().to_numpy(dtype=np.float64) for c in ef}); F("valid__plain", lambda: {c: ef[c].notna().to_numpy(dtype=np.float64) for c in ef})
    F("day__plain", lambda: each(lambda x: x.dt.day)); F("hour__plain", lambda: each(lambda x: x.dt.hour))
    F("minute__plain", lambda: each(lambda x: x.dt.minute)); F("second__plain", lambda: each(lambda x: x.dt.second))
    F("yearday__plain", lambda: each(lambda x: x.dt.dayofyear)); F("quarter__plain", lambda: each(lambda x: x.dt.quarter))
    F("week__plain", lambda: each(lambda x: x.dt.isocalendar().week.astype("float64")))
    F("weekend__plain", lambda: flagc(lambda x: x.dt.weekday >= 5)); F("month_start__plain", lambda: flagc(lambda x: x.dt.is_month_start))
    F("month_end__plain", lambda: flagc(lambda x: x.dt.is_month_end)); F("leap__plain", lambda: flagc(lambda x: x.dt.is_leap_year))
    F("weekday_name__plain", lambda: textc(lambda x: x.dt.day_name())); F("month_name__plain", lambda: textc(lambda x: x.dt.month_name()))
    F("iso__plain", lambda: textc(lambda x: x.dt.strftime("%Y-%m-%dT%H:%M:%S") + ".000000000+00:00"))
    F("span__days", lambda: {c: (ef2[c] - ef[c]).dt.days.to_numpy(dtype=np.float64) for c in ef})
    F("ceil__hour", lambda: {c: seconds(ef[c].dt.ceil("h")) for c in ef}); F("round__hour", lambda: {c: seconds(ef[c].dt.round("h")) for c in ef})
    F("date__plain", lambda: {c: seconds(ef[c].dt.normalize()) for c in ef})
    F("time__plain", lambda: each(lambda x: (x.dt.hour * 3600 + x.dt.minute * 60 + x.dt.second).astype("float64")))
    F("period__month", lambda: {c: seconds(ef[c].dt.to_period("M").dt.start_time) for c in ef})
    F("tz__hour", lambda: each(lambda x: x.dt.tz_localize("UTC").dt.tz_convert(ny).dt.hour))
    F("utc__hour", lambda: each(lambda x: x.dt.tz_localize("UTC").dt.tz_convert(zoneinfo.ZoneInfo("Europe/Paris")).dt.tz_convert("UTC").dt.hour))
    return ops


def text_ops(an, b, k):
    import base64, zlib
    rows = min(len(an), 200000)
    forms = ["  Item-%d alpha_%d  ", "  ITEM-%d Alpha_%d  ", " item-%d ALPHA_%d "]
    tv = [None if i % 50 == 49 else forms[i % 3] % ((i * 7919) % 1000, i % 7) for i in range(rows)]
    uv = [("cafe\u0301 %d" if i % 2 == 0 else "caf\u00e9 %d") % ((i * 7919) % 1000) for i in range(rows)]
    tags = ["red", "green", "blue", "cyan", "amber", "plum"]
    gv = [tags[i % 6] + "|" + tags[(i * 7 + 3) % 6] for i in range(rows)]
    t, u, g = pd.Series(tv, dtype=object), pd.Series(uv, dtype=object), pd.Series(gv, dtype=object)
    tdf = pd.DataFrame({"t": t, "u": u})

    def code(x):
        if x is None or (isinstance(x, float) and np.isnan(x)):
            return np.nan
        raw = str(x).encode("utf-8")
        return float(zlib.crc32(raw)) + 4294967296.0 * (len(raw) % 4096)

    def tcode(series):
        if series.dtype == object and series.dropna().map(lambda x: isinstance(x, (bool, np.bool_, int, float))).all():
            return series.astype(np.float64).to_numpy()
        if series.dtype == object:
            return np.array([code(x) for x in series], dtype=np.float64)
        return series.to_numpy(dtype=np.float64)

    # The checksum of each string is computed after the clock stops: the call returns a Lazy and main() resolves it.
    tvec = lambda series: Lazy(lambda: {"value": tcode(series)})
    tcols = lambda d: Lazy(lambda: {str(c): tcode(d[c]) for c in d.columns})
    parts = lambda d: d.rename(columns=lambda c: f"part_{c}")
    ops = {}
    S = lambda name, fn: ops.__setitem__(("series", name), fn)
    F = lambda name, fn: ops.__setitem__(("frame", name), fn)
    S("strip__plain", lambda: tvec(t.str.strip())); S("strip__chars", lambda: tvec(t.str.strip(" Ii")))
    S("lstrip__plain", lambda: tvec(t.str.lstrip())); S("lstrip__chars", lambda: tvec(t.str.lstrip(" Ii")))
    S("rstrip__plain", lambda: tvec(t.str.rstrip())); S("rstrip__chars", lambda: tvec(t.str.rstrip(" 3")))
    S("lower__plain", lambda: tvec(t.str.lower())); S("upper__plain", lambda: tvec(t.str.upper()))
    S("casefold__plain", lambda: tvec(t.str.casefold())); S("titlecase__plain", lambda: tvec(t.str.title()))
    S("length__plain", lambda: tvec(t.str.len()))
    S("starts__plain", lambda: tvec(t.str.startswith("  Item"))); S("ends__plain", lambda: tvec(t.str.endswith("  ")))
    S("has__literal", lambda: tvec(t.str.contains("alpha", regex=False)))
    S("has__ignorecase", lambda: tvec(t.str.contains("alpha", case=False, regex=False)))
    S("has__regex", lambda: tvec(t.str.contains("item-[0-9]+ ", case=False, regex=True)))
    S("count__literal", lambda: tvec(t.str.count("a"))); S("count__regex", lambda: tvec(t.str.count("[0-9]+")))
    S("matches__search", lambda: tvec(t.str.match("  Item")))
    S("matches__full", lambda: tvec(t.str.fullmatch("  Item-[0-9]+ alpha_[0-9]  ")))
    S("fullmatch__plain", lambda: tvec(t.str.fullmatch(" *[Ii][Tt][Ee][Mm]-[0-9]+ [A-Za-z]+_[0-9] *")))
    S("replace__literal", lambda: tvec(t.str.replace("Item", "Thing", regex=False)))
    S("replace__regex", lambda: tvec(t.str.replace("[0-9]+", "#", regex=True)))
    S("pad__left", lambda: tvec(t.str.pad(30, side="right"))); S("pad__right", lambda: tvec(t.str.pad(30, side="left", fillchar="*")))
    S("pad__center", lambda: tvec(t.str.center(30, "*")))
    S("chars__window", lambda: tvec(t.str.slice(2, 10))); S("chars__tail", lambda: tvec(t.str.slice(-5)))
    S("chars__step", lambda: tvec(t.str.slice(0, None, 2)))
    for form in ["NFC", "NFD", "NFKC", "NFKD"]:
        S("normalize__" + form.lower(), (lambda form=form: tvec(u.str.normalize(form))))
    S("encode__base64", lambda: tvec(u.map(lambda x: base64.b64encode(x.encode("utf-8")).decode("ascii"))))
    S("split__delimiter", lambda: tcols(parts(t.str.strip().str.split("_", expand=True))))
    S("split__limit", lambda: tcols(parts(t.str.strip().str.split("-", n=1, expand=True))))
    S("split__regex", lambda: tcols(parts(t.str.strip().str.split("[-_ ]", regex=True, expand=True))))
    S("partition__plain", lambda: tcols(parts(t.str.strip().str.partition("-"))))
    S("extract__plain", lambda: tcols(t.str.extract("([A-Za-z]+)-([0-9]+)").set_axis(["name", "number"], axis=1)))
    def findall():
        lists = t.str.findall("[0-9]+")
        frame = pd.DataFrame([x if isinstance(x, list) else [] for x in lists])
        frame.loc[t.isna().to_numpy()] = np.nan
        return tcols(frame.rename(columns=lambda c: f"match_{c}"))
    S("findall__plain", findall)
    S("indicate__plain", lambda: tcols(g.str.get_dummies("|").astype("float64")))
    pairs = [("strip", lambda c: c.str.strip()), ("lstrip", lambda c: c.str.lstrip()), ("rstrip", lambda c: c.str.rstrip()),
             ("lower", lambda c: c.str.lower()), ("upper", lambda c: c.str.upper()), ("casefold", lambda c: c.str.casefold()),
             ("titlecase", lambda c: c.str.title()), ("length", lambda c: c.str.len())]
    t1 = pd.DataFrame({"t": t}); g1 = pd.DataFrame({"g": g})
    def frame_parts(frame):
        return frame
    F("split__delimiter", lambda: tcols(parts(t.str.strip().str.split("_", expand=True))))
    F("split__limit", lambda: tcols(parts(t.str.strip().str.split("-", n=1, expand=True))))
    F("split__regex", lambda: tcols(parts(t.str.strip().str.split("[-_ ]", regex=True, expand=True))))
    F("partition__plain", lambda: tcols(parts(t.str.strip().str.partition("-"))))
    F("extract__plain", lambda: tcols(t.str.extract("([A-Za-z]+)-([0-9]+)").set_axis(["name", "number"], axis=1)))
    F("findall__plain", findall)
    F("indicate__plain", lambda: tcols(g.str.get_dummies("|").astype("float64")))
    F("matches__search", lambda: tcols(tdf.apply(lambda c: c.str.match("  Item"))))
    F("fullmatch__plain", lambda: tcols(tdf.apply(lambda c: c.str.fullmatch(" *[Ii][Tt][Ee][Mm]-[0-9]+ [A-Za-z]+_[0-9] *"))))
    # the text calls made on the Shelf itself return what the accessor returns
    for key, value in list(ops.items()):
        if key[0] == "series" and key[1].split("__")[0] in ("strip", "lstrip", "rstrip", "lower", "upper", "casefold", "titlecase", "starts", "ends", "matches", "fullmatch", "pad", "chars", "normalize", "split", "partition", "extract", "indicate") and not key[1].startswith("direct_"):
            if key[1] in ("strip__plain", "lstrip__plain", "rstrip__plain", "lower__plain", "upper__plain", "casefold__plain", "titlecase__plain", "starts__plain", "ends__plain", "matches__search", "fullmatch__plain", "pad__left", "chars__window", "normalize__nfd", "split__delimiter", "partition__plain", "extract__plain", "indicate__plain"):
                ops[("series", "direct_" + key[1])] = value
    for name, fn in pairs:
        F(name + "__plain", (lambda fn=fn: tcols(tdf.apply(fn))))
    F("starts__plain", lambda: tcols(tdf.apply(lambda c: c.str.startswith("  Item")))); F("ends__plain", lambda: tcols(tdf.apply(lambda c: c.str.endswith("  "))))
    F("has__literal", lambda: tcols(tdf.apply(lambda c: c.str.contains("alpha", regex=False)))); F("count__literal", lambda: tcols(tdf.apply(lambda c: c.str.count("a"))))
    F("replace__literal", lambda: tcols(tdf.apply(lambda c: c.str.replace("Item", "Thing", regex=False))))
    F("pad__left", lambda: tcols(tdf.apply(lambda c: c.str.pad(30, side="right")))); F("chars__window", lambda: tcols(tdf.apply(lambda c: c.str.slice(2, 10))))
    F("normalize__nfd", lambda: tcols(tdf.apply(lambda c: c.str.normalize("NFD"))))
    F("encode__base64", lambda: tcols(tdf.apply(lambda c: c.map(lambda x: None if x is None else base64.b64encode(x.encode("utf-8")).decode("ascii")))))
    return ops


def reduction_ops(an, b, k):
    s, sb, sk = pd.Series(an), pd.Series(b), pd.Series(k)
    ab = pd.DataFrame({"a": an, "b": b})
    df = pd.DataFrame({"a": an, "b": b, "k": k})
    near_one, fnear = sb / 1e6 + 1.0, ab / 1e6 + 1.0
    rounded = sb.round(0)
    m_true, m_false, m_mixed = sb > -1000.0, sb < -1000.0, sb > 0.0
    few_a, few_b = s.iloc[:5000], sb.iloc[:5000]
    other = pd.DataFrame({"a": b, "b": an})
    weights = np.array([[1.0, 3.0], [2.0, 4.0]])
    one = lambda x: {"value": np.atleast_1d(np.asarray(x, dtype=np.float64))}
    ser = lambda x: {"value": np.asarray(x, dtype=np.float64)}
    frm = lambda d: {c: d[c].to_numpy(dtype=np.float64) for c in d.columns}
    ops = {}
    S = lambda name, fn: ops.__setitem__(("series", name), fn)
    F = lambda name, fn: ops.__setitem__(("frame", name), fn)
    S("prod__plain", lambda: one(near_one.prod())); S("skew__plain", lambda: one(s.skew()))
    S("kurtosis__plain", lambda: one(s.kurt())); S("se__mean", lambda: one(s.sem()))
    S("std__population", lambda: one(s.std(ddof=0))); S("var__population", lambda: one(s.var(ddof=0)))
    S("std__ddof2", lambda: one(s.std(ddof=2))); S("var__ddof2", lambda: one(s.var(ddof=2)))
    S("count__values", lambda: one(s.count())); S("count__bool", lambda: one(m_mixed.sum()))
    S("ndistinct__dropnull", lambda: one(s.nunique())); S("ndistinct__keepnull", lambda: one(s.nunique(dropna=False)))
    S("csmax__plain", lambda: one(sb.idxmax())); S("csmin__plain", lambda: one(sb.idxmin()))
    S("all__mixed", lambda: one(m_mixed.all())); S("all__true", lambda: one(m_true.all()))
    S("any__mixed", lambda: one(m_mixed.any())); S("any__false", lambda: one(m_false.any()))
    S("corr__spearman", lambda: one(s.corr(sb, method="spearman"))); S("corr__kendall", lambda: one(few_a.corr(few_b, method="kendall")))
    S("corr_with__pearson", lambda: one(s.corr(sb))); S("covar__ddof1", lambda: one(s.cov(sb)))
    S("covar__ddof0", lambda: one(s.cov(sb, ddof=0))); S("matmul__plain", lambda: one(sb.dot(sb)))
    S("mode__tied", lambda: ser(sk.mode().sort_values())); S("mode__single", lambda: ser(rounded.mode().sort_values()))
    S("percentiles__five", lambda: ser(s.quantile([0.1, 0.25, 0.5, 0.75, 0.9])))
    S("describe__plain", lambda: ser(s.describe()))
    S("cumprod__plain", lambda: ser(near_one.cumprod())); S("cummax__plain", lambda: ser(s.cummax()))
    S("cummin__plain", lambda: ser(s.cummin())); S("cumsum__keepnull", lambda: ser(s.cumsum(skipna=False)))
    S("cummax__keepnull", lambda: ser(s.cummax(skipna=False)))
    for name, method in [("lowest", "min"), ("highest", "max"), ("first", "first"), ("dense", "dense")]:
        S("rank__" + name, (lambda method=method: ser(sk.rank(method=method))))
    S("rank__descending", lambda: ser(sk.rank(ascending=False))); S("rank__percentage", lambda: ser(sk.rank(pct=True)))
    S("rank__nulls_top", lambda: ser(s.rank(na_option="top"))); S("rank__nulls_bottom", lambda: ser(s.rank(na_option="bottom")))
    for name in ["sum", "mean", "std", "var", "min", "max", "median", "count"]:
        F(name + "__cases", (lambda name=name: ser(getattr(ab, name)(axis=0))))
        F(name + "__features", (lambda name=name: ser(getattr(ab, name)(axis=1))))
    F("prod__cases", lambda: ser(fnear.prod(axis=0))); F("prod__features", lambda: ser(fnear.prod(axis=1)))
    F("skew__cases", lambda: ser(ab.skew())); F("kurtosis__cases", lambda: ser(ab.kurt()))
    F("se__cases", lambda: ser(ab.sem())); F("se__features", lambda: ser(ab.sem(axis=1)))
    F("std__ddof0", lambda: ser(ab.std(ddof=0))); F("var__ddof0", lambda: ser(ab.var(ddof=0)))
    F("sum__keepnull", lambda: ser(ab.sum(skipna=False))); F("mean__keepnull", lambda: ser(ab.mean(skipna=False)))
    F("ndistinct__cases", lambda: ser(df.nunique())); F("csmax__cases", lambda: ser(ab.idxmax())); F("csmin__cases", lambda: ser(ab.idxmin()))
    bk = df[["b", "k"]]
    F("all__true", lambda: ser((bk > -1000.0).all())); F("any__mixed", lambda: ser((bk > 0.0).any()))
    F("corr_with__pearson", lambda: ser(ab.corrwith(other)))
    F("covar__ddof1", lambda: frm(ab.cov()))
    F("covar__complete", lambda: frm(bk.cov(ddof=0)))
    F("percentiles__five", lambda: frm(ab.quantile([0.1, 0.25, 0.5, 0.75, 0.9]))); F("describe__plain", lambda: frm(ab.describe()))
    F("mode__single", lambda: frm(ab.round(0).mode()))
    F("matmul__plain", lambda: {"x": (ab.dropna().to_numpy() @ weights)[:, 0], "y": (ab.dropna().to_numpy() @ weights)[:, 1]})
    F("cumprod__plain", lambda: frm(fnear.cumprod())); F("cummax__plain", lambda: frm(ab.cummax()))
    F("cummin__plain", lambda: frm(ab.cummin())); F("cumsum__keepnull", lambda: frm(ab.cumsum(skipna=False)))
    kb = df[["k", "b"]]
    F("rank__lowest", lambda: frm(kb.rank(method="min"))); F("rank__dense", lambda: frm(kb.rank(method="dense")))
    F("rank__descending", lambda: frm(ab.rank(ascending=False))); F("rank__percentage", lambda: frm(ab.rank(pct=True)))
    F("rank__nulls_top", lambda: frm(ab.rank(na_option="top")))
    return ops


def elementwise_ops(an, b, k):
    s, sb = pd.Series(an), pd.Series(b)
    ab = pd.DataFrame({"a": an, "b": b})
    ser = lambda x: {"value": np.asarray(x, dtype=np.float64)}
    frm = lambda d: {c: d[c].to_numpy(dtype=np.float64) for c in d.columns}
    m1, m2 = sb > 0.0, sb < 20.0
    f1, f2 = ab > 0.0, ab < 20.0
    ops = {}
    x = 2.5
    for name in ["add", "sub", "mul", "div", "truediv", "floordiv", "mod"]:
        ops[("series", name + "__scalar")] = (lambda name=name: ser(getattr(s, name)(x)))
        ops[("frame", name + "__scalar")] = (lambda name=name: frm(getattr(ab, name)(x)))
    ops[("series", "pow__scalar")] = lambda: ser(s.pow(2.0)); ops[("frame", "pow__scalar")] = lambda: frm(ab.pow(2.0))
    for name in ["radd", "rsub", "rmul", "rdiv", "rtruediv", "rfloordiv", "rmod"]:
        ops[("series", name + "__scalar")] = (lambda name=name: ser(getattr(s, name)(x)))
        ops[("frame", name + "__scalar")] = (lambda name=name: frm(getattr(ab, name)(x)))
    ops[("series", "rpow__scalar")] = lambda: ser(s.rpow(1.01)); ops[("frame", "rpow__scalar")] = lambda: frm(ab.rpow(1.01))
    for name in ["add", "sub", "mul", "div", "truediv", "floordiv", "mod"]:
        ops[("series", name + "__shelf")] = (lambda name=name: ser(getattr(s, name)(sb)))
    ops[("series", "pow__shelf")] = lambda: ser(sb.abs().pow(s.abs() / 100.0))
    for name in ["add", "sub", "mul", "div"]:
        ops[("frame", name + "__frame")] = (lambda name=name: frm(getattr(ab, name)(ab)))
    for name, op in [("eq", 3.0), ("ne", 3.0), ("lt", 10.0), ("le", 10.0), ("gt", 10.0), ("ge", 10.0)]:
        ops[("series", name + "__scalar")] = (lambda name=name, op=op: ser(getattr(sb, name)(op)))
        ops[("frame", name + "__scalar")] = (lambda name=name, op=op: frm(getattr(ab, name)(op)))
    ops[("series", "compare__scalar")] = lambda: ser(sb.ne(10.0)); ops[("frame", "compare__scalar")] = lambda: frm(ab.ne(10.0))
    ops[("frame", "lt__nonstrict")] = lambda: frm(ab.le(10.0)); ops[("frame", "gt__nonstrict")] = lambda: frm(ab.ge(10.0))
    ops[("series", "lt__shelf")] = lambda: ser(sb.lt(sb + 1.0)); ops[("series", "ge__shelf")] = lambda: ser(sb.ge(sb + 1.0))
    ops[("series", "eq__shelf")] = lambda: ser(sb.eq(sb)); ops[("series", "ne__shelf")] = lambda: ser(sb.ne(sb))
    ops[("series", "le__shelf")] = lambda: ser(sb.le(sb)); ops[("series", "gt__shelf")] = lambda: ser(sb.gt(sb))
    ops[("series", "lt__missing")] = lambda: ser(s.lt(10.0)); ops[("series", "eq__missing")] = lambda: ser(s.eq(s))
    ops[("series", "ne__missing")] = lambda: ser(s.ne(s))
    for name, py in [("land", lambda p, q: p & q), ("lor", lambda p, q: p | q), ("lxor", lambda p, q: p ^ q),
                     ("rand", lambda p, q: q & p), ("ror", lambda p, q: q | p), ("rxor", lambda p, q: q ^ p)]:
        ops[("series", name + "__shelf")] = (lambda py=py: ser(py(m1, m2)))
        ops[("frame", name + "__frame")] = (lambda py=py: frm(py(f1, f2)))
    ops[("series", "abs__plain")] = lambda: ser(s.abs()); ops[("frame", "abs__plain")] = lambda: frm(ab.abs())
    ops[("series", "exp__plain")] = lambda: ser(np.exp(s)); ops[("frame", "exp__plain")] = lambda: frm(np.exp(ab))
    ops[("series", "log__plain")] = lambda: ser(np.log(s)); ops[("frame", "log__plain")] = lambda: frm(np.log(ab))
    ops[("series", "clip__plain")] = lambda: ser(s.clip(-50.0, 50.0)); ops[("frame", "clip__plain")] = lambda: frm(ab.clip(-50.0, 50.0))
    ops[("series", "round__zero")] = lambda: ser(s.round(0)); ops[("frame", "round__zero")] = lambda: frm(ab.round(0))
    ops[("series", "round__two")] = lambda: ser(s.round(2)); ops[("frame", "round__two")] = lambda: frm(ab.round(2))
    ops[("series", "round__negative")] = lambda: ser(s.round(-1))
    ops[("series", "between__open")] = lambda: ser(sb.between(-10.0, 10.0, inclusive="neither"))
    ops[("series", "between__closed")] = lambda: ser(sb.between(-10.0, 10.0, inclusive="both"))
    return ops


SORT_ROWS = {"group_sum", "group_mean", "group_count", "merge", "window__mean", "window__sum", "window__min", "window__max", "window__count"}


# Calls whose result is missing where an input cell is missing (by design, see the comparison pages), while pandas
# answers false there. For these the non-missing cells are compared, and the missing cells must be exactly the input's.
MISSING_PROPAGATES = {("frame", n) for n in ["eq__scalar", "ne__scalar", "lt__scalar", "le__scalar", "gt__scalar", "ge__scalar",
                      "compare__scalar", "lt__nonstrict", "gt__nonstrict", "land__frame", "lor__frame", "lxor__frame",
                      "rand__frame", "ror__frame", "rxor__frame"]} | {("series", n) for n in ["lt__missing", "eq__missing", "ne__missing"]}


def compare(op, mine, theirs, input_null=None):
    """Returns (status, max_abs, max_rel, note)."""
    if mine is None:
        return "no result", None, None, "the PlussMic call raised an error"
    if op in SORT_ROWS or op in GROUP_SORTED or op.startswith("unify__"):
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
        absent = [c for c in names if c not in mine]
        if absent:
            return "columns differ", None, None, "not in the PlussMic result: " + ",".join(absent) + "; it has: " + ",".join(mine)
        common = [(c, c) for c in common]
        if op == "corr" or op in {"sum", "mean", "std"}:
            pass
    if not common:
        return "no result", None, None, "no common columns: " + ",".join(mine)
    if op in GROUP_SORTED and all(c in ("k", "j", "kn", "key") for c, _ in common):
        return "no result", None, None, "only the key columns are common: " + ",".join(mine)
    # merge/group: align rows by sorting on the key columns
    perm_t = perm_m = None
    if op in SORT_ROWS or op in GROUP_SORTED or op.startswith("unify__"):
        kcols = [c for c, _ in common if c in ("k", "kn", "key", "j", "r3_mode_ties")] or [common[0][0]]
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
        if input_null is not None and len(x) == len(input_null) and cm == "a" or (input_null is not None and op.endswith("__missing")):
            if (nx != input_null).any():
                return "missing differs", None, None, f"{cm}: the result is missing in {int((nx != input_null).sum())} cells that are not missing in the input"
            ny = input_null.copy()
            y = np.where(input_null, np.nan, y)
        same_inf = np.isinf(x) & np.isinf(y) & (np.sign(x) == np.sign(y))
        x = np.where(same_inf, 0.0, x); y = np.where(same_inf, 0.0, y)
        if (nx != ny).any():
            return "missing differs", None, None, f"{cm}: {int((nx != ny).sum())} entries"
        m = ~nx
        if m.any():
            d = np.abs(x[m] - y[m]); worst_abs = max(worst_abs, float(d.max()))
            worst_rel = max(worst_rel, float((d / np.maximum(1.0, np.abs(y[m]))).max()))
    return ("match" if worst_rel <= 1e-8 else "differs"), worst_abs, worst_rel, note


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--family", default="core", help="core or elementwise")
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
    global FOLDER
    FOLDER = folder
    if args.family == "io":
        write_io_inputs(folder, args.rows)
    an, b, k = make_inputs(folder, args.rows)
    env = dict(os.environ); env.pop("PLUSS_DEPS", None)
    pluss = os.environ.get("PLUSS_TOOL") or os.path.join(args.project, "tool", "pluss")
    build = subprocess.run([pluss, "build", args.target, "--build-dir", args.build_dir], cwd=args.project, env=env,
                           capture_output=True, text=True)
    if build.returncode != 0:
        sys.stderr.write((build.stdout + build.stderr)[-3000:])
        sys.exit("the PlussMic benchmark did not build")
    timing_path = os.path.join(folder, "pluss_timings.csv")
    if os.path.exists(timing_path): os.remove(timing_path)
    sub = subprocess.run([os.path.join(args.build_dir, "bin", args.target), folder, str(args.rows), str(args.repeats), args.family],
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
    for (g, op), fn in pandas_ops(an, b, k, args.family).items():
        theirs, t_pd = timed(fn, args.repeats)
        if isinstance(theirs, Lazy):
            theirs = theirs.resolve()
        mine = read_pluss(folder, g, op) if ptimes.get((g, op)) is not None else None
        status, mabs, mrel, note = compare(op, mine, theirs, np.isnan(an) if (g, op) in MISSING_PROPAGATES else None)
        if status == "match" and g in ("series", "frame") and args.family == "ts" and op.split("__")[0] in ("eq", "ne", "lt", "le", "gt", "ge"):
            status, note = "match (missing by design)", "missing where either side is missing or has no matching instant; pandas answers false there (compared as missing)"
        if status == "match" and args.family == "access" and (g, op) in {("frame", "has__number")}:
            status, note = "match (missing by design)", "missing where the input is missing; pandas answers false there (compared as missing)"
        if status == "match" and (g, op) in MISSING_PROPAGATES:
            status, note = "match (missing by design)", "missing where the input is missing; pandas answers false there"
        rows.append({"family": args.family, "group": g, "op": op, "pandas_ms": t_pd, "pluss_ms": ptimes.get((g, op)), "status": status,
                     "max_abs": mabs, "max_rel": mrel, "note": note,
                     "length": int(len(next(iter(theirs.values()))))})
    meta = {"rows": args.rows, "repeats": args.repeats, "pandas": pd.__version__, "numpy": np.__version__,
            "python": platform.python_version(), "machine": platform.machine(), "system": platform.system(),
            "processor": platform.processor()}
    previous = []
    if os.path.exists(args.out):
        with open(args.out) as f:
            previous = [r for r in json.load(f)["rows"] if r.get("family", "core") != args.family]
    for r in previous:
        r.setdefault("family", "core")
    with open(args.out, "w") as f:
        json.dump({"meta": meta, "rows": previous + rows}, f, indent=1)
    print("wrote", args.out)


if __name__ == "__main__":
    main()
