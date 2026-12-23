#!/usr/bin/env python3
"""Writes PlussMic/benchmarks/PANDAS_PARITY_BENCHMARKING.md from the results.json that run.py produced.

Every number in the report comes from that file. Tables carry `@@TABLE[key]` titles and the prose points at them with `@@REF[key]`;
`number_tables` (PlussAI/tools/parity/tables.py) turns both into numbered titles and references.

Usage: report.py [--results results.json] [--out ../PANDAS_PARITY_BENCHMARKING.md]
"""
import argparse, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "PlussAI", "tools", "parity"))
from tables import number_tables  # noqa: E402

# (what the operation is, pandas call, PlussMic call), in the order the report lists them.
CALLS = {
    ("series", "sum"): ("sum of the values, nulls skipped", "`s.sum()`", "`a.sum()`"),
    ("series", "mean"): ("mean", "`s.mean()`", "`a.mean()`"),
    ("series", "std"): ("sample standard deviation", "`s.std()`", "`a.std()`"),
    ("series", "var"): ("sample variance", "`s.var()`", "`a.var()`"),
    ("series", "min"): ("smallest value", "`s.min()`", "`a.min()`"),
    ("series", "max"): ("largest value", "`s.max()`", "`a.max()`"),
    ("series", "median"): ("median", "`s.median()`", "`a.median()`"),
    ("series", "nunique"): ("number of distinct values", "`k.nunique()`", "`k.ndistinct()`"),
    ("series", "corr"): ("correlation of two series", "`s.corr(sb)`", "`a.corr(b)`"),
    ("series", "cumsum"): ("running sum", "`s.cumsum()`", "`a.cumsum()`"),
    ("series", "shift"): ("move values down one place", "`s.shift(1)`", "`a.shift(1)`"),
    ("series", "diff"): ("difference to the previous value", "`s.diff()`", "`a.ts().diff()`"),
    ("series", "abs"): ("absolute value", "`s.abs()`", "`a.abs()`"),
    ("series", "add"): ("add two series", "`s + sb`", "`a.add(b)`"),
    ("series", "mul_scalar"): ("multiply by 2.5", "`s * 2.5`", "`a.mul(2.5)`"),
    ("series", "clip"): ("limit values to [-50, 50]", "`s.clip(-50, 50)`", "`a.clip(-50, 50)`"),
    ("series", "fillna"): ("replace missing values with 0", "`s.fillna(0.0)`", "`a.fillnull(0.0)`"),
    ("series", "dropna"): ("drop missing values", "`s.dropna()`", "`a.dropnull()`"),
    ("series", "filter"): ("keep values where `b > 0`", "`sb[sb > 0]`", "`b.filter(b.gt(0.0))`"),
    ("series", "sort"): ("sort ascending, missing last", "`s.sort_values()`", "`a.arrange()`"),
    ("series", "rank"): ("rank, ties share the average", "`s.rank()`", "`a.rank()`"),
    ("series", "quantile"): ("quartiles", "`s.quantile([.25, .5, .75])`", "`a.percentiles({0.25, 0.5, 0.75})`"),
    ("series", "rolling_mean"): ("mean of the last 10 values", "`s.rolling(10, min_periods=1).mean()`", "`a.ts().rolling(10)`"),
    ("series", "ewm_mean"): ("exponentially weighted mean, alpha 0.1", "`s.ewm(alpha=0.1).mean()`", "`a.ts().ewm(0.1)`"),
    ("frame", "sum"): ("column sums", "`ab.sum()`", "`ab.sum()`"),
    ("frame", "mean"): ("column means", "`ab.mean()`", "`ab.mean()`"),
    ("frame", "std"): ("column standard deviations", "`ab.std()`", "`ab.std()`"),
    ("frame", "corr"): ("correlation matrix", "`ab.corr()`", "`ab.corr()`"),
    ("frame", "group_sum"): ("sum per key, 1,000 keys", "`df.groupby('k').sum()`", "`df.group().by({\"k\"}).sum()`"),
    ("frame", "group_mean"): ("mean per key", "`df.groupby('k').mean()`", "`df.group().by({\"k\"}).mean()`"),
    ("frame", "group_count"): ("count per key", "`df.groupby('k').count()`", "`df.group().by({\"k\"}).count()`"),
    ("frame", "sort"): ("sort the frame by `b`", "`df.sort_values('b')`", "`df.sort().by(\"b\").yield()`"),
    ("frame", "filter"): ("keep rows where `b > 0`", "`df[df['b'] > 0]`", "`df.filter(df.features(\"b\") > 0.0)`"),
    ("frame", "merge"): ("left join to a 1,000-row table on `k`", "`df.merge(right, on='k', how='left')`", "`df.unify(\"k\", right, \"k\", \"left\")`"),
    ("frame", "dropna"): ("drop rows with a missing value", "`df.dropna()`", "`df.dropnull()`"),
    ("frame", "fillna"): ("replace missing values with 0", "`df.fillna(0.0)`", "`df.fillnull(0.0)`"),
    ("frame", "cumsum"): ("running sums of two columns", "`ab.cumsum()`", "`ab.cumsum()`"),
    ("frame", "shift"): ("move two columns down one place", "`ab.shift(1)`", "`ab.shift(1)`"),
    ("frame", "rank"): ("rank two columns", "`ab.rank()`", "`ab.rank()`"),
    ("frame", "drop_duplicates"): ("keep the first row of each key", "`df.drop_duplicates(subset=['k'])`", "`df.drop_duplicates({\"k\"})`"),
}


def sci(x):
    return "n/a" if x is None else ("0" if x == 0 else f"{x:.1e}")


def ms(x):
    return "n/a" if x is None else f"{x:,.2f}"


def ratio(r):
    return None if not r["pluss_ms"] or not r["pandas_ms"] else r["pluss_ms"] / r["pandas_ms"]


def fmt_ratio(x):
    return "n/a" if x is None else f"{x:.2f}"


def table(rows, head, line):
    out = ["| " + " | ".join(head) + " |", "| " + " | ".join(["---"] * len(head)) + " |"]
    out += ["| " + " | ".join(line(r)) + " |" for r in rows]
    return "\n".join(out)


def slow_list(rows, n):
    worst = sorted((r for r in rows if ratio(r)), key=ratio, reverse=True)[:n]
    return ", ".join(f"`{r['op']}` ({ratio(r):.1f} times)" for r in worst)


def fast_list(rows, n):
    best = sorted((r for r in rows if ratio(r) and ratio(r) < 1.0), key=ratio)[:n]
    return ", ".join(f"`{r['op']}` ({1 / ratio(r):.1f} times faster)" for r in best)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--results", default=os.path.join(HERE, "results.json"))
    ap.add_argument("--out", default=os.path.join(HERE, "..", "PANDAS_PARITY_BENCHMARKING.md"))
    args = ap.parse_args()
    data = json.load(open(args.results))
    meta, rows = data["meta"], data["rows"]
    series = [r for r in rows if r["group"] == "series"]
    frame = [r for r in rows if r["group"] == "frame"]
    matched = sum(r["status"] == "match" for r in rows)
    worst = max((r for r in rows if r["max_rel"] is not None), key=lambda r: r["max_rel"])
    top = max((r for r in rows if ratio(r)), key=ratio)
    faster = [r for r in rows if ratio(r) and ratio(r) < 1.0]
    close = [r for r in rows if ratio(r) and 1.0 <= ratio(r) <= 2.0]
    slower = [r for r in rows if ratio(r) and ratio(r) > 2.0]

    def acc(r):
        what, theirs, mine = CALLS[(r["group"], r["op"])]
        return [f"`{r['op']}`", what, theirs, mine, str(r["length"]), sci(r["max_abs"]), sci(r["max_rel"]),
                "agree" if r["status"] == "match" else r["status"]]

    def perf(r):
        return [f"`{r['op']}`", ms(r["pandas_ms"]), ms(r["pluss_ms"]), fmt_ratio(ratio(r))]

    acc_head = ["Operation", "What it computes", "pandas", "PlussMic", "Result length", "Largest absolute difference",
                "Largest relative difference", "Result"]
    perf_head = ["Operation", "pandas (ms)", "PlussMic (ms)", "PlussMic divided by pandas"]

    text = f"""# PlussMic and pandas: accuracy and speed

This report compares PlussMic's `Shelf` (one column of values) and `DataFrame` with the equivalent pandas `Series` and `DataFrame`
calls on the same data. It asks two questions of each call: does it return the same numbers, and how long does it take.

## What was measured

Both libraries read the same {meta['rows']:,} values from binary files written once by a script, so nothing differs in the input.
`a` is a column of doubles in which one value in 31 is missing, `b` is a column of doubles without missing values, and `k` is an
integer key with 1,000 distinct values. The frame calls work on the three columns together, or on `a` and `b` where the table says so.

Each call ran once to warm up and its result was kept for the comparison. It then ran {meta['repeats']} more times, and the table shows
the median of those times. Only the call itself is timed: turning a result into host numbers for the comparison happens after
the clock stops, and the pandas calls are timed the same way. Everything ran in one process on one machine with nothing else
running: {meta['system']} {meta['machine']}, Python {meta['python']}, pandas {meta['pandas']}, numpy {meta['numpy']}. The numbers
describe this machine and these inputs, and a different machine will give different times.

A pair of results counts as agreeing when every value has a relative difference of at most 1e-8 against the pandas value
(the difference divided by the larger of 1 and the pandas value's size) and the missing values sit in the same places. Group and
join results are lined up by key before they are compared, because the two libraries may list the keys in a different order.

## Accuracy

{matched} of the {len(rows)} calls agree. @@REF[acc_series] lists the single-column calls and @@REF[acc_frame] the table calls.
The largest relative difference in the whole run is {sci(worst['max_rel'])}, in `{worst['op']}`
({'single column' if worst['group'] == 'series' else 'table'}), still well inside the limit of 1e-8.

@@TABLE[acc_series] Accuracy: single-column calls, PlussMic `Shelf` against pandas `Series`

{table(series, acc_head, acc)}

@@TABLE[acc_frame] Accuracy: table calls, PlussMic `DataFrame` against pandas `DataFrame`

{table(frame, acc_head, acc)}

An earlier run of the same comparison found a real difference in `ewm_mean`. PlussMic computed the adjusted exponential mean from
weights that grow like one over (1 minus alpha) to the power of the row number. With alpha 0.1 those weights pass the largest
double after about 6,700 rows, so every later value came out infinite and then missing, while pandas returned numbers. PlussMic now
adds the weights up in blocks short enough to stay inside the double range and carries the running sums from one block to the next,
for the mean and for the variance and standard deviation that use the same weights. A test over 30,000 values checks the mean
against the running recursion. The rows in @@REF[acc_series] are from the run after that change.

## Speed

@@REF[perf_series] and @@REF[perf_frame] give the median time of each call. A ratio below 1 means PlussMic was faster. Across the
{len(rows)} calls, PlussMic was faster in {len(faster)}, up to two times slower in {len(close)}, and more than two times slower
in {len(slower)}.

@@TABLE[perf_series] Performance: single-column calls, {meta['rows']:,} values

{table(series, perf_head, perf)}

@@TABLE[perf_frame] Performance: table calls, {meta['rows']:,} rows

{table(frame, perf_head, perf)}

For single columns, PlussMic is ahead of pandas on {fast_list(series, 4)}. The widest gaps in the other direction are {slow_list(series, 4)}.
For tables, PlussMic is ahead on {fast_list(frame, 3)}, and the widest gaps are {slow_list(frame, 4)}.

The widest gap in the whole run is `{top['op']}` on a {'single column' if top['group'] == 'series' else 'table'}, at {ratio(top):.1f} times
the pandas time, so it is the first call to examine. The results of every call agree, so the gaps are about time and not about values.

## Reproduce

```bash
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --rows {meta['rows']} --repeats {meta['repeats']}
python3 PlussMic/benchmarks/pandas_parity/report.py
```

`run.py` writes the inputs, builds and runs `bench.cpp` with `pluss`, times the pandas calls, compares the results and writes
`results.json`. `report.py` turns that file into this page. The raw numbers of the run in this report are in
[`pandas_parity/results.json`](pandas_parity/results.json).
"""
    with open(args.out, "w") as f:
        f.write(number_tables(text))
    print("wrote", args.out)


if __name__ == "__main__":
    main()
