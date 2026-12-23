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

A pair of results counts as agreeing when every value has a relative difference of at most 1e-8 against the pandas value
(the difference divided by the larger of 1 and the pandas value's size), infinite values are infinite with the same sign, and the missing
values sit in the same places. Group and join results are lined up by key before they are compared, because the two libraries may list the keys in a different order.

## Coverage

Table 1 counts the public methods of `Shelf`, `DataFrame` and their accessors that this comparison covers. 268 of the
701 methods are compared and agree, 0 are compared and differ, 350 have a pandas counterpart and are
not compared yet, and 83 have no pandas counterpart (the full list, with the pandas call or the reason for each method, is in
[`PANDAS_PARITY_COVERAGE.md`](PANDAS_PARITY_COVERAGE.md)).

**Table 1. Accuracy: how many methods of each family are compared with pandas**

| Family | Methods | Compared, agree | Compared, differ | Not yet compared | No pandas equivalent |
| --- | --- | --- | --- | --- | --- |
| Shelf | 175 | 129 | 0 | 18 | 28 |
| DataFrame | 200 | 107 | 0 | 61 | 32 |
| Shelf text | 24 | 0 | 0 | 23 | 1 |
| DataFrame text | 24 | 0 | 0 | 23 | 1 |
| Shelf calendar | 32 | 0 | 0 | 32 | 0 |
| DataFrame calendar | 32 | 0 | 0 | 32 | 0 |
| Shelf time series | 28 | 3 | 0 | 20 | 5 |
| DataFrame time series | 33 | 0 | 0 | 27 | 6 |
| DataFrame resample | 11 | 0 | 0 | 11 | 0 |
| DataFrame window | 5 | 0 | 0 | 5 | 0 |
| Shelf group | 14 | 13 | 0 | 1 | 0 |
| DataFrame group | 16 | 15 | 0 | 0 | 1 |
| Shelf sort | 3 | 0 | 0 | 2 | 1 |
| DataFrame sort | 11 | 1 | 0 | 9 | 1 |
| Shelf labels | 24 | 0 | 0 | 23 | 1 |
| DataFrame labels | 32 | 0 | 0 | 32 | 0 |
| Shelf cast | 4 | 0 | 0 | 4 | 0 |
| DataFrame cast | 4 | 0 | 0 | 4 | 0 |
| DataFrame contingency | 11 | 0 | 0 | 9 | 2 |
| DataFrame column selection | 8 | 0 | 0 | 8 | 0 |
| DataFrame case selection | 7 | 0 | 0 | 6 | 1 |
| DataFrame SQL | 2 | 0 | 0 | 0 | 2 |
| DataFrame prepared SQL | 1 | 0 | 0 | 0 | 1 |
| **All** | **701** | **268** | **0** | **350** | **83** |

## Summary

Across 462 calls, 462 agree and 0 do not. The largest relative difference among calls that have values to compare is 2.2e-09 (`rolling_mean`).
PlussMic was faster in 340 calls, up to two times slower in 68, and more than two times slower in 54. The widest gap is
`fmt plain` on a table, at 334902.8 times the pandas time, so it is the first call to examine.
The slowest ten calls are `fmt plain` (334902.8 times), `corr kendall` (21.7 times), `matmul plain` (8.7 times), `all true` (6.7 times), `pow scalar` (6.5 times), `sum keepnull` (6.4 times), `bottom plain` (6.4 times), `quantile` (6.2 times), `covar complete` (6.0 times), `any mixed` (5.8 times).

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
| `corr` | single column | 1 | 1.2e-17 | 1.2e-17 | agree |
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
| `ewm_mean` | single column | 1000000 | 6.0e-13 | 5.0e-13 | agree |
| `sum` | table | 1 | 2.2e-08 | 1.2e-15 | agree |
| `mean` | table | 1 | 2.1e-14 | 1.2e-15 | agree |
| `std` | table | 1 | 4.3e-14 | 5.6e-16 | agree |
| `corr` | table | 2 | 5.9e-17 | 5.9e-17 | agree |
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
| `sum` | single column | 2.23 | 2.55 | 1.14 |
| `mean` | single column | 2.17 | 2.56 | 1.18 |
| `std` | single column | 6.94 | 3.13 | 0.45 |
| `var` | single column | 4.08 | 3.13 | 0.77 |
| `min` | single column | 1.87 | 1.09 | 0.58 |
| `max` | single column | 1.88 | 1.09 | 0.58 |
| `median` | single column | 6.44 | 4.16 | 0.65 |
| `nunique` | single column | 3.88 | 1.30 | 0.33 |
| `corr` | single column | 8.88 | 8.60 | 0.97 |
| `cumsum` | single column | 5.68 | 2.03 | 0.36 |
| `shift` | single column | 0.81 | 0.19 | 0.24 |
| `diff` | single column | 1.10 | 1.10 | 1.01 |
| `abs` | single column | 0.82 | 0.13 | 0.15 |
| `add` | single column | 1.09 | 0.37 | 0.34 |
| `mul_scalar` | single column | 0.93 | 0.13 | 0.14 |
| `clip` | single column | 4.93 | 0.78 | 0.16 |
| `fillna` | single column | 1.77 | 1.13 | 0.64 |
| `dropna` | single column | 3.01 | 8.27 | 2.74 |
| `filter` | single column | 2.37 | 2.90 | 1.22 |
| `sort` | single column | 81.19 | 43.36 | 0.53 |
| `rank` | single column | 80.79 | 110.93 | 1.37 |
| `quantile` | single column | 7.73 | 48.07 | 6.22 |
| `rolling_mean` | single column | 11.32 | 21.53 | 1.90 |
| `ewm_mean` | single column | 7.36 | 36.04 | 4.90 |
| `sum` | table | 2.37 | 1.01 | 0.43 |
| `mean` | table | 5.51 | 0.99 | 0.18 |
| `std` | table | 9.53 | 2.24 | 0.24 |
| `corr` | table | 7.51 | 25.30 | 3.37 |
| `group_sum` | table | 12.03 | 4.43 | 0.37 |
| `group_mean` | table | 9.76 | 4.48 | 0.46 |
| `group_count` | table | 9.52 | 6.07 | 0.64 |
| `sort` | table | 97.39 | 75.88 | 0.78 |
| `filter` | table | 6.23 | 4.33 | 0.70 |
| `merge` | table | 35.54 | 72.73 | 2.05 |
| `dropna` | table | 11.52 | 7.79 | 0.68 |
| `fillna` | table | 6.12 | 2.43 | 0.40 |
| `cumsum` | table | 12.54 | 4.33 | 0.35 |
| `shift` | table | 1.63 | 0.46 | 0.28 |
| `rank` | table | 177.81 | 240.82 | 1.35 |
| `drop_duplicates` | table | 4.38 | 3.28 | 0.75 |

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
| `add scalar` | single column | 0.84 | 0.14 | 0.16 |
| `add scalar` | table | 0.61 | 0.33 | 0.54 |
| `sub scalar` | single column | 0.87 | 0.15 | 0.17 |
| `sub scalar` | table | 0.64 | 0.33 | 0.51 |
| `mul scalar` | single column | 0.85 | 0.16 | 0.18 |
| `mul scalar` | table | 0.58 | 0.32 | 0.55 |
| `div scalar` | single column | 0.83 | 0.14 | 0.17 |
| `div scalar` | table | 0.58 | 0.36 | 0.63 |
| `truediv scalar` | single column | 0.84 | 0.15 | 0.18 |
| `truediv scalar` | table | 0.58 | 0.32 | 0.55 |
| `floordiv scalar` | single column | 11.73 | 0.71 | 0.06 |
| `floordiv scalar` | table | 21.22 | 1.40 | 0.07 |
| `mod scalar` | single column | 11.67 | 1.95 | 0.17 |
| `mod scalar` | table | 21.16 | 3.73 | 0.18 |
| `pow scalar` | single column | 2.31 | 11.16 | 4.83 |
| `pow scalar` | table | 3.47 | 22.67 | 6.53 |
| `radd scalar` | single column | 0.84 | 0.45 | 0.54 |
| `radd scalar` | table | 0.58 | 0.92 | 1.60 |
| `rsub scalar` | single column | 0.85 | 0.45 | 0.53 |
| `rsub scalar` | table | 0.59 | 1.01 | 1.71 |
| `rmul scalar` | single column | 0.85 | 0.45 | 0.53 |
| `rmul scalar` | table | 0.58 | 0.99 | 1.72 |
| `rdiv scalar` | single column | 0.84 | 0.45 | 0.54 |
| `rdiv scalar` | table | 0.57 | 0.86 | 1.51 |
| `rtruediv scalar` | single column | 0.85 | 0.45 | 0.53 |
| `rtruediv scalar` | table | 0.58 | 0.87 | 1.50 |
| `rfloordiv scalar` | single column | 7.93 | 0.84 | 0.11 |
| `rfloordiv scalar` | table | 14.86 | 1.67 | 0.11 |
| `rmod scalar` | single column | 4.35 | 0.74 | 0.17 |
| `rmod scalar` | table | 7.39 | 1.54 | 0.21 |
| `rpow scalar` | single column | 8.47 | 11.19 | 1.32 |
| `rpow scalar` | table | 15.95 | 22.23 | 1.39 |
| `add shelf` | single column | 0.93 | 0.34 | 0.37 |
| `sub shelf` | single column | 0.93 | 0.36 | 0.39 |
| `mul shelf` | single column | 0.94 | 0.35 | 0.37 |
| `div shelf` | single column | 1.20 | 0.36 | 0.30 |
| `truediv shelf` | single column | 3.38 | 0.35 | 0.10 |
| `floordiv shelf` | single column | 10.50 | 0.58 | 0.05 |
| `mod shelf` | single column | 10.60 | 1.54 | 0.15 |
| `pow shelf` | single column | 11.90 | 11.18 | 0.94 |
| `add frame` | table | 0.62 | 0.96 | 1.56 |
| `sub frame` | table | 0.80 | 0.96 | 1.19 |
| `mul frame` | table | 0.69 | 0.97 | 1.40 |
| `div frame` | table | 0.92 | 0.94 | 1.02 |
| `eq scalar` | single column | 1.25 | 0.42 | 0.34 |
| `eq scalar` | table | 3.01 | 0.87 | 0.29 |
| `ne scalar` | single column | 1.65 | 0.43 | 0.26 |
| `ne scalar` | table | 2.96 | 0.84 | 0.28 |
| `lt scalar` | single column | 1.25 | 0.41 | 0.33 |
| `lt scalar` | table | 2.96 | 0.85 | 0.29 |
| `le scalar` | single column | 0.79 | 0.44 | 0.56 |
| `le scalar` | table | 2.91 | 0.92 | 0.32 |
| `gt scalar` | single column | 1.30 | 0.40 | 0.31 |
| `gt scalar` | table | 2.94 | 0.90 | 0.31 |
| `ge scalar` | single column | 1.29 | 0.43 | 0.34 |
| `ge scalar` | table | 2.80 | 0.89 | 0.32 |
| `compare scalar` | single column | 1.30 | 0.42 | 0.32 |
| `compare scalar` | table | 2.79 | 0.82 | 0.29 |
| `lt nonstrict` | table | 3.31 | 0.91 | 0.27 |
| `gt nonstrict` | table | 2.73 | 0.89 | 0.33 |
| `lt shelf` | single column | 2.17 | 0.44 | 0.20 |
| `ge shelf` | single column | 2.11 | 0.43 | 0.20 |
| `eq shelf` | single column | 1.22 | 0.16 | 0.13 |
| `ne shelf` | single column | 1.28 | 0.15 | 0.12 |
| `le shelf` | single column | 1.30 | 0.15 | 0.12 |
| `gt shelf` | single column | 1.27 | 0.15 | 0.12 |
| `lt missing` | single column | 1.24 | 0.42 | 0.34 |
| `eq missing` | single column | 1.24 | 0.62 | 0.50 |
| `ne missing` | single column | 1.32 | 0.60 | 0.46 |
| `land shelf` | single column | 0.94 | 0.42 | 0.45 |
| `land frame` | table | 2.73 | 1.29 | 0.47 |
| `lor shelf` | single column | 1.19 | 0.45 | 0.37 |
| `lor frame` | table | 2.70 | 1.24 | 0.46 |
| `lxor shelf` | single column | 1.06 | 0.43 | 0.40 |
| `lxor frame` | table | 2.48 | 1.28 | 0.52 |
| `rand shelf` | single column | 1.11 | 0.42 | 0.38 |
| `rand frame` | table | 2.65 | 1.21 | 0.46 |
| `ror shelf` | single column | 1.43 | 0.42 | 0.30 |
| `ror frame` | table | 3.68 | 1.28 | 0.35 |
| `rxor shelf` | single column | 1.35 | 0.45 | 0.34 |
| `rxor frame` | table | 2.65 | 1.23 | 0.47 |
| `abs plain` | single column | 0.19 | 0.14 | 0.77 |
| `abs plain` | table | 1.80 | 0.33 | 0.18 |
| `exp plain` | single column | 3.34 | 1.48 | 0.44 |
| `exp plain` | table | 6.55 | 2.96 | 0.45 |
| `log plain` | single column | 3.43 | 1.49 | 0.44 |
| `log plain` | table | 6.47 | 2.97 | 0.46 |
| `clip plain` | single column | 4.91 | 0.81 | 0.16 |
| `clip plain` | table | 7.93 | 1.67 | 0.21 |
| `round zero` | single column | 0.87 | 0.18 | 0.20 |
| `round zero` | table | 1.91 | 0.50 | 0.26 |
| `round two` | single column | 1.42 | 0.59 | 0.42 |
| `round two` | table | 2.65 | 1.21 | 0.46 |
| `round negative` | single column | 1.16 | 0.62 | 0.54 |
| `between open` | single column | 2.41 | 1.25 | 0.52 |
| `between closed` | single column | 2.41 | 1.28 | 0.53 |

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
| `corr_with pearson` | single column | 1 | 1.3e-17 | 1.3e-17 | agree |
| `covar ddof1` | single column | 1 | 3.5e-14 | 3.5e-14 | agree |
| `covar ddof0` | single column | 1 | 3.5e-14 | 3.5e-14 | agree |
| `matmul plain` | single column | 1 | 4.8e-07 | 3.7e-16 | agree |
| `mode tied` | single column | 1000 | 0 | 0 | agree |
| `mode single` | single column | 1 | 0 | 0 | agree |
| `percentiles five` | single column | 5 | 1.4e-14 | 1.3e-16 | agree |
| `describe plain` | single column | 8 | 4.3e-14 | 5.9e-16 | agree |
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
| `sum cases` | table | 2 | 2.2e-08 | 1.2e-15 | agree |
| `sum features` | table | 1000000 | 0 | 0 | agree |
| `mean cases` | table | 2 | 2.1e-14 | 1.2e-15 | agree |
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
| `sum keepnull` | table | 2 | 7.5e-09 | 1.2e-15 | agree |
| `mean keepnull` | table | 2 | 7.1e-15 | 1.2e-15 | agree |
| `ndistinct cases` | table | 3 | 0 | 0 | agree |
| `csmax cases` | table | 2 | 0 | 0 | agree |
| `csmin cases` | table | 2 | 0 | 0 | agree |
| `all true` | table | 2 | 0 | 0 | agree |
| `any mixed` | table | 2 | 0 | 0 | agree |
| `corr_with pearson` | table | 2 | 5.1e-18 | 5.1e-18 | agree |
| `covar ddof1` | table | 2 | 7.8e-11 | 1.4e-13 | agree |
| `covar complete` | table | 2 | 1.8e-12 | 1.4e-15 | agree |
| `percentiles five` | table | 5 | 1.4e-14 | 1.7e-16 | agree |
| `describe plain` | table | 8 | 4.3e-14 | 7.4e-16 | agree |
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
| `prod plain` | single column | 2.18 | 1.29 | 0.59 |
| `skew plain` | single column | 5.95 | 4.44 | 0.75 |
| `kurtosis plain` | single column | 5.89 | 4.05 | 0.69 |
| `se mean` | single column | 8.05 | 3.57 | 0.44 |
| `std population` | single column | 5.35 | 3.18 | 0.59 |
| `var population` | single column | 4.05 | 3.18 | 0.78 |
| `std ddof2` | single column | 5.24 | 3.61 | 0.69 |
| `var ddof2` | single column | 3.83 | 3.75 | 0.98 |
| `count values` | single column | 0.50 | 2.41 | 4.83 |
| `count bool` | single column | 0.22 | 0.16 | 0.72 |
| `ndistinct dropnull` | single column | 22.47 | 33.42 | 1.49 |
| `ndistinct keepnull` | single column | 20.87 | 33.59 | 1.61 |
| `csmax plain` | single column | 0.84 | 1.41 | 1.69 |
| `csmin plain` | single column | 0.84 | 1.44 | 1.72 |
| `all mixed` | single column | 0.00 | 0.00 | 0.34 |
| `all true` | single column | 0.02 | 0.02 | 1.40 |
| `any mixed` | single column | 0.00 | 0.00 | 0.38 |
| `any false` | single column | 0.01 | 0.02 | 1.65 |
| `corr spearman` | single column | 187.12 | 202.06 | 1.08 |
| `corr kendall` | single column | 0.95 | 20.76 | 21.75 |
| `corr_with pearson` | single column | 8.49 | 7.15 | 0.84 |
| `covar ddof1` | single column | 8.47 | 6.80 | 0.80 |
| `covar ddof0` | single column | 8.36 | 6.72 | 0.80 |
| `matmul plain` | single column | 0.15 | 1.27 | 8.70 |
| `mode tied` | single column | 4.05 | 12.14 | 3.00 |
| `mode single` | single column | 4.91 | 7.99 | 1.63 |
| `percentiles five` | single column | 8.57 | 35.58 | 4.15 |
| `describe plain` | single column | 20.15 | 96.87 | 4.81 |
| `cumprod plain` | single column | 5.32 | 2.25 | 0.42 |
| `cummax plain` | single column | 5.68 | 2.17 | 0.38 |
| `cummin plain` | single column | 5.70 | 2.41 | 0.42 |
| `cumsum keepnull` | single column | 4.32 | 4.22 | 0.97 |
| `cummax keepnull` | single column | 4.13 | 4.08 | 0.99 |
| `rank lowest` | single column | 159.32 | 168.72 | 1.06 |
| `rank highest` | single column | 159.84 | 158.38 | 0.99 |
| `rank first` | single column | 153.03 | 149.08 | 0.97 |
| `rank dense` | single column | 134.74 | 150.33 | 1.12 |
| `rank descending` | single column | 130.70 | 154.23 | 1.18 |
| `rank percentage` | single column | 112.00 | 162.94 | 1.45 |
| `rank nulls_top` | single column | 75.68 | 112.10 | 1.48 |
| `rank nulls_bottom` | single column | 76.41 | 115.76 | 1.51 |
| `sum cases` | table | 2.27 | 0.98 | 0.43 |
| `sum features` | table | 66.04 | 12.42 | 0.19 |
| `mean cases` | table | 3.77 | 0.98 | 0.26 |
| `mean features` | table | 67.17 | 13.42 | 0.20 |
| `std cases` | table | 8.33 | 2.25 | 0.27 |
| `std features` | table | 90.15 | 17.61 | 0.20 |
| `var cases` | table | 5.99 | 2.21 | 0.37 |
| `var features` | table | 82.38 | 17.22 | 0.21 |
| `min cases` | table | 3.51 | 1.29 | 0.37 |
| `min features` | table | 70.64 | 13.82 | 0.20 |
| `max cases` | table | 3.45 | 1.29 | 0.37 |
| `max features` | table | 71.16 | 13.84 | 0.19 |
| `median cases` | table | 10.40 | 3.98 | 0.38 |
| `median features` | table | 142.01 | 16.53 | 0.12 |
| `count cases` | table | 1.45 | 4.30 | 2.96 |
| `count features` | table | 52.32 | 4.85 | 0.09 |
| `prod cases` | table | 4.56 | 1.32 | 0.29 |
| `prod features` | table | 66.11 | 13.17 | 0.20 |
| `skew cases` | table | 10.33 | 7.37 | 0.71 |
| `kurtosis cases` | table | 10.71 | 6.95 | 0.65 |
| `se cases` | table | 14.32 | 5.91 | 0.41 |
| `se features` | table | 127.78 | 20.56 | 0.16 |
| `std ddof0` | table | 9.10 | 5.85 | 0.64 |
| `var ddof0` | table | 6.89 | 5.90 | 0.86 |
| `sum keepnull` | table | 0.46 | 0.99 | 2.16 |
| `mean keepnull` | table | 0.46 | 0.99 | 2.16 |
| `ndistinct cases` | table | 45.53 | 60.67 | 1.33 |
| `csmax cases` | table | 4.25 | 19.79 | 4.65 |
| `csmin cases` | table | 4.29 | 19.78 | 4.62 |
| `all true` | table | 1.29 | 8.67 | 6.71 |
| `any mixed` | table | 1.25 | 7.24 | 5.80 |
| `corr_with pearson` | table | 42.31 | 138.86 | 3.28 |
| `covar ddof1` | table | 8.29 | 39.73 | 4.79 |
| `covar complete` | table | 6.64 | 39.56 | 5.96 |
| `percentiles five` | table | 18.18 | 58.62 | 3.23 |
| `describe plain` | table | 33.69 | 171.36 | 5.09 |
| `mode single` | table | 11.67 | 18.01 | 1.54 |
| `matmul plain` | table | 17.86 | 26.00 | 1.46 |
| `cumprod plain` | table | 12.99 | 4.57 | 0.35 |
| `cummax plain` | table | 12.71 | 3.96 | 0.31 |
| `cummin plain` | table | 12.51 | 3.92 | 0.31 |
| `cumsum keepnull` | table | 8.01 | 7.40 | 0.92 |
| `rank lowest` | table | 138.94 | 284.40 | 2.05 |
| `rank dense` | table | 136.77 | 283.28 | 2.07 |
| `rank descending` | table | 175.42 | 250.93 | 1.43 |
| `rank percentage` | table | 173.55 | 230.09 | 1.33 |
| `rank nulls_top` | table | 171.71 | 238.23 | 1.39 |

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
| `strip plain` | single column | 18.66 | 1.88 | 0.10 |
| `strip chars` | single column | 21.00 | 4.23 | 0.20 |
| `lstrip plain` | single column | 18.21 | 1.92 | 0.11 |
| `lstrip chars` | single column | 20.20 | 3.92 | 0.19 |
| `rstrip plain` | single column | 17.92 | 1.91 | 0.11 |
| `rstrip chars` | single column | 19.30 | 4.01 | 0.21 |
| `lower plain` | single column | 11.54 | 2.37 | 0.21 |
| `upper plain` | single column | 16.21 | 2.40 | 0.15 |
| `casefold plain` | single column | 11.71 | 2.51 | 0.21 |
| `titlecase plain` | single column | 24.58 | 19.18 | 0.78 |
| `length plain` | single column | 17.49 | 2.13 | 0.12 |
| `starts plain` | single column | 27.51 | 1.64 | 0.06 |
| `ends plain` | single column | 28.16 | 1.70 | 0.06 |
| `has literal` | single column | 18.37 | 1.91 | 0.10 |
| `has ignorecase` | single column | 22.89 | 19.89 | 0.87 |
| `has regex` | single column | 47.73 | 106.21 | 2.23 |
| `count literal` | single column | 39.94 | 82.91 | 2.08 |
| `count regex` | single column | 106.96 | 102.61 | 0.96 |
| `matches search` | single column | 34.99 | 35.21 | 1.01 |
| `matches full` | single column | 38.31 | 12.49 | 0.33 |
| `fullmatch plain` | single column | 56.20 | 65.34 | 1.16 |
| `replace literal` | single column | 21.70 | 6.05 | 0.28 |
| `replace regex` | single column | 125.55 | 124.46 | 0.99 |
| `pad left` | single column | 20.91 | 15.14 | 0.72 |
| `pad right` | single column | 20.37 | 14.23 | 0.70 |
| `pad center` | single column | 21.10 | 16.45 | 0.78 |
| `chars window` | single column | 19.63 | 2.62 | 0.13 |
| `chars tail` | single column | 17.88 | 2.38 | 0.13 |
| `chars step` | single column | 20.32 | 4.01 | 0.20 |
| `normalize nfc` | single column | 33.00 | 11.11 | 0.34 |
| `normalize nfd` | single column | 28.84 | 10.00 | 0.35 |
| `normalize nfkc` | single column | 34.94 | 12.65 | 0.36 |
| `normalize nfkd` | single column | 29.83 | 10.94 | 0.37 |
| `encode base64` | single column | 55.41 | 9.47 | 0.17 |
| `split delimiter` | single column | 141.41 | 31.43 | 0.22 |
| `split limit` | single column | 162.27 | 33.38 | 0.21 |
| `split regex` | single column | 194.68 | 265.82 | 1.37 |
| `partition plain` | single column | 162.82 | 11.96 | 0.07 |
| `extract plain` | single column | 120.69 | 228.10 | 1.89 |
| `findall plain` | single column | 125.07 | 124.86 | 1.00 |
| `indicate plain` | single column | 347.30 | 28.31 | 0.08 |
| `strip plain` | table | 35.88 | 3.16 | 0.09 |
| `lstrip plain` | table | 35.53 | 3.32 | 0.09 |
| `rstrip plain` | table | 34.72 | 3.29 | 0.09 |
| `lower plain` | table | 32.55 | 12.31 | 0.38 |
| `upper plain` | table | 39.61 | 12.04 | 0.30 |
| `casefold plain` | table | 30.96 | 11.90 | 0.38 |
| `titlecase plain` | table | 44.77 | 32.33 | 0.72 |
| `length plain` | table | 47.91 | 3.70 | 0.08 |
| `starts plain` | table | 59.56 | 3.24 | 0.05 |
| `ends plain` | table | 60.43 | 3.36 | 0.06 |
| `has literal` | table | 39.75 | 4.65 | 0.12 |
| `count literal` | table | 93.94 | 95.03 | 1.01 |
| `replace literal` | table | 46.47 | 10.02 | 0.22 |
| `pad left` | table | 49.48 | 28.79 | 0.58 |
| `chars window` | table | 44.26 | 4.86 | 0.11 |
| `normalize nfd` | table | 53.86 | 21.68 | 0.40 |
| `encode base64` | table | 112.93 | 31.24 | 0.28 |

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
| `isnat plain` | single column | 0.41 | 0.66 | 1.62 |
| `valid plain` | single column | 0.48 | 0.46 | 0.97 |
| `year plain` | single column | 6.62 | 1.43 | 0.22 |
| `month plain` | single column | 6.58 | 1.41 | 0.21 |
| `day plain` | single column | 6.56 | 1.42 | 0.22 |
| `hour plain` | single column | 6.60 | 1.43 | 0.22 |
| `minute plain` | single column | 6.86 | 1.42 | 0.21 |
| `second plain` | single column | 6.93 | 1.55 | 0.22 |
| `weekday plain` | single column | 9.78 | 1.95 | 0.20 |
| `yearday plain` | single column | 7.23 | 1.79 | 0.25 |
| `quarter plain` | single column | 7.43 | 1.54 | 0.21 |
| `week plain` | single column | 16.14 | 3.37 | 0.21 |
| `weekend plain` | single column | 11.29 | 1.86 | 0.16 |
| `month_start plain` | single column | 7.18 | 1.77 | 0.25 |
| `month_end plain` | single column | 7.72 | 2.47 | 0.32 |
| `leap plain` | single column | 9.97 | 1.95 | 0.20 |
| `weekday_name plain` | single column | 60.54 | 36.47 | 0.60 |
| `month_name plain` | single column | 54.25 | 35.39 | 0.65 |
| `fmt plain` | single column | 433.07 | 73.73 | 0.17 |
| `iso plain` | single column | 1,381.84 | 192.11 | 0.14 |
| `epoch seconds` | single column | 2.58 | 1.37 | 0.53 |
| `epoch millis` | single column | 2.56 | 1.40 | 0.55 |
| `epoch days` | single column | 2.97 | 1.37 | 0.46 |
| `span days` | single column | 7.32 | 1.39 | 0.19 |
| `span seconds` | single column | 4.75 | 1.32 | 0.28 |
| `floor hour` | single column | 4.10 | 0.62 | 0.15 |
| `ceil hour` | single column | 3.72 | 0.62 | 0.17 |
| `round hour` | single column | 48.51 | 0.72 | 0.01 |
| `floor day` | single column | 3.36 | 0.62 | 0.18 |
| `ceil day` | single column | 4.14 | 0.64 | 0.15 |
| `round day` | single column | 48.60 | 0.73 | 0.01 |
| `date plain` | single column | 5.59 | 0.63 | 0.11 |
| `time plain` | single column | 22.06 | 0.69 | 0.03 |
| `shift days` | single column | 2.76 | 1.27 | 0.46 |
| `shift months` | single column | 20.18 | 2.94 | 0.15 |
| `shift years` | single column | 19.77 | 2.93 | 0.15 |
| `shift hours` | single column | 5.32 | 0.74 | 0.14 |
| `period month` | single column | 32.31 | 0.96 | 0.03 |
| `period year` | single column | 26.84 | 0.97 | 0.04 |
| `tz hour` | single column | 203.36 | 4.36 | 0.02 |
| `tz date` | single column | 2,156.94 | 2.73 | 0.00 |
| `utc hour` | single column | 9.11 | 1.54 | 0.17 |
| `year plain` | table | 13.68 | 2.69 | 0.20 |
| `month plain` | table | 14.07 | 2.68 | 0.19 |
| `weekday plain` | table | 19.94 | 3.67 | 0.18 |
| `floor hour` | table | 7.92 | 1.26 | 0.16 |
| `fmt plain` | table | 0.00 | 97.79 | 334902.76 |
| `shift days` | table | 4.96 | 2.53 | 0.51 |
| `epoch seconds` | table | 5.37 | 2.78 | 0.52 |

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
| `isnull plain` | single column | 0.83 | 0.30 | 0.36 |
| `notnull plain` | single column | 0.67 | 0.00 | 0.00 |
| `isnan plain` | single column | 0.56 | 0.32 | 0.57 |
| `notnan plain` | single column | 1.18 | 0.63 | 0.54 |
| `isinf plain` | single column | 0.96 | 0.30 | 0.32 |
| `notinf plain` | single column | 1.14 | 0.63 | 0.56 |
| `isposinf plain` | single column | 1.53 | 1.41 | 0.92 |
| `isneginf plain` | single column | 1.83 | 1.40 | 0.76 |
| `isfinite plain` | single column | 0.85 | 0.39 | 0.46 |
| `invalid plain` | single column | 1.39 | 1.43 | 1.03 |
| `nnull plain` | single column | 0.49 | 0.50 | 1.03 |
| `nnan plain` | single column | 0.49 | 0.48 | 0.98 |
| `nposinf plain` | single column | 0.93 | 1.57 | 1.68 |
| `nneginf plain` | single column | 0.67 | 1.49 | 2.23 |
| `fillnan plain` | single column | 1.64 | 1.12 | 0.68 |
| `fillinf plain` | single column | 1.74 | 1.11 | 0.64 |
| `fillposinf plain` | single column | 2.12 | 2.50 | 1.18 |
| `fillneginf plain` | single column | 2.06 | 2.52 | 1.22 |
| `fillinvalid plain` | single column | 1.82 | 3.72 | 2.04 |
| `dropnan plain` | single column | 2.34 | 7.08 | 3.03 |
| `dropinf plain` | single column | 2.61 | 7.10 | 2.72 |
| `dropposinf plain` | single column | 2.34 | 8.41 | 3.59 |
| `dropneginf plain` | single column | 2.64 | 8.43 | 3.20 |
| `dropinvalid plain` | single column | 4.87 | 7.90 | 1.62 |
| `ffill plain` | single column | 1.24 | 4.01 | 3.23 |
| `ffill limit` | single column | 1.42 | 4.05 | 2.85 |
| `bfill plain` | single column | 1.24 | 4.46 | 3.60 |
| `bfill limit` | single column | 1.24 | 4.46 | 3.59 |
| `interp plain` | single column | 22.53 | 4.36 | 0.19 |
| `interp limit` | single column | 28.11 | 4.43 | 0.16 |
| `ffill run` | single column | 1.27 | 4.07 | 3.21 |
| `ffill run_limit` | single column | 1.26 | 3.05 | 2.42 |
| `bfill run` | single column | 1.37 | 4.33 | 3.17 |
| `bfill run_limit` | single column | 1.30 | 3.56 | 2.75 |
| `interp run` | single column | 20.74 | 4.63 | 0.22 |
| `interp run_limit` | single column | 33.98 | 3.75 | 0.11 |
| `replace number` | single column | 2.15 | 0.97 | 0.45 |
| `put shelf` | single column | 1.64 | 0.59 | 0.36 |
| `put scalar` | single column | 1.37 | 0.36 | 0.26 |
| `put null` | single column | 1.38 | 0.49 | 0.36 |
| `duplicated first` | single column | 5.76 | 2.62 | 0.45 |
| `duplicated last` | single column | 5.58 | 2.64 | 0.47 |
| `repeated plain` | single column | 5.13 | 2.12 | 0.41 |
| `distinct plain` | single column | 5.40 | 1.50 | 0.28 |
| `freq plain` | single column | 4.75 | 1.90 | 0.40 |
| `take plain` | single column | 0.25 | 0.38 | 1.52 |
| `head plain` | single column | 0.01 | 0.00 | 0.14 |
| `tail plain` | single column | 0.01 | 0.00 | 0.06 |
| `slice plain` | single column | 0.01 | 0.00 | 0.05 |
| `view plain` | single column | 0.01 | 0.00 | 0.05 |
| `top plain` | single column | 8.97 | 5.25 | 0.59 |
| `bottom plain` | single column | 7.46 | 5.22 | 0.70 |
| `isnull plain` | table | 2.03 | 0.69 | 0.34 |
| `notnull plain` | table | 2.47 | 0.01 | 0.01 |
| `isnan plain` | table | 2.11 | 0.62 | 0.29 |
| `notnan plain` | table | 2.40 | 1.24 | 0.51 |
| `isinf plain` | table | 2.05 | 0.67 | 0.33 |
| `notinf plain` | table | 2.05 | 1.24 | 0.61 |
| `isposinf plain` | table | 3.05 | 2.96 | 0.97 |
| `isneginf plain` | table | 2.96 | 2.86 | 0.97 |
| `invalid plain` | table | 3.30 | 2.99 | 0.91 |
| `fillnan plain` | table | 3.08 | 2.38 | 0.77 |
| `fillinf plain` | table | 2.53 | 2.59 | 1.03 |
| `fillposinf plain` | table | 3.72 | 4.71 | 1.27 |
| `fillneginf plain` | table | 3.54 | 4.99 | 1.41 |
| `fillinvalid plain` | table | 3.68 | 5.74 | 1.56 |
| `fillnull features` | table | 3.19 | 1.04 | 0.33 |
| `dropnan any` | table | 4.56 | 6.62 | 1.45 |
| `dropnan all` | table | 5.18 | 6.55 | 1.26 |
| `dropinf any` | table | 4.89 | 6.73 | 1.38 |
| `dropposinf any` | table | 5.71 | 9.02 | 1.58 |
| `dropneginf any` | table | 5.63 | 8.80 | 1.56 |
| `dropinvalid any` | table | 5.72 | 11.85 | 2.07 |
| `dropnull all` | table | 1.52 | 5.71 | 3.76 |
| `dropnull threshold` | table | 54.55 | 11.87 | 0.22 |
| `dropnull subset` | table | 5.34 | 7.91 | 1.48 |
| `ffill plain` | table | 3.93 | 4.49 | 1.14 |
| `ffill limit` | table | 3.93 | 4.51 | 1.15 |
| `bfill plain` | table | 3.88 | 4.67 | 1.20 |
| `bfill limit` | table | 3.87 | 4.62 | 1.19 |
| `interp plain` | table | 24.37 | 7.71 | 0.32 |
| `interp limit` | table | 29.75 | 7.61 | 0.26 |
| `replace number` | table | 2.39 | 1.00 | 0.42 |
| `mask plain` | table | 4.18 | 2.66 | 0.64 |
| `put shelf` | table | 10.80 | 6.05 | 0.56 |
| `put scalar` | table | 3.36 | 5.53 | 1.65 |
| `drop_duplicates first` | table | 4.15 | 3.22 | 0.78 |
| `drop_duplicates last` | table | 4.02 | 3.18 | 0.79 |
| `duplicated first` | table | 4.94 | 2.39 | 0.48 |
| `duplicated last` | table | 4.67 | 2.41 | 0.51 |
| `repeated plain` | table | 5.23 | 2.39 | 0.46 |
| `freq plain` | table | 9.06 | 3.51 | 0.39 |
| `take plain` | table | 0.75 | 1.61 | 2.15 |
| `head plain` | table | 0.03 | 0.00 | 0.12 |
| `tail plain` | table | 0.02 | 0.00 | 0.12 |
| `slice plain` | table | 0.02 | 0.00 | 0.09 |
| `view plain` | table | 0.02 | 0.01 | 0.27 |
| `top plain` | table | 11.47 | 65.94 | 5.75 |
| `bottom plain` | table | 10.53 | 67.54 | 6.41 |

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
| `count plain` | table | 8.74 | 5.93 | 0.68 |
| `ndistinct plain` | table | 103.74 | 183.09 | 1.76 |
| `sum plain` | table | 9.37 | 4.42 | 0.47 |
| `mean plain` | table | 9.44 | 4.40 | 0.47 |
| `median plain` | table | 29.10 | 27.45 | 0.94 |
| `min plain` | table | 9.73 | 4.93 | 0.51 |
| `max plain` | table | 10.21 | 5.07 | 0.50 |
| `std plain` | table | 9.68 | 5.73 | 0.59 |
| `var plain` | table | 9.72 | 5.67 | 0.58 |
| `mode plain` | table | 54.89 | 22.84 | 0.42 |
| `mode_ties plain` | table | 26.77 | 8.71 | 0.33 |
| `sum two_keys` | table | 27.56 | 18.46 | 0.67 |
| `mean sorted` | table | 10.05 | 4.86 | 0.48 |
| `sum keepnull` | table | 16.27 | 104.80 | 6.44 |
| `sum dropnull` | table | 10.80 | 10.04 | 0.93 |
| `agg specs` | table | 13.69 | 6.14 | 0.45 |
| `transform specs` | table | 20.74 | 75.98 | 3.66 |
| `filter groups` | table | 26.30 | 10.09 | 0.38 |
| `count plain` | single column | 8.24 | 5.86 | 0.71 |
| `ndistinct plain` | single column | 61.66 | 138.03 | 2.24 |
| `sum plain` | single column | 9.37 | 3.63 | 0.39 |
| `mean plain` | single column | 9.48 | 3.52 | 0.37 |
| `median plain` | single column | 21.22 | 25.05 | 1.18 |
| `min plain` | single column | 9.46 | 3.76 | 0.40 |
| `max plain` | single column | 9.61 | 3.64 | 0.38 |
| `std plain` | single column | 9.62 | 3.85 | 0.40 |
| `var plain` | single column | 9.50 | 3.91 | 0.41 |
| `mode plain` | single column | 56.55 | 22.75 | 0.40 |
| `agg specs` | single column | 11.22 | 3.84 | 0.34 |
| `transform op` | single column | 10.40 | 39.57 | 3.81 |
| `transform specs` | single column | 21.69 | 46.92 | 2.16 |
| `filter groups` | single column | 13.46 | 8.60 | 0.64 |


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
rows in this report are from the run after the fixes. Table 16 lists the ratio (PlussMic time over pandas time) before and after.

**Table 16. Performance: calls that were slower than pandas, before and after the fixes**
| Family | Group | Call | Ratio before | Ratio after | PlussMic ms before | PlussMic ms after |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| core | frame | `filter` | 127.1 | 0.70 | 848.00 | 4.33 |
| core | series | `shift` | 15.3 | 0.24 | 13.00 | 0.19 |
| core | frame | `shift` | 16.7 | 0.28 | 36.00 | 0.46 |
| core | series | `quantile` | 20.8 | 6.22 | 190.60 | 48.07 |
| core | frame | `sum` | 12.2 | 0.43 | 31.30 | 1.01 |
| core | frame | `drop_duplicates` | 14.1 | 0.75 | 68.60 | 3.28 |
| reductions | series | `any__mixed` | 814.8 | 0.38 | 2.20 | 0.00 |
| reductions | series | `all__mixed` | 758.6 | 0.34 | 2.20 | 0.00 |
| reductions | series | `any__false` | 141.9 | 1.65 | 2.20 | 0.02 |
| reductions | series | `all__true` | 119.6 | 1.40 | 2.20 | 0.02 |
| reductions | frame | `sum__keepnull` | 29.3 | 2.16 | 17.30 | 0.99 |
| reductions | frame | `mean__keepnull` | 33.3 | 2.16 | 17.30 | 0.99 |
| reductions | series | `percentiles__five` | 18.1 | 4.15 | 175.50 | 35.58 |
| reductions | frame | `percentiles__five` | 17.2 | 3.23 | 349.00 | 58.62 |
| missing | frame | `mask__plain` | 83.1 | 0.64 | 524.90 | 2.66 |
| missing | frame | `put__scalar` | 123.3 | 1.65 | 543.90 | 5.53 |
| missing | frame | `put__shelf` | 41.3 | 0.56 | 544.00 | 6.05 |
| missing | frame | `dropinvalid__any` | 71.2 | 2.07 | 566.40 | 11.85 |
| missing | frame | `slice__plain` | 588.5 | 0.09 | 15.30 | 0.00 |
| missing | series | `nnull__plain` | 10.6 | 1.03 | 5.40 | 0.50 |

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

Still more than eight times slower than pandas, with the cause found and no fix yet:

- `ts().diff` (about 20 times): the call goes through four passes over the column (fill the missing cells, take the difference, test for NaN, test whether any
  is NaN) where one would do.
- `csmax` and `csmin` (about 18 times): each row is compared through the row-comparison helper one at a time; a numeric column can use a single arg-max.
- `corr` with the Kendall method (about 18 times) and `ndistinct` (about 9 times, which identifies each value by its shortest text): both build text or pair lists per value.
- Grouped `transform` (4 to 5 times) and a grouped `sum` over a key that has missing cells kept as a group (7 times): the second takes the general key path, which
  hashes every row; the first broadcasts the group values back through a row-length gather.
- `dropnull` with all features required (12 times) and the table `ndistinct` by case (10 times).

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
