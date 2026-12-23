# PlussMic and pandas: accuracy and speed

This report compares PlussMic's `Shelf` (one column of values) and `DataFrame` with the equivalent pandas `Series` and `DataFrame`
calls on the same data. It asks two questions of each call: does it return the same numbers, and how long does it take.

## What was measured

Both libraries read the same 1,000,000 values from binary files written once by a script, so nothing differs in the input.
`a` is a column of doubles in which one value in 31 is missing, `b` is a column of doubles without missing values, and `k` is an
integer key with 1,000 distinct values. The table calls work on the columns together, or on `a` and `b` where the table says so.

Each call ran once to warm up and its result was kept for the comparison. It then ran 5 more times, and the table shows
the median of those times. Only the call itself is timed: turning a result into host numbers for the comparison happens after
the clock stops, and the pandas calls are timed the same way. Everything ran on one machine with nothing else
running: Darwin arm64, Python 3.12.9, pandas 2.2.3, numpy 2.4.3. The numbers
describe this machine and these inputs, and a different machine will give different times.

The last column of each speed table, "PlussMic divided by pandas", is the PlussMic median time over the pandas median time for the same call. A value
above 1 means PlussMic took longer than pandas (slower), and a value below 1 means it took less time (faster): 2.00 is twice as slow and 0.50 is twice
as fast. The summary groups the calls as faster than pandas (below 1), within twice (1 to 2) and more than twice as slow (above 2). The "Ratio before"
and "Ratio after" columns of the speed-fix table read the same way.

A pair of results counts as agreeing when every value has a relative difference of at most 1e-8 against the pandas value
(the difference divided by the larger of 1 and the pandas value's size), infinite values are infinite with the same sign, and the missing
values sit in the same places. Group and join results are lined up by key before they are compared, because the two libraries may list the keys in a different order.

## Coverage

Table 1 counts the public methods of `Shelf`, `DataFrame` and their accessors that this comparison covers. 331 of the
701 methods are compared and agree, 0 are compared and differ, 287 have a pandas counterpart and are
not compared yet, and 83 have no pandas counterpart (the full list, with the pandas call or the reason for each method, is in
[`PANDAS_PARITY_COVERAGE.md`](PANDAS_PARITY_COVERAGE.md)).

**Table 1. Accuracy: how many methods of each family are compared with pandas**

| Family | Methods | Compared, agree | Compared, differ | Not yet compared | No pandas equivalent |
| --- | --- | --- | --- | --- | --- |
| Shelf | 175 | 109 | 0 | 38 | 28 |
| DataFrame | 200 | 105 | 0 | 63 | 32 |
| Shelf text | 24 | 23 | 0 | 0 | 1 |
| DataFrame text | 24 | 16 | 0 | 7 | 1 |
| Shelf calendar | 32 | 31 | 0 | 1 | 0 |
| DataFrame calendar | 32 | 7 | 0 | 25 | 0 |
| Shelf time series | 28 | 3 | 0 | 20 | 5 |
| DataFrame time series | 33 | 0 | 0 | 27 | 6 |
| DataFrame resample | 11 | 0 | 0 | 11 | 0 |
| DataFrame window | 5 | 0 | 0 | 5 | 0 |
| Shelf group | 14 | 13 | 0 | 1 | 0 |
| DataFrame group | 16 | 15 | 0 | 0 | 1 |
| Shelf sort | 3 | 0 | 0 | 2 | 1 |
| DataFrame sort | 11 | 9 | 0 | 1 | 1 |
| Shelf labels | 24 | 0 | 0 | 23 | 1 |
| DataFrame labels | 32 | 0 | 0 | 32 | 0 |
| Shelf cast | 4 | 0 | 0 | 4 | 0 |
| DataFrame cast | 4 | 0 | 0 | 4 | 0 |
| DataFrame contingency | 11 | 0 | 0 | 9 | 2 |
| DataFrame column selection | 8 | 0 | 0 | 8 | 0 |
| DataFrame case selection | 7 | 0 | 0 | 6 | 1 |
| DataFrame SQL | 2 | 0 | 0 | 0 | 2 |
| DataFrame prepared SQL | 1 | 0 | 0 | 0 | 1 |
| **All** | **701** | **331** | **0** | **287** | **83** |

## Summary

Across 497 calls, 497 agree and 0 do not. The largest relative difference among calls that have values to compare is 2.2e-09 (`rolling_mean`).
PlussMic was faster in 453 calls, up to two times slower in 43, and more than two times slower in 1. The widest gap is
`has regex` on a single column, at 2.2 times the pandas time, so it is the first call to examine.
The slowest ten calls are `has regex` (2.2 times), `extract plain` (1.9 times), `div frame` (1.9 times), `add frame` (1.9 times), `mul frame` (1.9 times), `fillinvalid plain` (1.8 times), `merge` (1.8 times), `rdiv scalar` (1.7 times), `rmul scalar` (1.7 times), `csmin plain` (1.7 times).

## Where the two libraries differ by design

18 calls are counted as agreeing with a stated difference. A comparison, a logical operation or a similar call on a cell that is
missing returns a missing cell in PlussMic, and returns false in pandas (true for not-equal). The comparison pages of the
reference describe this: a missing value is never equal or unequal to anything, including another missing value. For these calls
the cells that are not missing are compared with the 1e-8 rule, and the missing cells of the result must be exactly the missing cells
of the input. The calls are: `eq scalar` (table), `ne scalar` (table), `lt scalar` (table), `le scalar` (table), `gt scalar` (table), `ge scalar` (table), `compare scalar` (table), `lt nonstrict` (table), `gt nonstrict` (table), `lt missing` (single column), `eq missing` (single column), `ne missing` (single column), `land frame` (table), `lor frame` (table), `lxor frame` (table), `rand frame` (table), `ror frame` (table), `rxor frame` (table).

Two pandas behaviours are not reproduced by PlussMic and are not counted as differences. `DataFrame.cov(ddof=0)` in pandas uses
`ddof=1` whenever the frame holds a missing value, as its documentation says, while PlussMic's `DataFrame::covar` applies `ddof` always, so
the table covariance with `ddof=0` is compared on two columns without missing values. `DataFrame::matmul` raises an error when the frame holds a
missing value, so that call is compared on the rows that have none.

## Everyday calls



40 of the 40 calls in this family agree. Table 2 gives the accuracy of each call and Table 3 its time.

**Table 2. Accuracy: everyday calls, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `sum` | single column | 1 | 3.0e-08 | 6.4e-16 | agree |
| `mean` | single column | 1 | 2.8e-14 | 5.9e-16 | agree |
| `std` | single column | 1 | 4.3e-14 | 5.6e-16 | agree |
| `var` | single column | 1 | 6.4e-12 | 1.1e-15 | agree |
| `min` | single column | 1 | 0 | 0 | agree |
| `max` | single column | 1 | 0 | 0 | agree |
| `median` | single column | 1 | 0 | 0 | agree |
| `nunique` | single column | 1 | 0 | 0 | agree |
| `corr` | single column | 1 | 4.3e-17 | 4.3e-17 | agree |
| `cumsum` | single column | 1000000 | 0 | 0 | agree |
| `shift` | single column | 1000000 | 0 | 0 | agree |
| `diff` | single column | 1000000 | 0 | 0 | agree |
| `abs` | single column | 1000000 | 0 | 0 | agree |
| `add` | single column | 1000000 | 0 | 0 | agree |
| `mul_scalar` | single column | 1000000 | 0 | 0 | agree |
| `clip` | single column | 1000000 | 0 | 0 | agree |
| `fillna` | single column | 1000000 | 0 | 0 | agree |
| `dropna` | single column | 967742 | 0 | 0 | agree |
| `filter` | single column | 538727 | 0 | 0 | agree |
| `sort` | single column | 1000000 | 0 | 0 | agree |
| `rank` | single column | 1000000 | 0 | 0 | agree |
| `quantile` | single column | 3 | 1.4e-14 | 1.3e-16 | agree |
| `rolling_mean` | single column | 1000000 | 2.7e-09 | 2.2e-09 | agree |
| `ewm_mean` | single column | 1000000 | 1.7e-13 | 1.6e-14 | agree |
| `sum` | table | 1 | 3.0e-08 | 1.4e-15 | agree |
| `mean` | table | 1 | 2.8e-14 | 1.3e-15 | agree |
| `std` | table | 1 | 4.3e-14 | 5.6e-16 | agree |
| `corr` | table | 2 | 2.8e-17 | 2.8e-17 | agree |
| `group_sum` | table | 1000 | 2.2e-11 | 4.7e-16 | agree |
| `group_mean` | table | 1000 | 2.1e-14 | 4.5e-16 | agree |
| `group_count` | table | 1000 | 0 | 0 | agree |
| `sort` | table | 1000000 | 0 | 0 | agree |
| `filter` | table | 538727 | 0 | 0 | agree |
| `merge` | table | 1000000 | 0 | 0 | agree |
| `dropna` | table | 967742 | 0 | 0 | agree |
| `fillna` | table | 1000000 | 0 | 0 | agree |
| `cumsum` | table | 1000000 | 0 | 0 | agree |
| `shift` | table | 1000000 | 0 | 0 | agree |
| `rank` | table | 1000000 | 0 | 0 | agree |
| `drop_duplicates` | table | 1000 | 0 | 0 | agree |

**Table 3. Performance: everyday calls, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `sum` | single column | 1.74 | 2.67 | 1.54 |
| `mean` | single column | 1.85 | 2.62 | 1.42 |
| `std` | single column | 5.54 | 3.34 | 0.60 |
| `var` | single column | 3.90 | 3.28 | 0.84 |
| `min` | single column | 2.06 | 1.11 | 0.54 |
| `max` | single column | 1.92 | 1.10 | 0.57 |
| `median` | single column | 6.51 | 4.34 | 0.67 |
| `nunique` | single column | 3.59 | 1.46 | 0.41 |
| `corr` | single column | 8.36 | 2.45 | 0.29 |
| `cumsum` | single column | 6.23 | 2.33 | 0.37 |
| `shift` | single column | 1.06 | 0.26 | 0.25 |
| `diff` | single column | 1.62 | 1.12 | 0.69 |
| `abs` | single column | 1.59 | 0.17 | 0.11 |
| `add` | single column | 1.67 | 0.37 | 0.22 |
| `mul_scalar` | single column | 1.00 | 0.14 | 0.14 |
| `clip` | single column | 5.26 | 0.83 | 0.16 |
| `fillna` | single column | 2.14 | 1.52 | 0.71 |
| `dropna` | single column | 3.27 | 1.46 | 0.45 |
| `filter` | single column | 2.20 | 1.54 | 0.70 |
| `sort` | single column | 87.34 | 41.21 | 0.47 |
| `rank` | single column | 83.52 | 68.40 | 0.82 |
| `quantile` | single column | 7.64 | 6.74 | 0.88 |
| `rolling_mean` | single column | 10.93 | 6.87 | 0.63 |
| `ewm_mean` | single column | 8.04 | 2.43 | 0.30 |
| `sum` | table | 3.18 | 0.44 | 0.14 |
| `mean` | table | 5.71 | 0.43 | 0.07 |
| `std` | table | 9.65 | 1.68 | 0.17 |
| `corr` | table | 7.80 | 2.64 | 0.34 |
| `group_sum` | table | 9.90 | 4.51 | 0.46 |
| `group_mean` | table | 9.83 | 4.40 | 0.45 |
| `group_count` | table | 9.68 | 5.91 | 0.61 |
| `sort` | table | 102.84 | 38.27 | 0.37 |
| `filter` | table | 5.84 | 2.65 | 0.45 |
| `merge` | table | 29.38 | 51.47 | 1.75 |
| `dropna` | table | 12.80 | 3.55 | 0.28 |
| `fillna` | table | 5.61 | 2.33 | 0.42 |
| `cumsum` | table | 12.71 | 4.42 | 0.35 |
| `shift` | table | 1.68 | 0.46 | 0.27 |
| `rank` | table | 181.55 | 145.27 | 0.80 |
| `drop_duplicates` | table | 5.04 | 3.55 | 0.70 |

## Element-wise arithmetic, comparison, logic and mathematics



96 of the 96 calls in this family agree. Table 4 gives the accuracy of each call and Table 5 its time.

**Table 4. Accuracy: element-wise arithmetic, comparison, logic and mathematics, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `add scalar` | single column | 1000000 | 0 | 0 | agree |
| `add scalar` | table | 1000000 | 0 | 0 | agree |
| `sub scalar` | single column | 1000000 | 0 | 0 | agree |
| `sub scalar` | table | 1000000 | 0 | 0 | agree |
| `mul scalar` | single column | 1000000 | 0 | 0 | agree |
| `mul scalar` | table | 1000000 | 0 | 0 | agree |
| `div scalar` | single column | 1000000 | 0 | 0 | agree |
| `div scalar` | table | 1000000 | 0 | 0 | agree |
| `truediv scalar` | single column | 1000000 | 0 | 0 | agree |
| `truediv scalar` | table | 1000000 | 0 | 0 | agree |
| `floordiv scalar` | single column | 1000000 | 0 | 0 | agree |
| `floordiv scalar` | table | 1000000 | 0 | 0 | agree |
| `mod scalar` | single column | 1000000 | 0 | 0 | agree |
| `mod scalar` | table | 1000000 | 0 | 0 | agree |
| `pow scalar` | single column | 1000000 | 7.3e-12 | 2.2e-16 | agree |
| `pow scalar` | table | 1000000 | 7.3e-12 | 2.2e-16 | agree |
| `radd scalar` | single column | 1000000 | 0 | 0 | agree |
| `radd scalar` | table | 1000000 | 0 | 0 | agree |
| `rsub scalar` | single column | 1000000 | 0 | 0 | agree |
| `rsub scalar` | table | 1000000 | 0 | 0 | agree |
| `rmul scalar` | single column | 1000000 | 0 | 0 | agree |
| `rmul scalar` | table | 1000000 | 0 | 0 | agree |
| `rdiv scalar` | single column | 1000000 | 0 | 0 | agree |
| `rdiv scalar` | table | 1000000 | 0 | 0 | agree |
| `rtruediv scalar` | single column | 1000000 | 0 | 0 | agree |
| `rtruediv scalar` | table | 1000000 | 0 | 0 | agree |
| `rfloordiv scalar` | single column | 1000000 | 0 | 0 | agree |
| `rfloordiv scalar` | table | 1000000 | 0 | 0 | agree |
| `rmod scalar` | single column | 1000000 | 0 | 0 | agree |
| `rmod scalar` | table | 1000000 | 0 | 0 | agree |
| `rpow scalar` | single column | 1000000 | 0 | 0 | agree |
| `rpow scalar` | table | 1000000 | 0 | 0 | agree |
| `add shelf` | single column | 1000000 | 0 | 0 | agree |
| `sub shelf` | single column | 1000000 | 0 | 0 | agree |
| `mul shelf` | single column | 1000000 | 0 | 0 | agree |
| `div shelf` | single column | 1000000 | 0 | 0 | agree |
| `truediv shelf` | single column | 1000000 | 0 | 0 | agree |
| `floordiv shelf` | single column | 1000000 | 0 | 0 | agree |
| `mod shelf` | single column | 1000000 | 0 | 0 | agree |
| `pow shelf` | single column | 1000000 | 0 | 0 | agree |
| `add frame` | table | 1000000 | 0 | 0 | agree |
| `sub frame` | table | 1000000 | 0 | 0 | agree |
| `mul frame` | table | 1000000 | 0 | 0 | agree |
| `div frame` | table | 1000000 | 0 | 0 | agree |
| `eq scalar` | single column | 1000000 | 0 | 0 | agree |
| `eq scalar` | table | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `ne scalar` | single column | 1000000 | 0 | 0 | agree |
| `ne scalar` | table | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `lt scalar` | single column | 1000000 | 0 | 0 | agree |
| `lt scalar` | table | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `le scalar` | single column | 1000000 | 0 | 0 | agree |
| `le scalar` | table | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `gt scalar` | single column | 1000000 | 0 | 0 | agree |
| `gt scalar` | table | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `ge scalar` | single column | 1000000 | 0 | 0 | agree |
| `ge scalar` | table | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `compare scalar` | single column | 1000000 | 0 | 0 | agree |
| `compare scalar` | table | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `lt nonstrict` | table | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `gt nonstrict` | table | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `lt shelf` | single column | 1000000 | 0 | 0 | agree |
| `ge shelf` | single column | 1000000 | 0 | 0 | agree |
| `eq shelf` | single column | 1000000 | 0 | 0 | agree |
| `ne shelf` | single column | 1000000 | 0 | 0 | agree |
| `le shelf` | single column | 1000000 | 0 | 0 | agree |
| `gt shelf` | single column | 1000000 | 0 | 0 | agree |
| `lt missing` | single column | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `eq missing` | single column | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `ne missing` | single column | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `land shelf` | single column | 1000000 | 0 | 0 | agree |
| `land frame` | table | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `lor shelf` | single column | 1000000 | 0 | 0 | agree |
| `lor frame` | table | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `lxor shelf` | single column | 1000000 | 0 | 0 | agree |
| `lxor frame` | table | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `rand shelf` | single column | 1000000 | 0 | 0 | agree |
| `rand frame` | table | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `ror shelf` | single column | 1000000 | 0 | 0 | agree |
| `ror frame` | table | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `rxor shelf` | single column | 1000000 | 0 | 0 | agree |
| `rxor frame` | table | 1000000 | 0 | 0 | agree; missing cells stay missing |
| `abs plain` | single column | 1000000 | 0 | 0 | agree |
| `abs plain` | table | 1000000 | 0 | 0 | agree |
| `exp plain` | single column | 1000000 | 1.7e+69 | 2.2e-16 | agree |
| `exp plain` | table | 1000000 | 1.7e+69 | 2.2e-16 | agree |
| `log plain` | single column | 1000000 | 1.8e-15 | 2.8e-16 | agree |
| `log plain` | table | 1000000 | 1.8e-15 | 2.8e-16 | agree |
| `clip plain` | single column | 1000000 | 0 | 0 | agree |
| `clip plain` | table | 1000000 | 0 | 0 | agree |
| `round zero` | single column | 1000000 | 0 | 0 | agree |
| `round zero` | table | 1000000 | 0 | 0 | agree |
| `round two` | single column | 1000000 | 0 | 0 | agree |
| `round two` | table | 1000000 | 0 | 0 | agree |
| `round negative` | single column | 1000000 | 0 | 0 | agree |
| `between open` | single column | 1000000 | 0 | 0 | agree |
| `between closed` | single column | 1000000 | 0 | 0 | agree |

**Table 5. Performance: element-wise arithmetic, comparison, logic and mathematics, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `add scalar` | single column | 0.80 | 0.18 | 0.22 |
| `add scalar` | table | 0.67 | 0.32 | 0.47 |
| `sub scalar` | single column | 0.82 | 0.15 | 0.19 |
| `sub scalar` | table | 0.58 | 0.33 | 0.58 |
| `mul scalar` | single column | 0.78 | 0.15 | 0.19 |
| `mul scalar` | table | 0.57 | 0.32 | 0.56 |
| `div scalar` | single column | 0.85 | 0.15 | 0.18 |
| `div scalar` | table | 0.57 | 0.33 | 0.59 |
| `truediv scalar` | single column | 0.78 | 0.15 | 0.19 |
| `truediv scalar` | table | 0.57 | 0.33 | 0.58 |
| `floordiv scalar` | single column | 11.59 | 0.72 | 0.06 |
| `floordiv scalar` | table | 21.28 | 1.54 | 0.07 |
| `mod scalar` | single column | 11.91 | 2.48 | 0.21 |
| `mod scalar` | table | 21.50 | 5.04 | 0.23 |
| `pow scalar` | single column | 2.17 | 1.79 | 0.82 |
| `pow scalar` | table | 3.31 | 3.62 | 1.09 |
| `radd scalar` | single column | 0.85 | 0.45 | 0.54 |
| `radd scalar` | table | 0.59 | 0.97 | 1.64 |
| `rsub scalar` | single column | 0.93 | 0.46 | 0.50 |
| `rsub scalar` | table | 0.63 | 1.03 | 1.64 |
| `rmul scalar` | single column | 1.08 | 0.49 | 0.45 |
| `rmul scalar` | table | 0.61 | 1.04 | 1.71 |
| `rdiv scalar` | single column | 1.17 | 0.46 | 0.39 |
| `rdiv scalar` | table | 0.61 | 1.05 | 1.71 |
| `rtruediv scalar` | single column | 1.14 | 0.45 | 0.40 |
| `rtruediv scalar` | table | 0.65 | 0.98 | 1.52 |
| `rfloordiv scalar` | single column | 8.72 | 0.97 | 0.11 |
| `rfloordiv scalar` | table | 18.01 | 1.71 | 0.09 |
| `rmod scalar` | single column | 6.95 | 0.98 | 0.14 |
| `rmod scalar` | table | 7.66 | 2.10 | 0.27 |
| `rpow scalar` | single column | 8.80 | 11.17 | 1.27 |
| `rpow scalar` | table | 16.37 | 22.94 | 1.40 |
| `add shelf` | single column | 0.87 | 0.34 | 0.39 |
| `sub shelf` | single column | 1.06 | 0.42 | 0.39 |
| `mul shelf` | single column | 0.83 | 0.35 | 0.41 |
| `div shelf` | single column | 0.93 | 0.34 | 0.37 |
| `truediv shelf` | single column | 1.01 | 0.36 | 0.35 |
| `floordiv shelf` | single column | 10.28 | 0.67 | 0.07 |
| `mod shelf` | single column | 10.13 | 2.03 | 0.20 |
| `pow shelf` | single column | 11.20 | 11.19 | 1.00 |
| `add frame` | table | 0.62 | 1.19 | 1.91 |
| `sub frame` | table | 0.72 | 1.10 | 1.54 |
| `mul frame` | table | 0.60 | 1.13 | 1.88 |
| `div frame` | table | 0.64 | 1.23 | 1.92 |
| `eq scalar` | single column | 1.25 | 0.54 | 0.44 |
| `eq scalar` | table | 2.77 | 1.20 | 0.43 |
| `ne scalar` | single column | 1.32 | 0.62 | 0.47 |
| `ne scalar` | table | 3.01 | 1.07 | 0.35 |
| `lt scalar` | single column | 1.25 | 0.53 | 0.42 |
| `lt scalar` | table | 2.74 | 1.16 | 0.42 |
| `le scalar` | single column | 1.27 | 0.52 | 0.41 |
| `le scalar` | table | 2.85 | 1.06 | 0.37 |
| `gt scalar` | single column | 1.29 | 0.55 | 0.42 |
| `gt scalar` | table | 3.28 | 1.16 | 0.35 |
| `ge scalar` | single column | 1.47 | 0.56 | 0.38 |
| `ge scalar` | table | 4.39 | 1.10 | 0.25 |
| `compare scalar` | single column | 1.45 | 0.53 | 0.37 |
| `compare scalar` | table | 3.04 | 1.16 | 0.38 |
| `lt nonstrict` | table | 4.06 | 1.10 | 0.27 |
| `gt nonstrict` | table | 5.17 | 1.09 | 0.21 |
| `lt shelf` | single column | 3.36 | 0.40 | 0.12 |
| `ge shelf` | single column | 2.65 | 0.42 | 0.16 |
| `eq shelf` | single column | 1.33 | 0.16 | 0.12 |
| `ne shelf` | single column | 2.02 | 0.16 | 0.08 |
| `le shelf` | single column | 1.37 | 0.17 | 0.12 |
| `gt shelf` | single column | 1.51 | 0.16 | 0.10 |
| `lt missing` | single column | 1.25 | 0.52 | 0.42 |
| `eq missing` | single column | 1.16 | 0.75 | 0.65 |
| `ne missing` | single column | 1.33 | 0.76 | 0.57 |
| `land shelf` | single column | 1.28 | 0.63 | 0.50 |
| `land frame` | table | 2.09 | 1.63 | 0.78 |
| `lor shelf` | single column | 1.09 | 0.65 | 0.60 |
| `lor frame` | table | 2.46 | 1.61 | 0.66 |
| `lxor shelf` | single column | 1.36 | 0.54 | 0.39 |
| `lxor frame` | table | 2.38 | 1.62 | 0.68 |
| `rand shelf` | single column | 0.99 | 0.54 | 0.55 |
| `rand frame` | table | 2.59 | 1.65 | 0.64 |
| `ror shelf` | single column | 1.21 | 0.53 | 0.44 |
| `ror frame` | table | 2.75 | 1.62 | 0.59 |
| `rxor shelf` | single column | 1.31 | 0.53 | 0.41 |
| `rxor frame` | table | 3.53 | 1.60 | 0.45 |
| `abs plain` | single column | 1.68 | 0.13 | 0.08 |
| `abs plain` | table | 2.91 | 0.33 | 0.11 |
| `exp plain` | single column | 3.50 | 1.49 | 0.43 |
| `exp plain` | table | 7.18 | 2.99 | 0.42 |
| `log plain` | single column | 3.67 | 1.53 | 0.42 |
| `log plain` | table | 6.97 | 3.03 | 0.43 |
| `clip plain` | single column | 7.10 | 0.83 | 0.12 |
| `clip plain` | table | 11.26 | 1.71 | 0.15 |
| `round zero` | single column | 0.89 | 0.19 | 0.21 |
| `round zero` | table | 1.98 | 0.50 | 0.25 |
| `round two` | single column | 1.69 | 0.64 | 0.38 |
| `round two` | table | 3.47 | 1.21 | 0.35 |
| `round negative` | single column | 2.14 | 0.60 | 0.28 |
| `between open` | single column | 5.68 | 1.65 | 0.29 |
| `between closed` | single column | 2.85 | 1.71 | 0.60 |

## Statistics, cumulative statistics, ranking, correlation



88 of the 88 calls in this family agree. Table 6 gives the accuracy of each call and Table 7 its time.

**Table 6. Accuracy: statistics, cumulative statistics, ranking, correlation, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `prod plain` | single column | 1 | 0 | 0 | agree |
| `skew plain` | single column | 1 | 1.1e-15 | 1.1e-15 | agree |
| `kurtosis plain` | single column | 1 | 3.8e-15 | 3.3e-15 | agree |
| `se mean` | single column | 1 | 5.6e-17 | 5.6e-17 | agree |
| `std population` | single column | 1 | 5.7e-14 | 7.5e-16 | agree |
| `var population` | single column | 1 | 8.2e-12 | 1.4e-15 | agree |
| `std ddof2` | single column | 1 | 5.7e-14 | 7.5e-16 | agree |
| `var ddof2` | single column | 1 | 7.3e-12 | 1.3e-15 | agree |
| `count values` | single column | 1 | 0 | 0 | agree |
| `count bool` | single column | 1 | 0 | 0 | agree |
| `ndistinct dropnull` | single column | 1 | 0 | 0 | agree |
| `ndistinct keepnull` | single column | 1 | 0 | 0 | agree |
| `csmax plain` | single column | 1 | 0 | 0 | agree |
| `csmin plain` | single column | 1 | 0 | 0 | agree |
| `all mixed` | single column | 1 | 0 | 0 | agree |
| `all true` | single column | 1 | 0 | 0 | agree |
| `any mixed` | single column | 1 | 0 | 0 | agree |
| `any false` | single column | 1 | 0 | 0 | agree |
| `corr spearman` | single column | 1 | 8.2e-16 | 8.2e-16 | agree |
| `corr kendall` | single column | 1 | 1.4e-17 | 1.4e-17 | agree |
| `corr_with pearson` | single column | 1 | 4.3e-17 | 4.3e-17 | agree |
| `covar ddof1` | single column | 1 | 1.2e-13 | 1.2e-13 | agree |
| `covar ddof0` | single column | 1 | 1.2e-13 | 1.2e-13 | agree |
| `matmul plain` | single column | 1 | 2.4e-07 | 1.8e-16 | agree |
| `mode tied` | single column | 1000 | 0 | 0 | agree |
| `mode single` | single column | 1 | 0 | 0 | agree |
| `percentiles five` | single column | 5 | 1.4e-14 | 1.3e-16 | agree |
| `describe plain` | single column | 8 | 5.7e-14 | 7.5e-16 | agree |
| `cumprod plain` | single column | 1000000 | 0 | 0 | agree |
| `cummax plain` | single column | 1000000 | 0 | 0 | agree |
| `cummin plain` | single column | 1000000 | 0 | 0 | agree |
| `cumsum keepnull` | single column | 1000000 | 0 | 0 | agree |
| `cummax keepnull` | single column | 1000000 | 0 | 0 | agree |
| `rank lowest` | single column | 1000000 | 0 | 0 | agree |
| `rank highest` | single column | 1000000 | 0 | 0 | agree |
| `rank first` | single column | 1000000 | 0 | 0 | agree |
| `rank dense` | single column | 1000000 | 0 | 0 | agree |
| `rank descending` | single column | 1000000 | 0 | 0 | agree |
| `rank percentage` | single column | 1000000 | 0 | 0 | agree |
| `rank nulls_top` | single column | 1000000 | 0 | 0 | agree |
| `rank nulls_bottom` | single column | 1000000 | 0 | 0 | agree |
| `sum cases` | table | 2 | 3.0e-08 | 1.4e-15 | agree |
| `sum features` | table | 1000000 | 0 | 0 | agree |
| `mean cases` | table | 2 | 2.8e-14 | 1.3e-15 | agree |
| `mean features` | table | 1000000 | 0 | 0 | agree |
| `std cases` | table | 2 | 4.3e-14 | 5.6e-16 | agree |
| `std features` | table | 1000000 | 0 | 0 | agree |
| `var cases` | table | 2 | 6.4e-12 | 1.1e-15 | agree |
| `var features` | table | 1000000 | 0 | 0 | agree |
| `min cases` | table | 2 | 0 | 0 | agree |
| `min features` | table | 1000000 | 0 | 0 | agree |
| `max cases` | table | 2 | 0 | 0 | agree |
| `max features` | table | 1000000 | 0 | 0 | agree |
| `median cases` | table | 2 | 0 | 0 | agree |
| `median features` | table | 1000000 | 0 | 0 | agree |
| `count cases` | table | 2 | 0 | 0 | agree |
| `count features` | table | 1000000 | 0 | 0 | agree |
| `prod cases` | table | 2 | 0 | 0 | agree |
| `prod features` | table | 1000000 | 0 | 0 | agree |
| `skew cases` | table | 2 | 1.1e-15 | 1.1e-15 | agree |
| `kurtosis cases` | table | 2 | 3.8e-15 | 3.3e-15 | agree |
| `se cases` | table | 2 | 5.6e-17 | 5.6e-17 | agree |
| `se features` | table | 1000000 | 0 | 0 | agree |
| `std ddof0` | table | 2 | 5.7e-14 | 7.5e-16 | agree |
| `var ddof0` | table | 2 | 8.2e-12 | 1.4e-15 | agree |
| `sum keepnull` | table | 2 | 8.4e-09 | 1.4e-15 | agree |
| `mean keepnull` | table | 2 | 8.0e-15 | 1.3e-15 | agree |
| `ndistinct cases` | table | 3 | 0 | 0 | agree |
| `csmax cases` | table | 2 | 0 | 0 | agree |
| `csmin cases` | table | 2 | 0 | 0 | agree |
| `all true` | table | 2 | 0 | 0 | agree |
| `any mixed` | table | 2 | 0 | 0 | agree |
| `corr_with pearson` | table | 2 | 2.6e-17 | 2.6e-17 | agree |
| `covar ddof1` | table | 2 | 7.6e-11 | 7.0e-14 | agree |
| `covar complete` | table | 2 | 2.7e-12 | 2.2e-15 | agree |
| `percentiles five` | table | 5 | 1.4e-14 | 1.7e-16 | agree |
| `describe plain` | table | 8 | 1.3e-12 | 3.8e-14 | agree |
| `mode single` | table | 1 | 0 | 0 | agree |
| `matmul plain` | table | 967742 | 0 | 0 | agree |
| `cumprod plain` | table | 1000000 | 0 | 0 | agree |
| `cummax plain` | table | 1000000 | 0 | 0 | agree |
| `cummin plain` | table | 1000000 | 0 | 0 | agree |
| `cumsum keepnull` | table | 1000000 | 0 | 0 | agree |
| `rank lowest` | table | 1000000 | 0 | 0 | agree |
| `rank dense` | table | 1000000 | 0 | 0 | agree |
| `rank descending` | table | 1000000 | 0 | 0 | agree |
| `rank percentage` | table | 1000000 | 0 | 0 | agree |
| `rank nulls_top` | table | 1000000 | 0 | 0 | agree |

**Table 7. Performance: statistics, cumulative statistics, ranking, correlation, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `prod plain` | single column | 2.34 | 1.29 | 0.55 |
| `skew plain` | single column | 6.29 | 4.47 | 0.71 |
| `kurtosis plain` | single column | 6.02 | 3.79 | 0.63 |
| `se mean` | single column | 8.39 | 3.47 | 0.41 |
| `std population` | single column | 5.52 | 3.31 | 0.60 |
| `var population` | single column | 4.28 | 3.24 | 0.76 |
| `std ddof2` | single column | 6.78 | 3.70 | 0.55 |
| `var ddof2` | single column | 4.45 | 3.57 | 0.80 |
| `count values` | single column | 0.66 | 0.06 | 0.09 |
| `count bool` | single column | 0.21 | 0.16 | 0.75 |
| `ndistinct dropnull` | single column | 28.10 | 31.83 | 1.13 |
| `ndistinct keepnull` | single column | 24.21 | 33.36 | 1.38 |
| `csmax plain` | single column | 0.92 | 1.42 | 1.54 |
| `csmin plain` | single column | 0.84 | 1.44 | 1.70 |
| `all mixed` | single column | 0.00 | 0.00 | 0.34 |
| `all true` | single column | 0.02 | 0.02 | 1.39 |
| `any mixed` | single column | 0.00 | 0.00 | 0.33 |
| `any false` | single column | 0.02 | 0.02 | 1.54 |
| `corr spearman` | single column | 193.04 | 203.72 | 1.06 |
| `corr kendall` | single column | 0.83 | 0.77 | 0.93 |
| `corr_with pearson` | single column | 19.17 | 2.14 | 0.11 |
| `covar ddof1` | single column | 9.64 | 2.14 | 0.22 |
| `covar ddof0` | single column | 9.36 | 2.16 | 0.23 |
| `matmul plain` | single column | 0.16 | 0.15 | 0.94 |
| `mode tied` | single column | 5.39 | 4.46 | 0.83 |
| `mode single` | single column | 5.10 | 3.84 | 0.75 |
| `percentiles five` | single column | 8.77 | 9.67 | 1.10 |
| `describe plain` | single column | 21.07 | 9.32 | 0.44 |
| `cumprod plain` | single column | 5.27 | 2.26 | 0.43 |
| `cummax plain` | single column | 5.28 | 2.11 | 0.40 |
| `cummin plain` | single column | 5.68 | 2.17 | 0.38 |
| `cumsum keepnull` | single column | 4.26 | 3.91 | 0.92 |
| `cummax keepnull` | single column | 3.78 | 3.73 | 0.99 |
| `rank lowest` | single column | 135.61 | 78.36 | 0.58 |
| `rank highest` | single column | 134.56 | 78.39 | 0.58 |
| `rank first` | single column | 197.25 | 78.48 | 0.40 |
| `rank dense` | single column | 167.17 | 79.08 | 0.47 |
| `rank descending` | single column | 135.46 | 79.48 | 0.59 |
| `rank percentage` | single column | 148.46 | 79.38 | 0.53 |
| `rank nulls_top` | single column | 79.83 | 71.97 | 0.90 |
| `rank nulls_bottom` | single column | 83.76 | 71.73 | 0.86 |
| `sum cases` | table | 2.72 | 0.43 | 0.16 |
| `sum features` | table | 67.41 | 12.98 | 0.19 |
| `mean cases` | table | 3.74 | 0.43 | 0.12 |
| `mean features` | table | 70.78 | 14.17 | 0.20 |
| `std cases` | table | 9.41 | 1.71 | 0.18 |
| `std features` | table | 102.51 | 18.06 | 0.18 |
| `var cases` | table | 6.06 | 1.70 | 0.28 |
| `var features` | table | 84.59 | 20.45 | 0.24 |
| `min cases` | table | 4.19 | 1.56 | 0.37 |
| `min features` | table | 73.89 | 14.34 | 0.19 |
| `max cases` | table | 5.63 | 1.51 | 0.27 |
| `max features` | table | 77.30 | 14.44 | 0.19 |
| `median cases` | table | 11.66 | 4.24 | 0.36 |
| `median features` | table | 154.14 | 20.50 | 0.13 |
| `count cases` | table | 1.14 | 0.06 | 0.06 |
| `count features` | table | 60.70 | 4.86 | 0.08 |
| `prod cases` | table | 6.11 | 1.39 | 0.23 |
| `prod features` | table | 70.56 | 14.25 | 0.20 |
| `skew cases` | table | 12.53 | 8.64 | 0.69 |
| `kurtosis cases` | table | 15.35 | 7.54 | 0.49 |
| `se cases` | table | 23.27 | 6.70 | 0.29 |
| `se features` | table | 150.10 | 22.21 | 0.15 |
| `std ddof0` | table | 10.88 | 6.60 | 0.61 |
| `var ddof0` | table | 8.28 | 6.95 | 0.84 |
| `sum keepnull` | table | 0.51 | 0.41 | 0.80 |
| `mean keepnull` | table | 0.50 | 0.43 | 0.86 |
| `ndistinct cases` | table | 55.01 | 68.84 | 1.25 |
| `csmax cases` | table | 4.82 | 2.07 | 0.43 |
| `csmin cases` | table | 4.84 | 2.25 | 0.46 |
| `all true` | table | 1.44 | 0.72 | 0.50 |
| `any mixed` | table | 1.30 | 0.03 | 0.03 |
| `corr_with pearson` | table | 54.29 | 5.29 | 0.10 |
| `covar ddof1` | table | 9.33 | 2.39 | 0.26 |
| `covar complete` | table | 7.62 | 4.15 | 0.55 |
| `percentiles five` | table | 20.51 | 21.18 | 1.03 |
| `describe plain` | table | 48.24 | 10.44 | 0.22 |
| `mode single` | table | 16.70 | 8.51 | 0.51 |
| `matmul plain` | table | 24.94 | 22.67 | 0.91 |
| `cumprod plain` | table | 15.65 | 5.04 | 0.32 |
| `cummax plain` | table | 13.89 | 4.42 | 0.32 |
| `cummin plain` | table | 14.20 | 4.43 | 0.31 |
| `cumsum keepnull` | table | 8.71 | 7.86 | 0.90 |
| `rank lowest` | table | 161.30 | 155.06 | 0.96 |
| `rank dense` | table | 157.90 | 154.61 | 0.98 |
| `rank descending` | table | 195.83 | 143.57 | 0.73 |
| `rank percentage` | table | 198.03 | 143.94 | 0.73 |
| `rank nulls_top` | table | 195.25 | 146.61 | 0.75 |

## Text

The text calls run on the first 200,000 rows of a text column built the same way on both sides: three spellings of "item", a number and a
suffix, with spaces around them, and one row in 50 missing. The `normalize` and `encode` calls run on a second column that mixes the composed and
the decomposed spelling of "café". The `indicate` call runs on a third column of two tags from a list of six, separated by a bar.
A text result is compared through a checksum of each string (the crc32 of its bytes plus 2^32 times its length), which both sides compute after
the clock stops, so a result agrees only when every string is the same.

58 of the 58 calls in this family agree. Table 8 gives the accuracy of each call and Table 9 its time.

**Table 8. Accuracy: text, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `strip plain` | single column | 200000 | 0 | 0 | agree |
| `strip chars` | single column | 200000 | 0 | 0 | agree |
| `lstrip plain` | single column | 200000 | 0 | 0 | agree |
| `lstrip chars` | single column | 200000 | 0 | 0 | agree |
| `rstrip plain` | single column | 200000 | 0 | 0 | agree |
| `rstrip chars` | single column | 200000 | 0 | 0 | agree |
| `lower plain` | single column | 200000 | 0 | 0 | agree |
| `upper plain` | single column | 200000 | 0 | 0 | agree |
| `casefold plain` | single column | 200000 | 0 | 0 | agree |
| `titlecase plain` | single column | 200000 | 0 | 0 | agree |
| `length plain` | single column | 200000 | 0 | 0 | agree |
| `starts plain` | single column | 200000 | 0 | 0 | agree |
| `ends plain` | single column | 200000 | 0 | 0 | agree |
| `has literal` | single column | 200000 | 0 | 0 | agree |
| `has ignorecase` | single column | 200000 | 0 | 0 | agree |
| `has regex` | single column | 200000 | 0 | 0 | agree |
| `count literal` | single column | 200000 | 0 | 0 | agree |
| `count regex` | single column | 200000 | 0 | 0 | agree |
| `matches search` | single column | 200000 | 0 | 0 | agree |
| `matches full` | single column | 200000 | 0 | 0 | agree |
| `fullmatch plain` | single column | 200000 | 0 | 0 | agree |
| `replace literal` | single column | 200000 | 0 | 0 | agree |
| `replace regex` | single column | 200000 | 0 | 0 | agree |
| `pad left` | single column | 200000 | 0 | 0 | agree |
| `pad right` | single column | 200000 | 0 | 0 | agree |
| `pad center` | single column | 200000 | 0 | 0 | agree |
| `chars window` | single column | 200000 | 0 | 0 | agree |
| `chars tail` | single column | 200000 | 0 | 0 | agree |
| `chars step` | single column | 200000 | 0 | 0 | agree |
| `normalize nfc` | single column | 200000 | 0 | 0 | agree |
| `normalize nfd` | single column | 200000 | 0 | 0 | agree |
| `normalize nfkc` | single column | 200000 | 0 | 0 | agree |
| `normalize nfkd` | single column | 200000 | 0 | 0 | agree |
| `encode base64` | single column | 200000 | 0 | 0 | agree |
| `split delimiter` | single column | 200000 | 0 | 0 | agree |
| `split limit` | single column | 200000 | 0 | 0 | agree |
| `split regex` | single column | 200000 | 0 | 0 | agree |
| `partition plain` | single column | 200000 | 0 | 0 | agree |
| `extract plain` | single column | 200000 | 0 | 0 | agree |
| `findall plain` | single column | 200000 | 0 | 0 | agree |
| `indicate plain` | single column | 200000 | 0 | 0 | agree |
| `strip plain` | table | 200000 | 0 | 0 | agree |
| `lstrip plain` | table | 200000 | 0 | 0 | agree |
| `rstrip plain` | table | 200000 | 0 | 0 | agree |
| `lower plain` | table | 200000 | 0 | 0 | agree |
| `upper plain` | table | 200000 | 0 | 0 | agree |
| `casefold plain` | table | 200000 | 0 | 0 | agree |
| `titlecase plain` | table | 200000 | 0 | 0 | agree |
| `length plain` | table | 200000 | 0 | 0 | agree |
| `starts plain` | table | 200000 | 0 | 0 | agree |
| `ends plain` | table | 200000 | 0 | 0 | agree |
| `has literal` | table | 200000 | 0 | 0 | agree |
| `count literal` | table | 200000 | 0 | 0 | agree |
| `replace literal` | table | 200000 | 0 | 0 | agree |
| `pad left` | table | 200000 | 0 | 0 | agree |
| `chars window` | table | 200000 | 0 | 0 | agree |
| `normalize nfd` | table | 200000 | 0 | 0 | agree |
| `encode base64` | table | 200000 | 0 | 0 | agree |

**Table 9. Performance: text, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `strip plain` | single column | 18.56 | 2.01 | 0.11 |
| `strip chars` | single column | 21.52 | 4.27 | 0.20 |
| `lstrip plain` | single column | 19.08 | 1.84 | 0.10 |
| `lstrip chars` | single column | 21.30 | 3.99 | 0.19 |
| `rstrip plain` | single column | 19.25 | 1.86 | 0.10 |
| `rstrip chars` | single column | 19.58 | 4.04 | 0.21 |
| `lower plain` | single column | 12.84 | 2.37 | 0.18 |
| `upper plain` | single column | 17.17 | 2.56 | 0.15 |
| `casefold plain` | single column | 12.46 | 2.76 | 0.22 |
| `titlecase plain` | single column | 25.83 | 23.96 | 0.93 |
| `length plain` | single column | 18.28 | 2.18 | 0.12 |
| `starts plain` | single column | 29.23 | 1.68 | 0.06 |
| `ends plain` | single column | 29.42 | 1.71 | 0.06 |
| `has literal` | single column | 19.04 | 1.86 | 0.10 |
| `has ignorecase` | single column | 23.34 | 20.26 | 0.87 |
| `has regex` | single column | 49.27 | 110.49 | 2.24 |
| `count literal` | single column | 40.36 | 45.48 | 1.13 |
| `count regex` | single column | 109.20 | 113.20 | 1.04 |
| `matches search` | single column | 35.77 | 35.52 | 0.99 |
| `matches full` | single column | 38.39 | 10.93 | 0.28 |
| `fullmatch plain` | single column | 57.82 | 67.94 | 1.17 |
| `replace literal` | single column | 22.80 | 6.27 | 0.28 |
| `replace regex` | single column | 127.66 | 121.49 | 0.95 |
| `pad left` | single column | 21.45 | 15.98 | 0.74 |
| `pad right` | single column | 21.38 | 15.12 | 0.71 |
| `pad center` | single column | 22.01 | 17.10 | 0.78 |
| `chars window` | single column | 19.53 | 2.61 | 0.13 |
| `chars tail` | single column | 18.07 | 2.39 | 0.13 |
| `chars step` | single column | 20.31 | 4.01 | 0.20 |
| `normalize nfc` | single column | 36.03 | 10.75 | 0.30 |
| `normalize nfd` | single column | 31.12 | 9.67 | 0.31 |
| `normalize nfkc` | single column | 37.61 | 10.99 | 0.29 |
| `normalize nfkd` | single column | 33.26 | 10.12 | 0.30 |
| `encode base64` | single column | 56.53 | 9.51 | 0.17 |
| `split delimiter` | single column | 148.50 | 33.03 | 0.22 |
| `split limit` | single column | 167.60 | 32.51 | 0.19 |
| `split regex` | single column | 204.53 | 277.13 | 1.35 |
| `partition plain` | single column | 166.03 | 12.18 | 0.07 |
| `extract plain` | single column | 126.10 | 244.39 | 1.94 |
| `findall plain` | single column | 127.43 | 133.95 | 1.05 |
| `indicate plain` | single column | 360.98 | 27.85 | 0.08 |
| `strip plain` | table | 37.60 | 3.55 | 0.09 |
| `lstrip plain` | table | 38.47 | 3.58 | 0.09 |
| `rstrip plain` | table | 37.44 | 3.54 | 0.09 |
| `lower plain` | table | 37.24 | 12.50 | 0.34 |
| `upper plain` | table | 41.20 | 13.69 | 0.33 |
| `casefold plain` | table | 31.83 | 12.57 | 0.40 |
| `titlecase plain` | table | 47.02 | 33.84 | 0.72 |
| `length plain` | table | 50.42 | 3.78 | 0.07 |
| `starts plain` | table | 59.97 | 3.33 | 0.06 |
| `ends plain` | table | 60.56 | 3.46 | 0.06 |
| `has literal` | table | 40.44 | 4.78 | 0.12 |
| `count literal` | table | 93.47 | 81.92 | 0.88 |
| `replace literal` | table | 45.84 | 10.50 | 0.23 |
| `pad left` | table | 49.42 | 30.82 | 0.62 |
| `chars window` | table | 44.85 | 5.17 | 0.12 |
| `normalize nfd` | table | 56.18 | 23.81 | 0.42 |
| `encode base64` | table | 114.30 | 32.08 | 0.28 |

## Dates and times

The date calls run on the first 500,000 rows of a column of instants that start at 2020-09-13 12:26:40 UTC and advance by 2,113 seconds a row,
so they cross about 33 years including leap days, month ends and daylight-saving changes, with one row in 40 missing. A second column is 36 hours
later. A result that is a timestamp is compared as whole seconds since the epoch, and a text result through a checksum of each string. The pandas
side converts time zones with Python's `zoneinfo` rules: pandas's default time zone handling stops its daylight-saving table at the year 2037, and
this data runs past it. `span` in days is a count of whole days in PlussMic (the reference says so), so it is compared with the whole days of
pandas's time difference.

49 of the 49 calls in this family agree. Table 10 gives the accuracy of each call and Table 11 its time.

**Table 10. Accuracy: dates and times, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `isnat plain` | single column | 500000 | 0 | 0 | agree |
| `valid plain` | single column | 500000 | 0 | 0 | agree |
| `year plain` | single column | 500000 | 0 | 0 | agree |
| `month plain` | single column | 500000 | 0 | 0 | agree |
| `day plain` | single column | 500000 | 0 | 0 | agree |
| `hour plain` | single column | 500000 | 0 | 0 | agree |
| `minute plain` | single column | 500000 | 0 | 0 | agree |
| `second plain` | single column | 500000 | 0 | 0 | agree |
| `weekday plain` | single column | 500000 | 0 | 0 | agree |
| `yearday plain` | single column | 500000 | 0 | 0 | agree |
| `quarter plain` | single column | 500000 | 0 | 0 | agree |
| `week plain` | single column | 500000 | 0 | 0 | agree |
| `weekend plain` | single column | 500000 | 0 | 0 | agree |
| `month_start plain` | single column | 500000 | 0 | 0 | agree |
| `month_end plain` | single column | 500000 | 0 | 0 | agree |
| `leap plain` | single column | 500000 | 0 | 0 | agree |
| `weekday_name plain` | single column | 500000 | 0 | 0 | agree |
| `month_name plain` | single column | 500000 | 0 | 0 | agree |
| `fmt plain` | single column | 500000 | 0 | 0 | agree |
| `iso plain` | single column | 500000 | 0 | 0 | agree |
| `epoch seconds` | single column | 500000 | 0 | 0 | agree |
| `epoch millis` | single column | 500000 | 0 | 0 | agree |
| `epoch days` | single column | 500000 | 0 | 0 | agree |
| `span days` | single column | 500000 | 0 | 0 | agree |
| `span seconds` | single column | 500000 | 0 | 0 | agree |
| `floor hour` | single column | 500000 | 0 | 0 | agree |
| `ceil hour` | single column | 500000 | 0 | 0 | agree |
| `round hour` | single column | 500000 | 0 | 0 | agree |
| `floor day` | single column | 500000 | 0 | 0 | agree |
| `ceil day` | single column | 500000 | 0 | 0 | agree |
| `round day` | single column | 500000 | 0 | 0 | agree |
| `date plain` | single column | 500000 | 0 | 0 | agree |
| `time plain` | single column | 500000 | 0 | 0 | agree |
| `shift days` | single column | 500000 | 0 | 0 | agree |
| `shift months` | single column | 500000 | 0 | 0 | agree |
| `shift years` | single column | 500000 | 0 | 0 | agree |
| `shift hours` | single column | 500000 | 0 | 0 | agree |
| `period month` | single column | 500000 | 0 | 0 | agree |
| `period year` | single column | 500000 | 0 | 0 | agree |
| `tz hour` | single column | 500000 | 0 | 0 | agree |
| `tz date` | single column | 500000 | 0 | 0 | agree |
| `utc hour` | single column | 500000 | 0 | 0 | agree |
| `year plain` | table | 500000 | 0 | 0 | agree |
| `month plain` | table | 500000 | 0 | 0 | agree |
| `weekday plain` | table | 500000 | 0 | 0 | agree |
| `floor hour` | table | 500000 | 0 | 0 | agree |
| `fmt plain` | table | 500000 | 0 | 0 | agree |
| `shift days` | table | 500000 | 0 | 0 | agree |
| `epoch seconds` | table | 500000 | 0 | 0 | agree |

**Table 11. Performance: dates and times, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `isnat plain` | single column | 0.62 | 0.77 | 1.24 |
| `valid plain` | single column | 0.74 | 0.53 | 0.71 |
| `year plain` | single column | 7.97 | 1.89 | 0.24 |
| `month plain` | single column | 7.13 | 1.90 | 0.27 |
| `day plain` | single column | 7.32 | 1.90 | 0.26 |
| `hour plain` | single column | 7.47 | 1.91 | 0.26 |
| `minute plain` | single column | 7.45 | 1.88 | 0.25 |
| `second plain` | single column | 7.40 | 1.90 | 0.26 |
| `weekday plain` | single column | 10.81 | 2.73 | 0.25 |
| `yearday plain` | single column | 8.18 | 2.41 | 0.29 |
| `quarter plain` | single column | 10.70 | 1.98 | 0.18 |
| `week plain` | single column | 19.34 | 4.13 | 0.21 |
| `weekend plain` | single column | 14.14 | 2.39 | 0.17 |
| `month_start plain` | single column | 10.74 | 2.36 | 0.22 |
| `month_end plain` | single column | 8.57 | 2.93 | 0.34 |
| `leap plain` | single column | 11.72 | 2.54 | 0.22 |
| `weekday_name plain` | single column | 59.68 | 37.38 | 0.63 |
| `month_name plain` | single column | 53.81 | 36.00 | 0.67 |
| `fmt plain` | single column | 440.15 | 74.80 | 0.17 |
| `iso plain` | single column | 1,412.77 | 198.81 | 0.14 |
| `epoch seconds` | single column | 4.94 | 1.50 | 0.30 |
| `epoch millis` | single column | 4.80 | 1.49 | 0.31 |
| `epoch days` | single column | 4.51 | 1.45 | 0.32 |
| `span days` | single column | 8.54 | 1.87 | 0.22 |
| `span seconds` | single column | 6.21 | 1.94 | 0.31 |
| `floor hour` | single column | 7.65 | 0.90 | 0.12 |
| `ceil hour` | single column | 11.45 | 0.92 | 0.08 |
| `round hour` | single column | 46.43 | 1.04 | 0.02 |
| `floor day` | single column | 3.83 | 0.91 | 0.24 |
| `ceil day` | single column | 3.62 | 0.93 | 0.26 |
| `round day` | single column | 48.05 | 1.05 | 0.02 |
| `date plain` | single column | 6.40 | 0.87 | 0.14 |
| `time plain` | single column | 24.70 | 1.02 | 0.04 |
| `shift days` | single column | 3.07 | 1.86 | 0.61 |
| `shift months` | single column | 21.37 | 4.27 | 0.20 |
| `shift years` | single column | 22.01 | 4.11 | 0.19 |
| `shift hours` | single column | 6.98 | 0.74 | 0.11 |
| `period month` | single column | 35.35 | 1.42 | 0.04 |
| `period year` | single column | 30.52 | 1.43 | 0.05 |
| `tz hour` | single column | 192.33 | 5.45 | 0.03 |
| `tz date` | single column | 2,096.83 | 3.41 | 0.00 |
| `utc hour` | single column | 11.18 | 2.10 | 0.19 |
| `year plain` | table | 15.33 | 3.75 | 0.24 |
| `month plain` | table | 14.22 | 3.77 | 0.26 |
| `weekday plain` | table | 20.51 | 5.35 | 0.26 |
| `floor hour` | table | 9.83 | 1.85 | 0.19 |
| `fmt plain` | table | 399.50 | 101.43 | 0.25 |
| `shift days` | table | 6.65 | 3.54 | 0.53 |
| `epoch seconds` | table | 6.24 | 3.08 | 0.49 |

## Missing values, duplicates and row picking

The missing-value calls run on columns built the same way on both sides. `a` has a missing cell (NULL) in one row of 31, and `runs` has gaps five
cells long, so the `limit` options of the gap-filling calls take effect. `cx` holds NaN, +inf and -inf values and no missing cells, `cy` holds more NaN,
and `mixed` is `cx` with the missing cells of `a`. PlussMic keeps a NULL (no value) apart from a NaN (a value), and pandas does not, so each test
runs on the column that has only the kind it asks about, and the calls that cover both (`invalid`, `fillinvalid`, `dropinvalid`) run on `mixed`. The
row-picking calls take 100,000 rows, and `top` and `bottom` take 1,000.

99 of the 99 calls in this family agree. Table 12 gives the accuracy of each call and Table 13 its time.

**Table 12. Accuracy: missing values, duplicates and row picking, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `isnull plain` | single column | 1000000 | 0 | 0 | agree |
| `notnull plain` | single column | 1000000 | 0 | 0 | agree |
| `isnan plain` | single column | 1000000 | 0 | 0 | agree |
| `notnan plain` | single column | 1000000 | 0 | 0 | agree |
| `isinf plain` | single column | 1000000 | 0 | 0 | agree |
| `notinf plain` | single column | 1000000 | 0 | 0 | agree |
| `isposinf plain` | single column | 1000000 | 0 | 0 | agree |
| `isneginf plain` | single column | 1000000 | 0 | 0 | agree |
| `isfinite plain` | single column | 1000000 | 0 | 0 | agree |
| `invalid plain` | single column | 1000000 | 0 | 0 | agree |
| `nnull plain` | single column | 1 | 0 | 0 | agree |
| `nnan plain` | single column | 1 | 0 | 0 | agree |
| `nposinf plain` | single column | 1 | 0 | 0 | agree |
| `nneginf plain` | single column | 1 | 0 | 0 | agree |
| `fillnan plain` | single column | 1000000 | 0 | 0 | agree |
| `fillinf plain` | single column | 1000000 | 0 | 0 | agree |
| `fillposinf plain` | single column | 1000000 | 0 | 0 | agree |
| `fillneginf plain` | single column | 1000000 | 0 | 0 | agree |
| `fillinvalid plain` | single column | 1000000 | 0 | 0 | agree |
| `dropnan plain` | single column | 981756 | 0 | 0 | agree |
| `dropinf plain` | single column | 966933 | 0 | 0 | agree |
| `dropposinf plain` | single column | 983327 | 0 | 0 | agree |
| `dropneginf plain` | single column | 983606 | 0 | 0 | agree |
| `dropinvalid plain` | single column | 918087 | 0 | 0 | agree |
| `ffill plain` | single column | 1000000 | 0 | 0 | agree |
| `ffill limit` | single column | 1000000 | 0 | 0 | agree |
| `bfill plain` | single column | 1000000 | 0 | 0 | agree |
| `bfill limit` | single column | 1000000 | 0 | 0 | agree |
| `interp plain` | single column | 1000000 | 0 | 0 | agree |
| `interp limit` | single column | 1000000 | 0 | 0 | agree |
| `ffill run` | single column | 1000000 | 0 | 0 | agree |
| `ffill run_limit` | single column | 1000000 | 0 | 0 | agree |
| `bfill run` | single column | 1000000 | 0 | 0 | agree |
| `bfill run_limit` | single column | 1000000 | 0 | 0 | agree |
| `interp run` | single column | 1000000 | 2.8e-14 | 5.8e-15 | agree |
| `interp run_limit` | single column | 1000000 | 2.8e-14 | 2.5e-15 | agree |
| `replace number` | single column | 1000000 | 0 | 0 | agree |
| `put shelf` | single column | 1000000 | 0 | 0 | agree |
| `put scalar` | single column | 1000000 | 0 | 0 | agree |
| `put null` | single column | 1000000 | 0 | 0 | agree |
| `duplicated first` | single column | 1000000 | 0 | 0 | agree |
| `duplicated last` | single column | 1000000 | 0 | 0 | agree |
| `repeated plain` | single column | 1000000 | 0 | 0 | agree |
| `distinct plain` | single column | 113 | 0 | 0 | agree |
| `freq plain` | single column | 113 | 0 | 0 | agree |
| `take plain` | single column | 100000 | 0 | 0 | agree |
| `head plain` | single column | 100000 | 0 | 0 | agree |
| `tail plain` | single column | 100000 | 0 | 0 | agree |
| `slice plain` | single column | 899000 | 0 | 0 | agree |
| `view plain` | single column | 899000 | 0 | 0 | agree |
| `top plain` | single column | 1000 | 0 | 0 | agree |
| `bottom plain` | single column | 1000 | 0 | 0 | agree |
| `isnull plain` | table | 1000000 | 0 | 0 | agree |
| `notnull plain` | table | 1000000 | 0 | 0 | agree |
| `isnan plain` | table | 1000000 | 0 | 0 | agree |
| `notnan plain` | table | 1000000 | 0 | 0 | agree |
| `isinf plain` | table | 1000000 | 0 | 0 | agree |
| `notinf plain` | table | 1000000 | 0 | 0 | agree |
| `isposinf plain` | table | 1000000 | 0 | 0 | agree |
| `isneginf plain` | table | 1000000 | 0 | 0 | agree |
| `invalid plain` | table | 1000000 | 0 | 0 | agree |
| `fillnan plain` | table | 1000000 | 0 | 0 | agree |
| `fillinf plain` | table | 1000000 | 0 | 0 | agree |
| `fillposinf plain` | table | 1000000 | 0 | 0 | agree |
| `fillneginf plain` | table | 1000000 | 0 | 0 | agree |
| `fillinvalid plain` | table | 1000000 | 0 | 0 | agree |
| `fillnull features` | table | 1000000 | 0 | 0 | agree |
| `dropnan any` | table | 892561 | 0 | 0 | agree |
| `dropnan all` | table | 981756 | 0 | 0 | agree |
| `dropinf any` | table | 966933 | 0 | 0 | agree |
| `dropposinf any` | table | 983327 | 0 | 0 | agree |
| `dropneginf any` | table | 983606 | 0 | 0 | agree |
| `dropinvalid any` | table | 918087 | 0 | 0 | agree |
| `dropnull all` | table | 1000000 | 0 | 0 | agree |
| `dropnull threshold` | table | 967742 | 0 | 0 | agree |
| `dropnull subset` | table | 967742 | 0 | 0 | agree |
| `ffill plain` | table | 1000000 | 0 | 0 | agree |
| `ffill limit` | table | 1000000 | 0 | 0 | agree |
| `bfill plain` | table | 1000000 | 0 | 0 | agree |
| `bfill limit` | table | 1000000 | 0 | 0 | agree |
| `interp plain` | table | 1000000 | 0 | 0 | agree |
| `interp limit` | table | 1000000 | 0 | 0 | agree |
| `replace number` | table | 1000000 | 0 | 0 | agree |
| `mask plain` | table | 1000000 | 0 | 0 | agree |
| `put shelf` | table | 1000000 | 0 | 0 | agree |
| `put scalar` | table | 1000000 | 0 | 0 | agree |
| `drop_duplicates first` | table | 1000 | 0 | 0 | agree |
| `drop_duplicates last` | table | 1000 | 0 | 0 | agree |
| `duplicated first` | table | 1000000 | 0 | 0 | agree |
| `duplicated last` | table | 1000000 | 0 | 0 | agree |
| `repeated plain` | table | 1000000 | 0 | 0 | agree |
| `freq plain` | table | 1000 | 0 | 0 | agree |
| `take plain` | table | 100000 | 0 | 0 | agree |
| `head plain` | table | 100000 | 0 | 0 | agree |
| `tail plain` | table | 100000 | 0 | 0 | agree |
| `slice plain` | table | 899000 | 0 | 0 | agree |
| `view plain` | table | 899000 | 0 | 0 | agree |
| `top plain` | table | 1000 | 0 | 0 | agree |
| `bottom plain` | table | 1000 | 0 | 0 | agree |

**Table 13. Performance: missing values, duplicates and row picking, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `isnull plain` | single column | 1.00 | 0.42 | 0.42 |
| `notnull plain` | single column | 1.15 | 0.00 | 0.00 |
| `isnan plain` | single column | 1.19 | 0.41 | 0.35 |
| `notnan plain` | single column | 1.19 | 0.83 | 0.69 |
| `isinf plain` | single column | 1.09 | 0.40 | 0.37 |
| `notinf plain` | single column | 1.17 | 0.83 | 0.70 |
| `isposinf plain` | single column | 1.88 | 1.72 | 0.91 |
| `isneginf plain` | single column | 1.77 | 1.76 | 0.99 |
| `isfinite plain` | single column | 1.34 | 0.58 | 0.43 |
| `invalid plain` | single column | 1.97 | 1.83 | 0.93 |
| `nnull plain` | single column | 0.65 | 0.06 | 0.09 |
| `nnan plain` | single column | 0.35 | 0.32 | 0.92 |
| `nposinf plain` | single column | 1.10 | 0.32 | 0.29 |
| `nneginf plain` | single column | 1.38 | 0.34 | 0.24 |
| `fillnan plain` | single column | 3.01 | 1.33 | 0.44 |
| `fillinf plain` | single column | 2.59 | 1.30 | 0.50 |
| `fillposinf plain` | single column | 2.78 | 2.82 | 1.02 |
| `fillneginf plain` | single column | 2.32 | 2.75 | 1.18 |
| `fillinvalid plain` | single column | 2.30 | 4.09 | 1.77 |
| `dropnan plain` | single column | 2.95 | 1.69 | 0.57 |
| `dropinf plain` | single column | 2.99 | 1.67 | 0.56 |
| `dropposinf plain` | single column | 3.72 | 3.03 | 0.82 |
| `dropneginf plain` | single column | 3.42 | 3.02 | 0.88 |
| `dropinvalid plain` | single column | 5.71 | 4.04 | 0.71 |
| `ffill plain` | single column | 1.68 | 1.13 | 0.67 |
| `ffill limit` | single column | 1.60 | 1.14 | 0.71 |
| `bfill plain` | single column | 1.68 | 1.30 | 0.78 |
| `bfill limit` | single column | 1.68 | 1.16 | 0.69 |
| `interp plain` | single column | 29.38 | 4.51 | 0.15 |
| `interp limit` | single column | 41.16 | 4.58 | 0.11 |
| `ffill run` | single column | 1.57 | 1.19 | 0.76 |
| `ffill run_limit` | single column | 1.51 | 1.10 | 0.73 |
| `bfill run` | single column | 1.62 | 1.14 | 0.71 |
| `bfill run_limit` | single column | 2.19 | 1.07 | 0.49 |
| `interp run` | single column | 24.37 | 4.86 | 0.20 |
| `interp run_limit` | single column | 36.30 | 3.84 | 0.11 |
| `replace number` | single column | 2.44 | 1.09 | 0.45 |
| `put shelf` | single column | 1.70 | 0.70 | 0.41 |
| `put scalar` | single column | 1.39 | 0.39 | 0.28 |
| `put null` | single column | 1.66 | 0.56 | 0.34 |
| `duplicated first` | single column | 6.61 | 2.63 | 0.40 |
| `duplicated last` | single column | 6.90 | 2.66 | 0.39 |
| `repeated plain` | single column | 5.37 | 2.14 | 0.40 |
| `distinct plain` | single column | 5.58 | 1.53 | 0.27 |
| `freq plain` | single column | 5.09 | 1.90 | 0.37 |
| `take plain` | single column | 0.33 | 0.13 | 0.39 |
| `head plain` | single column | 0.01 | 0.00 | 0.06 |
| `tail plain` | single column | 0.01 | 0.00 | 0.21 |
| `slice plain` | single column | 0.01 | 0.00 | 0.05 |
| `view plain` | single column | 0.01 | 0.00 | 0.05 |
| `top plain` | single column | 9.77 | 5.24 | 0.54 |
| `bottom plain` | single column | 8.95 | 4.97 | 0.56 |
| `isnull plain` | table | 2.56 | 0.90 | 0.35 |
| `notnull plain` | table | 3.19 | 0.01 | 0.00 |
| `isnan plain` | table | 2.85 | 0.78 | 0.27 |
| `notnan plain` | table | 3.91 | 1.60 | 0.41 |
| `isinf plain` | table | 1.93 | 0.81 | 0.42 |
| `notinf plain` | table | 4.00 | 1.61 | 0.40 |
| `isposinf plain` | table | 6.95 | 3.56 | 0.51 |
| `isneginf plain` | table | 10.18 | 3.68 | 0.36 |
| `invalid plain` | table | 4.87 | 3.77 | 0.77 |
| `fillnan plain` | table | 3.61 | 2.82 | 0.78 |
| `fillinf plain` | table | 2.61 | 3.15 | 1.21 |
| `fillposinf plain` | table | 4.75 | 5.79 | 1.22 |
| `fillneginf plain` | table | 4.32 | 5.63 | 1.30 |
| `fillinvalid plain` | table | 4.35 | 6.55 | 1.51 |
| `fillnull features` | table | 3.43 | 1.22 | 0.35 |
| `dropnan any` | table | 4.61 | 3.44 | 0.75 |
| `dropnan all` | table | 5.76 | 3.61 | 0.63 |
| `dropinf any` | table | 4.95 | 3.57 | 0.72 |
| `dropposinf any` | table | 7.81 | 6.33 | 0.81 |
| `dropneginf any` | table | 8.14 | 6.25 | 0.77 |
| `dropinvalid any` | table | 6.58 | 8.69 | 1.32 |
| `dropnull all` | table | 1.18 | 0.81 | 0.69 |
| `dropnull threshold` | table | 59.73 | 2.49 | 0.04 |
| `dropnull subset` | table | 9.37 | 2.49 | 0.27 |
| `ffill plain` | table | 5.08 | 1.58 | 0.31 |
| `ffill limit` | table | 4.07 | 1.53 | 0.38 |
| `bfill plain` | table | 4.01 | 1.54 | 0.39 |
| `bfill limit` | table | 3.99 | 1.53 | 0.38 |
| `interp plain` | table | 25.34 | 7.79 | 0.31 |
| `interp limit` | table | 31.28 | 7.69 | 0.25 |
| `replace number` | table | 2.67 | 1.06 | 0.40 |
| `mask plain` | table | 5.13 | 3.02 | 0.59 |
| `put shelf` | table | 12.37 | 6.55 | 0.53 |
| `put scalar` | table | 3.73 | 5.91 | 1.58 |
| `drop_duplicates first` | table | 4.83 | 3.32 | 0.69 |
| `drop_duplicates last` | table | 4.57 | 3.35 | 0.73 |
| `duplicated first` | table | 5.72 | 2.39 | 0.42 |
| `duplicated last` | table | 5.45 | 2.38 | 0.44 |
| `repeated plain` | table | 6.51 | 2.41 | 0.37 |
| `freq plain` | table | 12.73 | 3.37 | 0.27 |
| `take plain` | table | 0.66 | 0.54 | 0.82 |
| `head plain` | table | 0.03 | 0.00 | 0.11 |
| `tail plain` | table | 0.02 | 0.00 | 0.12 |
| `slice plain` | table | 0.02 | 0.00 | 0.09 |
| `view plain` | table | 0.02 | 0.01 | 0.24 |
| `top plain` | table | 14.66 | 5.23 | 0.36 |
| `bottom plain` | table | 18.01 | 5.02 | 0.28 |

## Group-by

Every key has 1,000 rows. The key `k` has 1,000 values, `j` has 3, and `kn` is `k` with the missing cells of `a`. The column `mu` has one value that
is the most common in every key, so `mode` has one answer. In `r3` two values tie exactly in every key, so `mode_ties` returns two rows per key. The group
tables are compared after sorting both sides on the key columns, because the two libraries order the groups differently (`transform` and `filter` keep the
order of the rows and are compared as they are). `filter` keeps two groups of every three. The Shelf calls group one value column by a key Shelf.

32 of the 32 calls in this family agree. Table 14 gives the accuracy of each call and Table 15 its time.

**Table 14. Accuracy: group-by, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `count plain` | table | 1000 | 0 | 0 | agree |
| `ndistinct plain` | table | 1000 | 0 | 0 | agree |
| `sum plain` | table | 1000 | 2.2e-11 | 4.7e-16 | agree |
| `mean plain` | table | 1000 | 2.1e-14 | 4.5e-16 | agree |
| `median plain` | table | 1000 | 0 | 0 | agree |
| `min plain` | table | 1000 | 0 | 0 | agree |
| `max plain` | table | 1000 | 0 | 0 | agree |
| `std plain` | table | 1000 | 9.9e-14 | 1.8e-15 | agree |
| `var plain` | table | 1000 | 1.6e-11 | 3.4e-15 | agree |
| `mode plain` | table | 1000 | 0 | 0 | agree |
| `mode_ties plain` | table | 2000 | 0 | 0 | agree |
| `sum two_keys` | table | 3000 | 5.5e-12 | 5.6e-16 | agree |
| `mean sorted` | table | 1000 | 2.1e-14 | 4.5e-16 | agree |
| `sum keepnull` | table | 1001 | 2.2e-11 | 4.7e-16 | agree |
| `sum dropnull` | table | 1000 | 2.2e-11 | 4.7e-16 | agree |
| `agg specs` | table | 1000 | 2.2e-11 | 4.7e-16 | agree |
| `transform specs` | table | 1000000 | 2.1e-14 | 4.5e-16 | agree |
| `filter groups` | table | 666000 | 0 | 0 | agree |
| `count plain` | single column | 1000 | 0 | 0 | agree |
| `ndistinct plain` | single column | 1000 | 0 | 0 | agree |
| `sum plain` | single column | 1000 | 2.2e-11 | 4.7e-16 | agree |
| `mean plain` | single column | 1000 | 2.1e-14 | 4.5e-16 | agree |
| `median plain` | single column | 1000 | 0 | 0 | agree |
| `min plain` | single column | 1000 | 0 | 0 | agree |
| `max plain` | single column | 1000 | 0 | 0 | agree |
| `std plain` | single column | 1000 | 9.9e-14 | 1.3e-15 | agree |
| `var plain` | single column | 1000 | 1.6e-11 | 2.8e-15 | agree |
| `mode plain` | single column | 1000 | 0 | 0 | agree |
| `agg specs` | single column | 1000 | 2.7e-12 | 4.6e-16 | agree |
| `transform op` | single column | 1000000 | 2.7e-15 | 4.4e-16 | agree |
| `transform specs` | single column | 1000000 | 2.7e-12 | 4.6e-16 | agree |
| `filter groups` | single column | 666000 | 0 | 0 | agree |

**Table 15. Performance: group-by, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `count plain` | table | 12.06 | 5.99 | 0.50 |
| `ndistinct plain` | table | 120.01 | 111.78 | 0.93 |
| `sum plain` | table | 12.92 | 4.42 | 0.34 |
| `mean plain` | table | 12.11 | 4.33 | 0.36 |
| `median plain` | table | 32.22 | 28.13 | 0.87 |
| `min plain` | table | 11.01 | 4.86 | 0.44 |
| `max plain` | table | 10.99 | 5.20 | 0.47 |
| `std plain` | table | 11.11 | 5.53 | 0.50 |
| `var plain` | table | 10.89 | 5.68 | 0.52 |
| `mode plain` | table | 61.51 | 23.02 | 0.37 |
| `mode_ties plain` | table | 31.55 | 8.65 | 0.27 |
| `sum two_keys` | table | 32.96 | 18.61 | 0.56 |
| `mean sorted` | table | 11.81 | 4.83 | 0.41 |
| `sum keepnull` | table | 20.81 | 8.38 | 0.40 |
| `sum dropnull` | table | 22.11 | 10.49 | 0.47 |
| `agg specs` | table | 15.10 | 6.23 | 0.41 |
| `transform specs` | table | 26.19 | 6.93 | 0.26 |
| `filter groups` | table | 26.14 | 7.49 | 0.29 |
| `count plain` | single column | 8.01 | 6.13 | 0.77 |
| `ndistinct plain` | single column | 61.91 | 99.61 | 1.61 |
| `sum plain` | single column | 9.53 | 3.52 | 0.37 |
| `mean plain` | single column | 10.48 | 3.39 | 0.32 |
| `median plain` | single column | 21.83 | 25.34 | 1.16 |
| `min plain` | single column | 10.53 | 3.62 | 0.34 |
| `max plain` | single column | 11.14 | 3.66 | 0.33 |
| `std plain` | single column | 14.55 | 3.79 | 0.26 |
| `var plain` | single column | 10.84 | 3.83 | 0.35 |
| `mode plain` | single column | 62.05 | 23.37 | 0.38 |
| `agg specs` | single column | 11.72 | 3.86 | 0.33 |
| `transform op` | single column | 10.68 | 4.26 | 0.40 |
| `transform specs` | single column | 21.60 | 5.48 | 0.25 |
| `filter groups` | single column | 13.97 | 6.49 | 0.46 |

## Sorting

The sorting calls run on the columns `a` (a missing cell in one row of 31), `b` (all different) and `k` (1,000 values, so many rows tie), on `k` with `b` as two
keys, and on 200,000 text values (5,000 distinct, so they tie). Both sides use a stable sort, so rows that tie keep their order and the whole result is
compared row by row: the sorted columns, or for `order` the position of every row. `nulls_first` and `nulls_last` place the missing cells of `a`; pandas
answers with its own `na_position`. `head` and `tail` take 1,000 rows of the sorted table. The text results are compared through a checksum of each string.

35 of the 35 calls in this family agree. Table 16 gives the accuracy of each call and Table 17 its time.

**Table 16. Accuracy: sorting, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `arrange plain` | single column | 1000000 | 0 | 0 | agree |
| `arrange descending` | single column | 1000000 | 0 | 0 | agree |
| `arrange ties` | single column | 1000000 | 0 | 0 | agree |
| `arrange ties_descending` | single column | 1000000 | 0 | 0 | agree |
| `arrange nulls_last` | single column | 1000000 | 0 | 0 | agree |
| `arrange nulls_first` | single column | 1000000 | 0 | 0 | agree |
| `arrange descending_nulls_last` | single column | 1000000 | 0 | 0 | agree |
| `arrange descending_nulls_first` | single column | 1000000 | 0 | 0 | agree |
| `arrange text` | single column | 200000 | 0 | 0 | agree |
| `arrange text_descending` | single column | 200000 | 0 | 0 | agree |
| `order plain` | single column | 1000000 | 0 | 0 | agree |
| `order ties` | single column | 1000000 | 0 | 0 | agree |
| `order nulls_first` | single column | 1000000 | 0 | 0 | agree |
| `order two_keys` | single column | 1000000 | 0 | 0 | agree |
| `sort plain` | table | 1000000 | 0 | 0 | agree |
| `sort descending` | table | 1000000 | 0 | 0 | agree |
| `sort ties` | table | 1000000 | 0 | 0 | agree |
| `sort ties_descending` | table | 1000000 | 0 | 0 | agree |
| `sort nulls_last` | table | 1000000 | 0 | 0 | agree |
| `sort ascending` | table | 1000000 | 0 | 0 | agree |
| `sort nulls_first` | table | 1000000 | 0 | 0 | agree |
| `sort descending_nulls_first` | table | 1000000 | 0 | 0 | agree |
| `sort two_keys` | table | 1000000 | 0 | 0 | agree |
| `sort two_keys_descending` | table | 1000000 | 0 | 0 | agree |
| `sort then` | table | 1000000 | 0 | 0 | agree |
| `sort then_descending` | table | 1000000 | 0 | 0 | agree |
| `sort head` | table | 1000 | 0 | 0 | agree |
| `sort tail` | table | 1000 | 0 | 0 | agree |
| `sort two_keys_head` | table | 1000 | 0 | 0 | agree |
| `arrange frame` | table | 1000000 | 0 | 0 | agree |
| `arrange frame_two` | table | 1000000 | 0 | 0 | agree |
| `arrange frame_specs` | table | 1000000 | 0 | 0 | agree |
| `arrange frame_nulls_first` | table | 1000000 | 0 | 0 | agree |
| `sort text` | table | 200000 | 0 | 0 | agree |
| `sort text_descending` | table | 200000 | 0 | 0 | agree |

**Table 17. Performance: sorting, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `arrange plain` | single column | 94.57 | 29.64 | 0.31 |
| `arrange descending` | single column | 97.84 | 27.57 | 0.28 |
| `arrange ties` | single column | 174.08 | 110.40 | 0.63 |
| `arrange ties_descending` | single column | 175.22 | 110.17 | 0.63 |
| `arrange nulls_last` | single column | 78.16 | 38.53 | 0.49 |
| `arrange nulls_first` | single column | 79.88 | 41.79 | 0.52 |
| `arrange descending_nulls_last` | single column | 83.19 | 40.92 | 0.49 |
| `arrange descending_nulls_first` | single column | 80.76 | 39.81 | 0.49 |
| `arrange text` | single column | 139.18 | 58.58 | 0.42 |
| `arrange text_descending` | single column | 144.35 | 63.06 | 0.44 |
| `order plain` | single column | 109.87 | 32.79 | 0.30 |
| `order ties` | single column | 220.72 | 96.66 | 0.44 |
| `order nulls_first` | single column | 88.14 | 44.17 | 0.50 |
| `order two_keys` | single column | 314.26 | 106.51 | 0.34 |
| `sort plain` | table | 104.15 | 36.88 | 0.35 |
| `sort descending` | table | 102.54 | 37.00 | 0.36 |
| `sort ties` | table | 211.10 | 106.71 | 0.51 |
| `sort ties_descending` | table | 177.65 | 89.56 | 0.50 |
| `sort nulls_last` | table | 84.93 | 47.66 | 0.56 |
| `sort ascending` | table | 106.83 | 34.97 | 0.33 |
| `sort nulls_first` | table | 83.10 | 46.17 | 0.56 |
| `sort descending_nulls_first` | table | 87.15 | 47.62 | 0.55 |
| `sort two_keys` | table | 309.95 | 117.16 | 0.38 |
| `sort two_keys_descending` | table | 314.79 | 113.53 | 0.36 |
| `sort then` | table | 301.03 | 107.91 | 0.36 |
| `sort then_descending` | table | 311.31 | 126.37 | 0.41 |
| `sort head` | table | 99.95 | 17.64 | 0.18 |
| `sort tail` | table | 102.62 | 18.18 | 0.18 |
| `sort two_keys_head` | table | 306.93 | 19.06 | 0.06 |
| `arrange frame` | table | 101.83 | 35.24 | 0.35 |
| `arrange frame_two` | table | 313.28 | 113.41 | 0.36 |
| `arrange frame_specs` | table | 320.45 | 118.96 | 0.37 |
| `arrange frame_nulls_first` | table | 81.52 | 41.17 | 0.51 |
| `sort text` | table | 112.68 | 65.66 | 0.58 |
| `sort text_descending` | table | 121.70 | 70.85 | 0.58 |


## Differences found and fixed

The comparison found three real differences in PlussMic, and all are fixed with a test.

Missing timestamps. `tl().isnat()` showed a missing timestamp in the validity mask as missing, though the reference says its answer is never missing and
`isnat` is the call that asks whether a row is missing. It now reads true for such a row, as it does for a row that holds NaT.

Distinct values. `ndistinct`, `distinct`, `duplicated`, `repeated`, the distinct count of a table, `equals` and the group modes identified a
floating-point value by its text with 12 significant digits, so two doubles that differ only after the twelfth digit counted as one value.
On the 967,742 valid values of `a`, `ndistinct` was one lower than the pandas count. These calls now identify a value by the shortest text
that reads back as the same double (and treat -0 and 0 as one value), and a test checks values one step apart, and the two zeros.

Adjusted exponential mean. PlussMic computed it from
weights that grow like one over (1 minus alpha) to the power of the row number. With alpha 0.1 those weights pass the largest
double after about 6,700 rows, so every later value came out infinite and then missing, while pandas returned numbers. PlussMic now
adds the weights up in blocks short enough to stay inside the double range and carries the running sums from one block to the next,
for the mean and for the variance and standard deviation that use the same weights. A test over 30,000 values checks the mean
against the running recursion. The rows in this report are from the run after that change.

## Speed fixes

A first run showed calls that were many times slower than pandas. Each was traced to its cause and fixed in the library, with a test; the
rows in this report are from the run after the fixes. Table 18 lists the ratio (PlussMic time over pandas time) before and after.

**Table 18. Performance: calls that were slower than pandas, before and after the fixes**
| Family | Group | Call | Ratio before | Ratio after | PlussMic ms before | PlussMic ms after |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| core | frame | `filter` | 127.1 | 0.45 | 848.00 | 2.65 |
| core | series | `shift` | 15.3 | 0.25 | 13.00 | 0.26 |
| core | frame | `shift` | 16.7 | 0.27 | 36.00 | 0.46 |
| core | series | `quantile` | 20.8 | 0.88 | 190.60 | 6.74 |
| core | frame | `sum` | 12.2 | 0.14 | 31.30 | 0.44 |
| core | frame | `drop_duplicates` | 14.1 | 0.70 | 68.60 | 3.55 |
| reductions | series | `any__mixed` | 814.8 | 0.33 | 2.20 | 0.00 |
| reductions | series | `all__mixed` | 758.6 | 0.34 | 2.20 | 0.00 |
| reductions | series | `any__false` | 141.9 | 1.54 | 2.20 | 0.02 |
| reductions | series | `all__true` | 119.6 | 1.39 | 2.20 | 0.02 |
| reductions | frame | `sum__keepnull` | 29.3 | 0.80 | 17.30 | 0.41 |
| reductions | frame | `mean__keepnull` | 33.3 | 0.86 | 17.30 | 0.43 |
| reductions | series | `percentiles__five` | 18.1 | 1.10 | 175.50 | 9.67 |
| reductions | frame | `percentiles__five` | 17.2 | 1.03 | 349.00 | 21.18 |
| missing | frame | `mask__plain` | 83.1 | 0.59 | 524.90 | 3.02 |
| missing | frame | `put__scalar` | 123.3 | 1.58 | 543.90 | 5.91 |
| missing | frame | `put__shelf` | 41.3 | 0.53 | 544.00 | 6.55 |
| missing | frame | `dropinvalid__any` | 71.2 | 1.32 | 566.40 | 8.69 |
| missing | frame | `slice__plain` | 588.5 | 0.09 | 15.30 | 0.00 |
| missing | series | `nnull__plain` | 10.6 | 0.09 | 5.40 | 0.06 |
| core | series | `diff` | 17.3 | 0.69 | 15.62 | 1.12 |
| reductions | series | `csmax__plain` | 18.7 | 1.54 | 16.21 | 1.42 |
| reductions | series | `csmin__plain` | 18.6 | 1.70 | 15.66 | 1.44 |
| core | series | `nunique` | 7.4 | 0.41 | 26.57 | 1.46 |
| core | series | `max` | 5.4 | 0.57 | 10.26 | 1.10 |
| core | series | `min` | 5.2 | 0.54 | 10.22 | 1.11 |
| core | series | `median` | 4.7 | 0.67 | 30.01 | 4.34 |
| missing | frame | `dropnull__all` | 12.8 | 0.69 | 18.26 | 0.81 |
| missing | series | `distinct__plain` | 5.7 | 0.27 | 30.84 | 1.53 |
| missing | series | `freq__plain` | 6.8 | 0.37 | 31.20 | 1.90 |
| text | series | `lower__plain` | 4.8 | 0.18 | 56.81 | 2.37 |
| text | series | `upper__plain` | 3.4 | 0.15 | 56.93 | 2.56 |
| text | series | `casefold__plain` | 4.8 | 0.22 | 57.49 | 2.76 |
| text | series | `chars__tail` | 4.8 | 0.13 | 87.61 | 2.39 |
| text | series | `chars__window` | 4.5 | 0.13 | 88.73 | 2.61 |
| text | series | `count__literal` | 5.1 | 1.13 | 203.68 | 45.48 |
| text | series | `matches__search` | 5.4 | 0.99 | 190.22 | 35.52 |
| missing | series | `top__plain` | 4.1 | 0.54 | 30.03 | 5.24 |
| missing | series | `bottom__plain` | 4.4 | 0.56 | 29.84 | 4.97 |
| missing | frame | `isnan__plain` | 5.3 | 0.27 | 6.78 | 0.78 |
| reductions | series | `corr__kendall` | 14.2 | 0.93 | 20.64 | 0.77 |
| group | frame | `sum__keepnull` | 7.2 | 0.40 | 103.28 | 8.38 |
| group | series | `transform__op` | 4.2 | 0.40 | 39.63 | 4.26 |
| group | frame | `transform__specs` | 4.0 | 0.26 | 75.44 | 6.93 |
| missing | series | `ffill__plain` | 3.2 | 0.67 | 4.02 | 1.13 |
| missing | series | `bfill__plain` | 4.6 | 0.78 | 3.90 | 1.30 |
| reductions | frame | `all__true` | 7.0 | 0.50 | 8.80 | 0.72 |
| reductions | frame | `any__mixed` | 6.3 | 0.03 | 7.46 | 0.03 |
| reductions | frame | `describe__plain` | 5.2 | 0.22 | 174.91 | 10.44 |
| reductions | series | `describe__plain` | 4.2 | 0.44 | 87.64 | 9.32 |
| elementwise | series | `pow__scalar` | 5.2 | 0.82 | 12.65 | 1.79 |
| elementwise | frame | `pow__scalar` | 6.8 | 1.09 | 22.57 | 3.62 |
| missing | frame | `top__plain` | 5.7 | 0.36 | 65.80 | 5.23 |
| missing | frame | `bottom__plain` | 6.1 | 0.28 | 66.31 | 5.02 |
| core | series | `dropna` | 3.3 | 0.45 | 8.90 | 1.46 |
| core | series | `ewm_mean` | 5.2 | 0.30 | 34.77 | 2.43 |
| core | frame | `corr` | 3.3 | 0.34 | 24.68 | 2.64 |
| core | frame | `merge` | 2.7 | 1.75 | 71.76 | 51.47 |
| calendar | series | `isnat__plain` | 2.5 | 1.24 | 0.66 | 0.77 |
| missing | series | `dropnan__plain` | 2.7 | 0.57 | 7.10 | 1.69 |
| missing | series | `dropinf__plain` | 2.6 | 0.56 | 7.02 | 1.67 |
| missing | series | `dropposinf__plain` | 2.9 | 0.82 | 8.58 | 3.03 |
| missing | series | `dropneginf__plain` | 3.0 | 0.88 | 8.26 | 3.02 |
| missing | frame | `take__plain` | 4.0 | 0.82 | 1.71 | 0.54 |
| reductions | series | `count__values` | 6.1 | 0.09 | 2.40 | 0.06 |
| reductions | frame | `count__cases` | 3.8 | 0.06 | 4.21 | 0.06 |
| reductions | frame | `csmax__cases` | 4.4 | 0.43 | 19.52 | 2.07 |
| reductions | frame | `csmin__cases` | 4.4 | 0.46 | 19.58 | 2.25 |
| reductions | frame | `corr_with__pearson` | 3.2 | 0.10 | 137.68 | 5.29 |
| reductions | frame | `covar__ddof1` | 4.9 | 0.26 | 39.66 | 2.39 |
| reductions | frame | `covar__complete` | 5.9 | 0.55 | 39.62 | 4.15 |
| core | series | `filter` | 1.5 | 0.70 | 2.93 | 1.54 |
| core | series | `rolling_mean` | 2.0 | 0.63 | 21.53 | 6.87 |
| reductions | series | `matmul__plain` | 7.5 | 0.94 | 1.32 | 0.15 |
| reductions | series | `mode__tied` | 3.2 | 0.83 | 13.63 | 4.46 |
| reductions | series | `mode__single` | 1.7 | 0.75 | 8.23 | 3.84 |
| reductions | series | `rank__lowest` | 1.6 | 0.58 | 182.08 | 78.36 |
| reductions | series | `rank__nulls_bottom` | 1.5 | 0.86 | 115.78 | 71.73 |
| reductions | frame | `mode__single` | 1.5 | 0.51 | 17.86 | 8.51 |
| reductions | frame | `rank__lowest` | 2.3 | 0.96 | 318.09 | 155.06 |
| reductions | frame | `rank__dense` | 2.0 | 0.98 | 277.12 | 154.61 |
| missing | series | `nposinf__plain` | 1.7 | 0.29 | 1.75 | 0.32 |
| missing | series | `nneginf__plain` | 1.8 | 0.24 | 1.68 | 0.34 |
| missing | series | `fillinvalid__plain` | 1.9 | 1.77 | 3.76 | 4.09 |
| missing | series | `dropinvalid__plain` | 1.7 | 0.71 | 8.31 | 4.04 |
| missing | frame | `fillposinf__plain` | 1.7 | 1.22 | 4.99 | 5.79 |
| missing | frame | `dropneginf__any` | 1.7 | 0.77 | 8.96 | 6.25 |
| group | series | `transform__specs` | 2.2 | 0.25 | 44.83 | 5.48 |

The causes were these.

Counting the true cells of a Bool column (`any`, `all`, `count`, `nnull` and the other counts of flags) first copied the whole column into a bit
vector and then counted it. The count now reads the cells where they are, and `any` and `all` stop at the first cell that decides the answer.

The per-feature reductions of a table (`sum`, `mean`, `min`, `max`, `std`, `var`, `prod`) packed every feature into one 2-D matrix and a second matrix of
flags, then reduced along the strided axis. Each feature is now reduced as it is, and a feature without missing cells is not masked at all.

Alignment of a row mask to the cases of a table compared the case labels as text, one row at a time, for every `filter`, `mask` and `put` that was
given a Shelf. Labels that are numbers are now compared as numbers in one pass (this was 450 of the 461 milliseconds of a table `filter`). A table
`filter` also found the positions of the true cells once for each feature; they are now found once.

`DataFrame::slice` gathered the rows through an index vector; it now copies one block per feature. `Shelf::shift` built an index vector and a
bit vector of the same length; it now moves one block and adds a block of missing cells. `percentiles` ordered the values once for every point; it
now orders them once. `put` and `mask` read the flags cell by cell; they now combine them as columns, and skip the validity work when no cell is missing.

Grouping was the slowest family. The groups were found through a hash map of lists keyed by a text hash of every row; the sizes of the groups were counted again for
every reduction; and each reduction first selected the ids and values of the rows kept. The groups of an integer or Bool key are now found in a flat table keyed by
the value itself, read at the key's own width. A run of rows that repeats its keys is cut into pieces that find their groups side by side
(`pluss::tils::parfor`) and are merged in row order, so groups keep the order of their first appearance. The sizes come from the factorization, the
rows of each group are ordered by a counting sort that the pieces share, and `sum`, `mean`, `min`, `max`, `std` and `var` read the group of each row and skip a
missing cell in place, each piece filling a partial result that is merged at the end. The aggregations of one call run side by side when
`pluss::mic::fan_out_worth` says they pay.

A second pass went through the calls that were still more than twice as slow as pandas. Counting distinct values, duplicates and frequencies keyed every cell
by its printed text; they now key it by its value (floats by bit pattern with every NaN as one, integers, Bool, instants, text by its bytes, a missing cell as a
group of its own), through the same flat table the group-by uses, and a table of several features refines one code per feature. This also separates a missing
cell from the text "NULL". `min`, `max` and `median` of a column with missing cells read the observed cells in place instead of selecting them first
(`nth_element` for the median); the per-feature reductions of a table do the same and run the features side by side. The NaN and infinity tests of a table
work one column at a time instead of packing a matrix, and `filter` returns the table unchanged when every case is kept. `top` and `bottom` select the n
rows instead of ordering the whole column, `csmin` and `csmax` find the extreme in one pass, and `ts().diff` subtracts in one pass over a column of doubles.
The text operations that map each cell on its own (`lower`, `upper`, `casefold`, `strip`, regex tests, counts, matches, `chars`) run in runs of rows side by side;
`lower`, `upper` and `casefold` skip the Unicode tables for a cell of plain ASCII, `count` searches the cell where it is, and `chars` cuts each cell by byte
positions instead of building a token for every character.

A third pass took the calls that were still more than twice as slow. The groups of a single key with missing cells that are kept were found by the general row
comparison; the rows with a key are now grouped as a plain key and the missing cells join one group put where their first row falls. `ndistinct` per group
codes each value once and counts each (group, value) pair in a flat table instead of a hash set. A table `transform` runs its columns side by side and reads the
group of each row straight when no value is missing. Kendall's tau compared every pair of cells; it now orders the cells and counts the inversions, so the number
of steps grows as n log n instead of n squared. `percentiles` and `describe` find the order statistics the points need by selection instead of ordering the
whole column, `top` and `bottom` of a table do the same on the key column, `ffill` and `bfill` of a column move the bytes of a cell where they are, `any` and `all`
of a table of flags scan each feature until a cell decides the answer, and a floating column raised to a scalar uses the scalar kernel.

A fourth pass took the 30 calls that were still more than twice as slow. Dropping NaN, infinite or missing cells read the flags where they are and gathered the
kept cells directly (`take` copies cell bytes by position, with the validity mask the same way) instead of copying the flags into a list of booleans first;
`count` of a column or a table counts the observed cells where their flags are, without copying the observed cells; `csmin` and `csmax` down the cases of a
table scan each numeric feature once for the row of its extreme; the covariance of a table and the correlation of two columns read each pair of cells in two
passes where they are (the pairs of a table side by side) instead of packing a matrix and multiplying it; and an adjusted exponentially weighted mean is one
pass of the recursion over the cells instead of building powers of the decay for every position.

A fifth pass took the 14 calls that were still more than twice as slow. The dot product of two columns is summed in blocks with four running totals, the
blocks side by side; a grouped `transform` broadcasts the group values (and their validity) with one `take` of cell bytes instead of a loop over rows;
`mode` finds each distinct value once in a flat table of the bits of the value and orders only the distinct values; `rank` sorts (value, row) pairs
instead of a stable sort of row numbers behind a comparison through the values; a rolling sum or mean of a column builds the prefix sums in one pass; `dropnull`
over cases adds the validity flags of the features case by case; and `corr_with` of two tables no longer builds the text of a million case labels when the
two sets of labels hold the same numbers. The finishing steps shared by a Shelf and a DataFrame (covariance, Pearson correlation, the number of observed cells,
the row of an extreme cell) are written once, on the Shelf side, and the DataFrame calls them per feature. All 497 comparisons still agree.

One call is still more than twice as slow as pandas:

- The regex test `has`: the pattern is run by the standard regular-expression engine, once per cell, with the cells already split into runs of rows side by
  side. A faster result needs a different regular-expression engine, not a change in how the cells are visited.

## Reproduce

```bash
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family core --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family elementwise --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family reductions --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family text --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family calendar --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family missing --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family group --rows 1000000 --repeats 5
python3 PlussMic/benchmarks/pandas_parity/report.py
```

`run.py` writes the inputs, builds and runs `bench.cpp` with `pluss`, times the pandas calls, compares the results and adds them to
`results.json`; each `--family` replaces only its own rows. `report.py` turns that file into this page and into `PANDAS_PARITY_COVERAGE.md`. The raw
numbers of the run in this report are in [`pandas_parity/results.json`](../../PlussMic/benchmarks/pandas_parity/results.json).
