# PlussMic and pandas: accuracy and speed

This report compares PlussMic's `Shelf` (one column of values) and `DataFrame` with the equivalent pandas `Series` and `DataFrame`
calls on the same data. It asks two questions of each call: does it return the same numbers, and how long does it take.

## What was measured

Both libraries read the same 1,000,000 values from binary files written once by a script, so nothing differs in the input.
`a` is a column of doubles in which one value in 31 is missing, `b` is a column of doubles without missing values, and `k` is an
integer key with 1,000 distinct values. The frame calls work on the three columns together, or on `a` and `b` where the table says so.

Each call ran once to warm up and its result was kept for the comparison. It then ran 11 more times, and the table shows
the median of those times. Only the call itself is timed: turning a result into host numbers for the comparison happens after
the clock stops, and the pandas calls are timed the same way. Everything ran in one process on one machine with nothing else
running: Darwin arm64, Python 3.12.9, pandas 2.2.3, numpy 2.4.3. The numbers
describe this machine and these inputs, and a different machine will give different times.

A pair of results counts as agreeing when every value has a relative difference of at most 1e-8 against the pandas value
(the difference divided by the larger of 1 and the pandas value's size) and the missing values sit in the same places. Group and
join results are lined up by key before they are compared, because the two libraries may list the keys in a different order.

## Accuracy

40 of the 40 calls agree. Table 1 lists the single-column calls and Table 2 the table calls.
The largest relative difference in the whole run is 2.2e-09, in `rolling_mean`
(single column), still well inside the limit of 1e-8.

**Table 1. Accuracy: single-column calls, PlussMic `Shelf` against pandas `Series`**

| Operation | What it computes | pandas | PlussMic | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `sum` | sum of the values, nulls skipped | `s.sum()` | `a.sum()` | 1 | 3.0e-08 | 6.4e-16 | agree |
| `mean` | mean | `s.mean()` | `a.mean()` | 1 | 2.8e-14 | 5.9e-16 | agree |
| `std` | sample standard deviation | `s.std()` | `a.std()` | 1 | 4.3e-14 | 5.6e-16 | agree |
| `var` | sample variance | `s.var()` | `a.var()` | 1 | 6.4e-12 | 1.1e-15 | agree |
| `min` | smallest value | `s.min()` | `a.min()` | 1 | 0 | 0 | agree |
| `max` | largest value | `s.max()` | `a.max()` | 1 | 0 | 0 | agree |
| `median` | median | `s.median()` | `a.median()` | 1 | 0 | 0 | agree |
| `nunique` | number of distinct values | `k.nunique()` | `k.ndistinct()` | 1 | 0 | 0 | agree |
| `corr` | correlation of two series | `s.corr(sb)` | `a.corr(b)` | 1 | 1.2e-17 | 1.2e-17 | agree |
| `cumsum` | running sum | `s.cumsum()` | `a.cumsum()` | 1000000 | 0 | 0 | agree |
| `shift` | move values down one place | `s.shift(1)` | `a.shift(1)` | 1000000 | 0 | 0 | agree |
| `diff` | difference to the previous value | `s.diff()` | `a.ts().diff()` | 1000000 | 0 | 0 | agree |
| `abs` | absolute value | `s.abs()` | `a.abs()` | 1000000 | 0 | 0 | agree |
| `add` | add two series | `s + sb` | `a.add(b)` | 1000000 | 0 | 0 | agree |
| `mul_scalar` | multiply by 2.5 | `s * 2.5` | `a.mul(2.5)` | 1000000 | 0 | 0 | agree |
| `clip` | limit values to [-50, 50] | `s.clip(-50, 50)` | `a.clip(-50, 50)` | 1000000 | 0 | 0 | agree |
| `fillna` | replace missing values with 0 | `s.fillna(0.0)` | `a.fillnull(0.0)` | 1000000 | 0 | 0 | agree |
| `dropna` | drop missing values | `s.dropna()` | `a.dropnull()` | 967742 | 0 | 0 | agree |
| `filter` | keep values where `b > 0` | `sb[sb > 0]` | `b.filter(b.gt(0.0))` | 538727 | 0 | 0 | agree |
| `sort` | sort ascending, missing last | `s.sort_values()` | `a.arrange()` | 1000000 | 0 | 0 | agree |
| `rank` | rank, ties share the average | `s.rank()` | `a.rank()` | 1000000 | 0 | 0 | agree |
| `quantile` | quartiles | `s.quantile([.25, .5, .75])` | `a.percentiles({0.25, 0.5, 0.75})` | 3 | 1.4e-14 | 1.3e-16 | agree |
| `rolling_mean` | mean of the last 10 values | `s.rolling(10, min_periods=1).mean()` | `a.ts().rolling(10)` | 1000000 | 2.7e-09 | 2.2e-09 | agree |
| `ewm_mean` | exponentially weighted mean, alpha 0.1 | `s.ewm(alpha=0.1).mean()` | `a.ts().ewm(0.1)` | 1000000 | 6.0e-13 | 5.0e-13 | agree |

**Table 2. Accuracy: table calls, PlussMic `DataFrame` against pandas `DataFrame`**

| Operation | What it computes | pandas | PlussMic | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `sum` | column sums | `ab.sum()` | `ab.sum()` | 1 | 9.3e-08 | 1.5e-14 | agree |
| `mean` | column means | `ab.mean()` | `ab.mean()` | 1 | 9.3e-14 | 1.5e-14 | agree |
| `std` | column standard deviations | `ab.std()` | `ab.std()` | 1 | 1.3e-12 | 3.8e-14 | agree |
| `corr` | correlation matrix | `ab.corr()` | `ab.corr()` | 2 | 5.9e-17 | 5.9e-17 | agree |
| `group_sum` | sum per key, 1,000 keys | `df.groupby('k').sum()` | `df.group().by({"k"}).sum()` | 1000 | 0 | 0 | agree |
| `group_mean` | mean per key | `df.groupby('k').mean()` | `df.group().by({"k"}).mean()` | 1000 | 0 | 0 | agree |
| `group_count` | count per key | `df.groupby('k').count()` | `df.group().by({"k"}).count()` | 1000 | 0 | 0 | agree |
| `sort` | sort the frame by `b` | `df.sort_values('b')` | `df.sort().by("b").yield()` | 1000000 | 0 | 0 | agree |
| `filter` | keep rows where `b > 0` | `df[df['b'] > 0]` | `df.filter(df.features("b") > 0.0)` | 538727 | 0 | 0 | agree |
| `merge` | left join to a 1,000-row table on `k` | `df.merge(right, on='k', how='left')` | `df.unify("k", right, "k", "left")` | 1000000 | 0 | 0 | agree |
| `dropna` | drop rows with a missing value | `df.dropna()` | `df.dropnull()` | 967742 | 0 | 0 | agree |
| `fillna` | replace missing values with 0 | `df.fillna(0.0)` | `df.fillnull(0.0)` | 1000000 | 0 | 0 | agree |
| `cumsum` | running sums of two columns | `ab.cumsum()` | `ab.cumsum()` | 1000000 | 0 | 0 | agree |
| `shift` | move two columns down one place | `ab.shift(1)` | `ab.shift(1)` | 1000000 | 0 | 0 | agree |
| `rank` | rank two columns | `ab.rank()` | `ab.rank()` | 1000000 | 0 | 0 | agree |
| `drop_duplicates` | keep the first row of each key | `df.drop_duplicates(subset=['k'])` | `df.drop_duplicates({"k"})` | 1000 | 0 | 0 | agree |

An earlier run of the same comparison found a real difference in `ewm_mean`. PlussMic computed the adjusted exponential mean from
weights that grow like one over (1 minus alpha) to the power of the row number. With alpha 0.1 those weights pass the largest
double after about 6,700 rows, so every later value came out infinite and then missing, while pandas returned numbers. PlussMic now
adds the weights up in blocks short enough to stay inside the double range and carries the running sums from one block to the next,
for the mean and for the variance and standard deviation that use the same weights. A test over 30,000 values checks the mean
against the running recursion. The rows in Table 1 are from the run after that change.

## Speed

Table 3 and Table 4 give the median time of each call. A ratio below 1 means PlussMic was faster. Across the
40 calls, PlussMic was faster in 12, up to two times slower in 5, and more than two times slower
in 23.

**Table 3. Performance: single-column calls, 1,000,000 values**

| Operation | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- |
| `sum` | 1.83 | 2.64 | 1.44 |
| `mean` | 2.06 | 2.67 | 1.30 |
| `std` | 5.59 | 3.54 | 0.63 |
| `var` | 4.11 | 3.21 | 0.78 |
| `min` | 2.02 | 11.60 | 5.74 |
| `max` | 2.11 | 11.77 | 5.58 |
| `median` | 6.94 | 37.28 | 5.37 |
| `nunique` | 3.83 | 23.10 | 6.03 |
| `corr` | 9.60 | 9.53 | 0.99 |
| `cumsum` | 6.11 | 2.30 | 0.38 |
| `shift` | 0.85 | 13.03 | 15.29 |
| `diff` | 1.05 | 16.69 | 15.97 |
| `abs` | 0.88 | 0.11 | 0.12 |
| `add` | 0.99 | 0.41 | 0.42 |
| `mul_scalar` | 1.04 | 0.15 | 0.15 |
| `clip` | 6.22 | 0.84 | 0.14 |
| `fillna` | 2.40 | 1.40 | 0.58 |
| `dropna` | 3.46 | 9.92 | 2.87 |
| `filter` | 2.58 | 6.32 | 2.45 |
| `sort` | 122.57 | 50.81 | 0.41 |
| `rank` | 123.79 | 176.93 | 1.43 |
| `quantile` | 9.16 | 190.64 | 20.81 |
| `rolling_mean` | 15.27 | 32.50 | 2.13 |
| `ewm_mean` | 7.63 | 70.75 | 9.27 |

**Table 4. Performance: table calls, 1,000,000 rows**

| Operation | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- |
| `sum` | 2.57 | 31.35 | 12.18 |
| `mean` | 4.66 | 30.53 | 6.55 |
| `std` | 11.01 | 47.70 | 4.33 |
| `corr` | 9.26 | 53.12 | 5.74 |
| `group_sum` | 15.14 | 107.93 | 7.13 |
| `group_mean` | 14.12 | 122.62 | 8.68 |
| `group_count` | 14.05 | 75.23 | 5.35 |
| `sort` | 163.89 | 154.80 | 0.94 |
| `filter` | 6.67 | 848.00 | 127.20 |
| `merge` | 57.62 | 235.48 | 4.09 |
| `dropna` | 12.61 | 66.31 | 5.26 |
| `fillna` | 5.66 | 7.61 | 1.34 |
| `cumsum` | 39.97 | 9.52 | 0.24 |
| `shift` | 2.16 | 36.02 | 16.68 |
| `rank` | 432.01 | 463.72 | 1.07 |
| `drop_duplicates` | 4.88 | 68.61 | 14.06 |

For single columns, PlussMic is ahead of pandas on `abs` (8.3 times faster), `clip` (7.4 times faster), `mul_scalar` (6.9 times faster), `cumsum` (2.7 times faster). The widest gaps in the other direction are `quantile` (20.8 times), `diff` (16.0 times), `shift` (15.3 times), `ewm_mean` (9.3 times).
For tables, PlussMic is ahead on `cumsum` (4.2 times faster), `sort` (1.1 times faster), and the widest gaps are `filter` (127.2 times), `shift` (16.7 times), `drop_duplicates` (14.1 times), `sum` (12.2 times).

The widest gap in the whole run is `filter` on a table, at 127.2 times
the pandas time, so it is the first call to examine. The results of every call agree, so the gaps are about time and not about values.

## Reproduce

```bash
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --rows 1000000 --repeats 11
python3 PlussMic/benchmarks/pandas_parity/report.py
```

`run.py` writes the inputs, builds and runs `bench.cpp` with `pluss`, times the pandas calls, compares the results and writes
`results.json`. `report.py` turns that file into this page. The raw numbers of the run in this report are in
[`pandas_parity/results.json`](pandas_parity/results.json).
