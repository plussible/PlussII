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
PlussMic was faster in 422 calls, up to two times slower in 61, and more than two times slower in 14. The widest gap is
`matmul plain` on a single column, at 8.5 times the pandas time, so it is the first call to examine.
The slowest ten calls are `matmul plain` (8.5 times), `transform op` (4.3 times), `mode tied` (3.6 times), `dropnull all` (2.7 times), `nneginf plain` (2.5 times), `nposinf plain` (2.4 times), `corr_with pearson` (2.4 times), `has regex` (2.2 times), `mean keepnull` (2.2 times), `sum keepnull` (2.1 times).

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
| `sum` | table | 1 | 2.2e-08 | 1.2e-15 | agree |
| `mean` | table | 1 | 2.1e-14 | 1.2e-15 | agree |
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
| `sum` | single column | 1.58 | 2.91 | 1.85 |
| `mean` | single column | 1.79 | 2.91 | 1.63 |
| `std` | single column | 5.10 | 3.64 | 0.71 |
| `var` | single column | 3.81 | 3.56 | 0.94 |
| `min` | single column | 1.71 | 1.32 | 0.77 |
| `max` | single column | 1.66 | 1.38 | 0.83 |
| `median` | single column | 5.89 | 4.18 | 0.71 |
| `nunique` | single column | 3.27 | 1.31 | 0.40 |
| `corr` | single column | 7.99 | 2.33 | 0.29 |
| `cumsum` | single column | 5.42 | 2.10 | 0.39 |
| `shift` | single column | 0.69 | 0.19 | 0.28 |
| `diff` | single column | 0.77 | 1.11 | 1.45 |
| `abs` | single column | 0.73 | 0.15 | 0.20 |
| `add` | single column | 0.82 | 0.35 | 0.43 |
| `mul_scalar` | single column | 0.75 | 0.13 | 0.18 |
| `clip` | single column | 4.81 | 0.79 | 0.16 |
| `fillna` | single column | 1.40 | 1.15 | 0.83 |
| `dropna` | single column | 2.53 | 1.46 | 0.58 |
| `filter` | single column | 1.83 | 1.46 | 0.80 |
| `sort` | single column | 79.32 | 36.59 | 0.46 |
| `rank` | single column | 78.04 | 104.73 | 1.34 |
| `quantile` | single column | 7.33 | 6.66 | 0.91 |
| `rolling_mean` | single column | 10.39 | 22.07 | 2.12 |
| `ewm_mean` | single column | 6.68 | 2.41 | 0.36 |
| `sum` | table | 2.36 | 1.02 | 0.43 |
| `mean` | table | 3.84 | 1.01 | 0.26 |
| `std` | table | 8.73 | 2.22 | 0.25 |
| `corr` | table | 7.50 | 2.56 | 0.34 |
| `group_sum` | table | 8.82 | 4.45 | 0.50 |
| `group_mean` | table | 8.58 | 4.27 | 0.50 |
| `group_count` | table | 8.94 | 5.69 | 0.64 |
| `sort` | table | 92.29 | 34.00 | 0.37 |
| `filter` | table | 4.99 | 2.38 | 0.48 |
| `merge` | table | 28.39 | 49.56 | 1.75 |
| `dropna` | table | 9.75 | 3.10 | 0.32 |
| `fillna` | table | 4.61 | 1.85 | 0.40 |
| `cumsum` | table | 11.73 | 4.04 | 0.34 |
| `shift` | table | 1.50 | 0.40 | 0.27 |
| `rank` | table | 170.74 | 225.73 | 1.32 |
| `drop_duplicates` | table | 4.48 | 3.22 | 0.72 |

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
| `add scalar` | single column | 0.77 | 0.12 | 0.15 |
| `add scalar` | table | 0.58 | 0.29 | 0.50 |
| `sub scalar` | single column | 0.75 | 0.13 | 0.17 |
| `sub scalar` | table | 0.58 | 0.30 | 0.51 |
| `mul scalar` | single column | 0.77 | 0.12 | 0.16 |
| `mul scalar` | table | 0.59 | 0.30 | 0.51 |
| `div scalar` | single column | 0.76 | 0.11 | 0.14 |
| `div scalar` | table | 0.57 | 0.31 | 0.54 |
| `truediv scalar` | single column | 0.75 | 0.13 | 0.18 |
| `truediv scalar` | table | 0.57 | 0.27 | 0.47 |
| `floordiv scalar` | single column | 11.40 | 0.71 | 0.06 |
| `floordiv scalar` | table | 20.97 | 1.38 | 0.07 |
| `mod scalar` | single column | 11.48 | 1.82 | 0.16 |
| `mod scalar` | table | 20.97 | 3.70 | 0.18 |
| `pow scalar` | single column | 2.05 | 1.52 | 0.74 |
| `pow scalar` | table | 3.25 | 3.00 | 0.92 |
| `radd scalar` | single column | 0.81 | 0.44 | 0.54 |
| `radd scalar` | table | 0.58 | 0.86 | 1.50 |
| `rsub scalar` | single column | 0.80 | 0.44 | 0.55 |
| `rsub scalar` | table | 0.57 | 0.86 | 1.51 |
| `rmul scalar` | single column | 0.76 | 0.44 | 0.58 |
| `rmul scalar` | table | 0.57 | 0.87 | 1.54 |
| `rdiv scalar` | single column | 0.77 | 0.45 | 0.58 |
| `rdiv scalar` | table | 0.57 | 0.86 | 1.51 |
| `rtruediv scalar` | single column | 0.85 | 0.44 | 0.52 |
| `rtruediv scalar` | table | 0.57 | 0.86 | 1.51 |
| `rfloordiv scalar` | single column | 7.85 | 0.84 | 0.11 |
| `rfloordiv scalar` | table | 14.56 | 1.66 | 0.11 |
| `rmod scalar` | single column | 4.17 | 0.78 | 0.19 |
| `rmod scalar` | table | 7.37 | 1.55 | 0.21 |
| `rpow scalar` | single column | 8.35 | 11.07 | 1.33 |
| `rpow scalar` | table | 15.89 | 22.35 | 1.41 |
| `add shelf` | single column | 0.79 | 0.31 | 0.39 |
| `sub shelf` | single column | 0.80 | 0.30 | 0.38 |
| `mul shelf` | single column | 0.79 | 0.36 | 0.45 |
| `div shelf` | single column | 0.78 | 0.30 | 0.39 |
| `truediv shelf` | single column | 0.79 | 0.30 | 0.38 |
| `floordiv shelf` | single column | 9.85 | 0.57 | 0.06 |
| `mod shelf` | single column | 9.90 | 1.55 | 0.16 |
| `pow shelf` | single column | 10.58 | 11.05 | 1.04 |
| `add frame` | table | 0.62 | 0.95 | 1.52 |
| `sub frame` | table | 0.61 | 0.96 | 1.57 |
| `mul frame` | table | 0.60 | 0.96 | 1.60 |
| `div frame` | table | 0.60 | 0.95 | 1.57 |
| `eq scalar` | single column | 1.18 | 0.42 | 0.36 |
| `eq scalar` | table | 2.32 | 0.82 | 0.35 |
| `ne scalar` | single column | 1.10 | 0.40 | 0.36 |
| `ne scalar` | table | 2.44 | 0.84 | 0.34 |
| `lt scalar` | single column | 1.09 | 0.40 | 0.36 |
| `lt scalar` | table | 2.42 | 0.83 | 0.34 |
| `le scalar` | single column | 1.16 | 0.40 | 0.34 |
| `le scalar` | table | 2.38 | 0.83 | 0.35 |
| `gt scalar` | single column | 1.10 | 0.42 | 0.38 |
| `gt scalar` | table | 2.43 | 0.86 | 0.35 |
| `ge scalar` | single column | 1.11 | 0.40 | 0.36 |
| `ge scalar` | table | 2.56 | 0.85 | 0.33 |
| `compare scalar` | single column | 1.15 | 0.39 | 0.34 |
| `compare scalar` | table | 2.44 | 0.83 | 0.34 |
| `lt nonstrict` | table | 2.42 | 0.82 | 0.34 |
| `gt nonstrict` | table | 2.41 | 0.85 | 0.35 |
| `lt shelf` | single column | 1.92 | 0.37 | 0.19 |
| `ge shelf` | single column | 1.95 | 0.42 | 0.22 |
| `eq shelf` | single column | 1.13 | 0.15 | 0.13 |
| `ne shelf` | single column | 1.17 | 0.15 | 0.13 |
| `le shelf` | single column | 1.17 | 0.15 | 0.13 |
| `gt shelf` | single column | 1.12 | 0.15 | 0.13 |
| `lt missing` | single column | 1.18 | 0.42 | 0.36 |
| `eq missing` | single column | 1.20 | 0.58 | 0.48 |
| `ne missing` | single column | 1.20 | 0.58 | 0.48 |
| `land shelf` | single column | 1.03 | 0.39 | 0.38 |
| `land frame` | table | 1.98 | 1.23 | 0.62 |
| `lor shelf` | single column | 1.03 | 0.43 | 0.42 |
| `lor frame` | table | 2.65 | 1.24 | 0.47 |
| `lxor shelf` | single column | 1.09 | 0.55 | 0.50 |
| `lxor frame` | table | 2.37 | 1.28 | 0.54 |
| `rand shelf` | single column | 0.89 | 0.42 | 0.47 |
| `rand frame` | table | 1.85 | 1.25 | 0.68 |
| `ror shelf` | single column | 1.04 | 0.41 | 0.40 |
| `ror frame` | table | 2.06 | 1.26 | 0.61 |
| `rxor shelf` | single column | 0.89 | 0.41 | 0.46 |
| `rxor frame` | table | 2.25 | 1.24 | 0.55 |
| `abs plain` | single column | 0.71 | 0.12 | 0.17 |
| `abs plain` | table | 1.54 | 0.32 | 0.21 |
| `exp plain` | single column | 3.20 | 1.50 | 0.47 |
| `exp plain` | table | 6.21 | 2.94 | 0.47 |
| `log plain` | single column | 3.29 | 1.46 | 0.45 |
| `log plain` | table | 6.38 | 2.93 | 0.46 |
| `clip plain` | single column | 4.30 | 0.82 | 0.19 |
| `clip plain` | table | 8.07 | 1.63 | 0.20 |
| `round zero` | single column | 0.73 | 0.17 | 0.23 |
| `round zero` | table | 1.59 | 0.50 | 0.32 |
| `round two` | single column | 1.09 | 0.53 | 0.49 |
| `round two` | table | 2.27 | 1.10 | 0.49 |
| `round negative` | single column | 1.17 | 0.54 | 0.46 |
| `between open` | single column | 2.42 | 1.28 | 0.53 |
| `between closed` | single column | 2.57 | 1.26 | 0.49 |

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
| `matmul plain` | single column | 1 | 4.8e-07 | 3.7e-16 | agree |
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
| `prod plain` | single column | 2.31 | 1.27 | 0.55 |
| `skew plain` | single column | 5.73 | 3.85 | 0.67 |
| `kurtosis plain` | single column | 5.72 | 3.53 | 0.62 |
| `se mean` | single column | 7.91 | 3.11 | 0.39 |
| `std population` | single column | 5.31 | 3.11 | 0.59 |
| `var population` | single column | 3.95 | 3.13 | 0.79 |
| `std ddof2` | single column | 5.19 | 3.02 | 0.58 |
| `var ddof2` | single column | 3.76 | 3.09 | 0.82 |
| `count values` | single column | 0.38 | 0.06 | 0.16 |
| `count bool` | single column | 0.21 | 0.16 | 0.73 |
| `ndistinct dropnull` | single column | 22.46 | 29.55 | 1.32 |
| `ndistinct keepnull` | single column | 20.63 | 29.87 | 1.45 |
| `csmax plain` | single column | 0.84 | 1.41 | 1.68 |
| `csmin plain` | single column | 0.89 | 1.41 | 1.58 |
| `all mixed` | single column | 0.00 | 0.00 | 0.34 |
| `all true` | single column | 0.02 | 0.02 | 1.41 |
| `any mixed` | single column | 0.00 | 0.00 | 0.37 |
| `any false` | single column | 0.01 | 0.02 | 1.65 |
| `corr spearman` | single column | 185.88 | 196.08 | 1.05 |
| `corr kendall` | single column | 0.83 | 0.68 | 0.82 |
| `corr_with pearson` | single column | 8.77 | 2.14 | 0.24 |
| `covar ddof1` | single column | 7.98 | 2.14 | 0.27 |
| `covar ddof0` | single column | 8.16 | 2.14 | 0.26 |
| `matmul plain` | single column | 0.15 | 1.26 | 8.49 |
| `mode tied` | single column | 4.11 | 14.64 | 3.57 |
| `mode single` | single column | 4.84 | 8.14 | 1.68 |
| `percentiles five` | single column | 8.69 | 9.44 | 1.09 |
| `describe plain` | single column | 21.81 | 9.08 | 0.42 |
| `cumprod plain` | single column | 5.59 | 2.25 | 0.40 |
| `cummax plain` | single column | 5.37 | 2.15 | 0.40 |
| `cummin plain` | single column | 5.56 | 2.17 | 0.39 |
| `cumsum keepnull` | single column | 4.24 | 4.15 | 0.98 |
| `cummax keepnull` | single column | 4.13 | 4.01 | 0.97 |
| `rank lowest` | single column | 184.90 | 150.84 | 0.82 |
| `rank highest` | single column | 173.27 | 150.71 | 0.87 |
| `rank first` | single column | 163.80 | 151.06 | 0.92 |
| `rank dense` | single column | 166.19 | 161.57 | 0.97 |
| `rank descending` | single column | 165.59 | 162.86 | 0.98 |
| `rank percentage` | single column | 165.97 | 157.24 | 0.95 |
| `rank nulls_top` | single column | 79.00 | 113.24 | 1.43 |
| `rank nulls_bottom` | single column | 76.21 | 113.95 | 1.50 |
| `sum cases` | table | 2.21 | 1.02 | 0.46 |
| `sum features` | table | 66.70 | 12.49 | 0.19 |
| `mean cases` | table | 3.61 | 0.97 | 0.27 |
| `mean features` | table | 66.75 | 13.77 | 0.21 |
| `std cases` | table | 8.23 | 2.20 | 0.27 |
| `std features` | table | 89.09 | 16.88 | 0.19 |
| `var cases` | table | 5.93 | 2.24 | 0.38 |
| `var features` | table | 80.92 | 16.50 | 0.20 |
| `min cases` | table | 3.53 | 1.29 | 0.36 |
| `min features` | table | 70.07 | 12.66 | 0.18 |
| `max cases` | table | 3.51 | 1.29 | 0.37 |
| `max features` | table | 70.76 | 12.67 | 0.18 |
| `median cases` | table | 10.51 | 4.04 | 0.38 |
| `median features` | table | 141.06 | 17.09 | 0.12 |
| `count cases` | table | 1.40 | 0.06 | 0.04 |
| `count features` | table | 51.69 | 4.65 | 0.09 |
| `prod cases` | table | 4.58 | 1.34 | 0.29 |
| `prod features` | table | 66.51 | 12.96 | 0.19 |
| `skew cases` | table | 10.87 | 7.33 | 0.67 |
| `kurtosis cases` | table | 11.21 | 6.67 | 0.60 |
| `se cases` | table | 14.92 | 6.06 | 0.41 |
| `se features` | table | 127.80 | 19.96 | 0.16 |
| `std ddof0` | table | 9.46 | 6.01 | 0.64 |
| `var ddof0` | table | 7.09 | 5.87 | 0.83 |
| `sum keepnull` | table | 0.46 | 0.99 | 2.14 |
| `mean keepnull` | table | 0.46 | 1.00 | 2.15 |
| `ndistinct cases` | table | 46.18 | 61.42 | 1.33 |
| `csmax cases` | table | 4.39 | 2.05 | 0.47 |
| `csmin cases` | table | 4.39 | 2.23 | 0.51 |
| `all true` | table | 1.29 | 0.67 | 0.52 |
| `any mixed` | table | 1.21 | 0.04 | 0.03 |
| `corr_with pearson` | table | 43.13 | 102.06 | 2.37 |
| `covar ddof1` | table | 8.14 | 2.35 | 0.29 |
| `covar complete` | table | 6.88 | 3.44 | 0.50 |
| `percentiles five` | table | 17.99 | 20.63 | 1.15 |
| `describe plain` | table | 33.29 | 10.17 | 0.31 |
| `mode single` | table | 11.58 | 17.92 | 1.55 |
| `matmul plain` | table | 18.62 | 21.70 | 1.17 |
| `cumprod plain` | table | 13.34 | 4.66 | 0.35 |
| `cummax plain` | table | 12.60 | 4.04 | 0.32 |
| `cummin plain` | table | 12.61 | 4.05 | 0.32 |
| `cumsum keepnull` | table | 7.91 | 7.51 | 0.95 |
| `rank lowest` | table | 137.90 | 283.88 | 2.06 |
| `rank dense` | table | 136.76 | 283.36 | 2.07 |
| `rank descending` | table | 174.91 | 255.16 | 1.46 |
| `rank percentage` | table | 177.12 | 231.28 | 1.31 |
| `rank nulls_top` | table | 169.10 | 235.76 | 1.39 |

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
| `strip plain` | single column | 18.19 | 2.76 | 0.15 |
| `strip chars` | single column | 20.80 | 4.28 | 0.21 |
| `lstrip plain` | single column | 17.79 | 2.10 | 0.12 |
| `lstrip chars` | single column | 19.76 | 4.02 | 0.20 |
| `rstrip plain` | single column | 17.72 | 1.74 | 0.10 |
| `rstrip chars` | single column | 19.01 | 4.00 | 0.21 |
| `lower plain` | single column | 11.56 | 2.35 | 0.20 |
| `upper plain` | single column | 16.16 | 2.20 | 0.14 |
| `casefold plain` | single column | 11.49 | 2.37 | 0.21 |
| `titlecase plain` | single column | 24.39 | 17.99 | 0.74 |
| `length plain` | single column | 17.65 | 2.13 | 0.12 |
| `starts plain` | single column | 27.56 | 1.64 | 0.06 |
| `ends plain` | single column | 28.45 | 1.68 | 0.06 |
| `has literal` | single column | 18.15 | 1.84 | 0.10 |
| `has ignorecase` | single column | 22.84 | 19.84 | 0.87 |
| `has regex` | single column | 47.53 | 104.69 | 2.20 |
| `count literal` | single column | 39.02 | 48.39 | 1.24 |
| `count regex` | single column | 106.88 | 100.24 | 0.94 |
| `matches search` | single column | 34.67 | 37.25 | 1.07 |
| `matches full` | single column | 37.20 | 11.89 | 0.32 |
| `fullmatch plain` | single column | 56.18 | 57.27 | 1.02 |
| `replace literal` | single column | 21.58 | 6.09 | 0.28 |
| `replace regex` | single column | 126.33 | 106.64 | 0.84 |
| `pad left` | single column | 20.87 | 15.10 | 0.72 |
| `pad right` | single column | 20.72 | 14.26 | 0.69 |
| `pad center` | single column | 21.61 | 16.57 | 0.77 |
| `chars window` | single column | 19.26 | 2.62 | 0.14 |
| `chars tail` | single column | 18.10 | 2.40 | 0.13 |
| `chars step` | single column | 19.98 | 3.97 | 0.20 |
| `normalize nfc` | single column | 33.16 | 8.93 | 0.27 |
| `normalize nfd` | single column | 28.70 | 8.62 | 0.30 |
| `normalize nfkc` | single column | 34.64 | 9.60 | 0.28 |
| `normalize nfkd` | single column | 29.82 | 9.74 | 0.33 |
| `encode base64` | single column | 54.93 | 9.70 | 0.18 |
| `split delimiter` | single column | 140.93 | 34.90 | 0.25 |
| `split limit` | single column | 159.09 | 34.02 | 0.21 |
| `split regex` | single column | 195.40 | 265.48 | 1.36 |
| `partition plain` | single column | 161.95 | 11.82 | 0.07 |
| `extract plain` | single column | 121.91 | 238.40 | 1.96 |
| `findall plain` | single column | 125.61 | 124.96 | 0.99 |
| `indicate plain` | single column | 344.80 | 25.20 | 0.07 |
| `strip plain` | table | 36.18 | 3.33 | 0.09 |
| `lstrip plain` | table | 35.27 | 3.19 | 0.09 |
| `rstrip plain` | table | 35.24 | 3.18 | 0.09 |
| `lower plain` | table | 32.65 | 11.00 | 0.34 |
| `upper plain` | table | 39.14 | 13.26 | 0.34 |
| `casefold plain` | table | 30.75 | 12.68 | 0.41 |
| `titlecase plain` | table | 45.59 | 29.11 | 0.64 |
| `length plain` | table | 48.48 | 3.70 | 0.08 |
| `starts plain` | table | 58.78 | 3.26 | 0.06 |
| `ends plain` | table | 59.57 | 3.39 | 0.06 |
| `has literal` | table | 39.28 | 4.65 | 0.12 |
| `count literal` | table | 92.13 | 84.52 | 0.92 |
| `replace literal` | table | 45.39 | 10.19 | 0.22 |
| `pad left` | table | 47.51 | 29.27 | 0.62 |
| `chars window` | table | 43.64 | 4.99 | 0.11 |
| `normalize nfd` | table | 53.11 | 20.19 | 0.38 |
| `encode base64` | table | 108.95 | 31.58 | 0.29 |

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
| `isnat plain` | single column | 0.46 | 0.66 | 1.44 |
| `valid plain` | single column | 0.58 | 0.44 | 0.76 |
| `year plain` | single column | 7.06 | 1.43 | 0.20 |
| `month plain` | single column | 6.96 | 1.44 | 0.21 |
| `day plain` | single column | 7.08 | 1.46 | 0.21 |
| `hour plain` | single column | 6.84 | 1.43 | 0.21 |
| `minute plain` | single column | 6.99 | 1.47 | 0.21 |
| `second plain` | single column | 7.11 | 1.46 | 0.21 |
| `weekday plain` | single column | 10.15 | 1.98 | 0.19 |
| `yearday plain` | single column | 7.32 | 1.89 | 0.26 |
| `quarter plain` | single column | 7.65 | 1.53 | 0.20 |
| `week plain` | single column | 16.73 | 3.44 | 0.21 |
| `weekend plain` | single column | 11.76 | 1.86 | 0.16 |
| `month_start plain` | single column | 7.46 | 1.82 | 0.24 |
| `month_end plain` | single column | 8.15 | 2.49 | 0.31 |
| `leap plain` | single column | 10.52 | 1.95 | 0.18 |
| `weekday_name plain` | single column | 58.17 | 36.53 | 0.63 |
| `month_name plain` | single column | 52.15 | 35.29 | 0.68 |
| `fmt plain` | single column | 400.04 | 73.65 | 0.18 |
| `iso plain` | single column | 1,350.70 | 194.48 | 0.14 |
| `epoch seconds` | single column | 2.63 | 1.42 | 0.54 |
| `epoch millis` | single column | 2.68 | 1.40 | 0.52 |
| `epoch days` | single column | 3.12 | 1.40 | 0.45 |
| `span days` | single column | 6.19 | 1.48 | 0.24 |
| `span seconds` | single column | 4.61 | 1.55 | 0.34 |
| `floor hour` | single column | 3.37 | 0.70 | 0.21 |
| `ceil hour` | single column | 3.46 | 0.71 | 0.20 |
| `round hour` | single column | 45.00 | 0.81 | 0.02 |
| `floor day` | single column | 3.40 | 0.70 | 0.21 |
| `ceil day` | single column | 3.42 | 0.70 | 0.20 |
| `round day` | single column | 45.72 | 0.84 | 0.02 |
| `date plain` | single column | 5.68 | 0.79 | 0.14 |
| `time plain` | single column | 23.66 | 0.77 | 0.03 |
| `shift days` | single column | 2.80 | 1.39 | 0.50 |
| `shift months` | single column | 21.36 | 3.22 | 0.15 |
| `shift years` | single column | 20.17 | 3.20 | 0.16 |
| `shift hours` | single column | 5.38 | 0.70 | 0.13 |
| `period month` | single column | 31.83 | 1.05 | 0.03 |
| `period year` | single column | 27.00 | 1.07 | 0.04 |
| `tz hour` | single column | 188.90 | 4.59 | 0.02 |
| `tz date` | single column | 2,121.76 | 2.72 | 0.00 |
| `utc hour` | single column | 8.45 | 1.48 | 0.18 |
| `year plain` | table | 14.00 | 3.00 | 0.21 |
| `month plain` | table | 14.04 | 3.28 | 0.23 |
| `weekday plain` | table | 19.92 | 4.50 | 0.23 |
| `floor hour` | table | 8.06 | 1.65 | 0.21 |
| `fmt plain` | table | 372.43 | 100.47 | 0.27 |
| `shift days` | table | 5.84 | 2.81 | 0.48 |
| `epoch seconds` | table | 6.32 | 2.87 | 0.45 |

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
| `isnull plain` | single column | 0.51 | 0.37 | 0.74 |
| `notnull plain` | single column | 0.96 | 0.00 | 0.00 |
| `isnan plain` | single column | 0.50 | 0.35 | 0.70 |
| `notnan plain` | single column | 1.22 | 0.70 | 0.57 |
| `isinf plain` | single column | 0.93 | 0.39 | 0.42 |
| `notinf plain` | single column | 1.11 | 0.72 | 0.65 |
| `isposinf plain` | single column | 1.75 | 1.58 | 0.90 |
| `isneginf plain` | single column | 1.56 | 1.59 | 1.02 |
| `isfinite plain` | single column | 0.92 | 0.42 | 0.45 |
| `invalid plain` | single column | 0.87 | 1.58 | 1.80 |
| `nnull plain` | single column | 0.40 | 0.52 | 1.29 |
| `nnan plain` | single column | 0.35 | 0.51 | 1.46 |
| `nposinf plain` | single column | 0.66 | 1.56 | 2.37 |
| `nneginf plain` | single column | 0.64 | 1.57 | 2.45 |
| `fillnan plain` | single column | 1.02 | 1.12 | 1.09 |
| `fillinf plain` | single column | 1.42 | 1.18 | 0.83 |
| `fillposinf plain` | single column | 1.35 | 2.51 | 1.86 |
| `fillneginf plain` | single column | 1.95 | 2.53 | 1.30 |
| `fillinvalid plain` | single column | 1.94 | 3.49 | 1.80 |
| `dropnan plain` | single column | 2.39 | 1.60 | 0.67 |
| `dropinf plain` | single column | 2.68 | 1.60 | 0.60 |
| `dropposinf plain` | single column | 2.85 | 2.79 | 0.98 |
| `dropneginf plain` | single column | 2.86 | 2.75 | 0.96 |
| `dropinvalid plain` | single column | 4.66 | 3.66 | 0.78 |
| `ffill plain` | single column | 1.27 | 1.09 | 0.85 |
| `ffill limit` | single column | 1.33 | 1.12 | 0.84 |
| `bfill plain` | single column | 0.77 | 1.11 | 1.45 |
| `bfill limit` | single column | 1.03 | 1.11 | 1.07 |
| `interp plain` | single column | 23.93 | 4.42 | 0.18 |
| `interp limit` | single column | 32.85 | 4.39 | 0.13 |
| `ffill run` | single column | 1.76 | 1.14 | 0.65 |
| `ffill run_limit` | single column | 1.60 | 1.05 | 0.66 |
| `bfill run` | single column | 1.68 | 1.11 | 0.66 |
| `bfill run_limit` | single column | 1.73 | 1.13 | 0.66 |
| `interp run` | single column | 25.63 | 4.71 | 0.18 |
| `interp run_limit` | single column | 38.58 | 3.78 | 0.10 |
| `replace number` | single column | 2.69 | 0.98 | 0.36 |
| `put shelf` | single column | 1.70 | 0.63 | 0.37 |
| `put scalar` | single column | 1.59 | 0.38 | 0.24 |
| `put null` | single column | 1.68 | 0.52 | 0.31 |
| `duplicated first` | single column | 6.48 | 2.64 | 0.41 |
| `duplicated last` | single column | 5.92 | 2.60 | 0.44 |
| `repeated plain` | single column | 5.78 | 2.09 | 0.36 |
| `distinct plain` | single column | 5.55 | 1.47 | 0.27 |
| `freq plain` | single column | 5.00 | 1.87 | 0.37 |
| `take plain` | single column | 0.34 | 0.13 | 0.38 |
| `head plain` | single column | 0.01 | 0.00 | 0.05 |
| `tail plain` | single column | 0.01 | 0.00 | 0.18 |
| `slice plain` | single column | 0.01 | 0.00 | 0.04 |
| `view plain` | single column | 0.01 | 0.00 | 0.04 |
| `top plain` | single column | 10.28 | 5.13 | 0.50 |
| `bottom plain` | single column | 9.85 | 4.97 | 0.50 |
| `isnull plain` | table | 2.76 | 0.72 | 0.26 |
| `notnull plain` | table | 2.60 | 0.01 | 0.01 |
| `isnan plain` | table | 2.21 | 0.67 | 0.30 |
| `notnan plain` | table | 2.74 | 1.43 | 0.52 |
| `isinf plain` | table | 1.95 | 0.69 | 0.35 |
| `notinf plain` | table | 2.79 | 1.41 | 0.50 |
| `isposinf plain` | table | 3.80 | 2.96 | 0.78 |
| `isneginf plain` | table | 3.63 | 3.03 | 0.83 |
| `invalid plain` | table | 3.96 | 3.16 | 0.80 |
| `fillnan plain` | table | 4.11 | 2.24 | 0.55 |
| `fillinf plain` | table | 4.19 | 2.41 | 0.57 |
| `fillposinf plain` | table | 5.47 | 4.94 | 0.90 |
| `fillneginf plain` | table | 3.91 | 5.14 | 1.31 |
| `fillinvalid plain` | table | 3.71 | 5.81 | 1.57 |
| `fillnull features` | table | 3.22 | 1.06 | 0.33 |
| `dropnan any` | table | 4.95 | 3.05 | 0.62 |
| `dropnan all` | table | 5.64 | 3.34 | 0.59 |
| `dropinf any` | table | 5.96 | 3.25 | 0.55 |
| `dropposinf any` | table | 6.82 | 5.45 | 0.80 |
| `dropneginf any` | table | 9.60 | 5.52 | 0.57 |
| `dropinvalid any` | table | 7.58 | 7.80 | 1.03 |
| `dropnull all` | table | 2.36 | 6.28 | 2.66 |
| `dropnull threshold` | table | 59.79 | 7.75 | 0.13 |
| `dropnull subset` | table | 6.78 | 3.80 | 0.56 |
| `ffill plain` | table | 4.73 | 1.49 | 0.31 |
| `ffill limit` | table | 4.75 | 1.51 | 0.32 |
| `bfill plain` | table | 4.29 | 1.53 | 0.36 |
| `bfill limit` | table | 4.63 | 1.51 | 0.33 |
| `interp plain` | table | 24.90 | 7.66 | 0.31 |
| `interp limit` | table | 30.86 | 7.62 | 0.25 |
| `replace number` | table | 2.52 | 0.97 | 0.39 |
| `mask plain` | table | 4.36 | 2.76 | 0.63 |
| `put shelf` | table | 11.76 | 6.16 | 0.52 |
| `put scalar` | table | 3.51 | 5.62 | 1.60 |
| `drop_duplicates first` | table | 4.42 | 3.31 | 0.75 |
| `drop_duplicates last` | table | 4.33 | 3.28 | 0.76 |
| `duplicated first` | table | 5.59 | 2.37 | 0.42 |
| `duplicated last` | table | 5.11 | 2.37 | 0.46 |
| `repeated plain` | table | 5.92 | 2.36 | 0.40 |
| `freq plain` | table | 10.29 | 3.30 | 0.32 |
| `take plain` | table | 0.73 | 0.53 | 0.73 |
| `head plain` | table | 0.03 | 0.00 | 0.13 |
| `tail plain` | table | 0.02 | 0.00 | 0.12 |
| `slice plain` | table | 0.02 | 0.00 | 0.10 |
| `view plain` | table | 0.02 | 0.01 | 0.25 |
| `top plain` | table | 12.70 | 5.17 | 0.41 |
| `bottom plain` | table | 11.49 | 5.04 | 0.44 |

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
| `count plain` | table | 10.13 | 5.90 | 0.58 |
| `ndistinct plain` | table | 99.95 | 120.24 | 1.20 |
| `sum plain` | table | 10.36 | 4.28 | 0.41 |
| `mean plain` | table | 10.47 | 4.33 | 0.41 |
| `median plain` | table | 30.99 | 31.21 | 1.01 |
| `min plain` | table | 10.69 | 4.83 | 0.45 |
| `max plain` | table | 10.73 | 5.13 | 0.48 |
| `std plain` | table | 10.65 | 5.46 | 0.51 |
| `var plain` | table | 10.92 | 5.61 | 0.51 |
| `mode plain` | table | 56.05 | 22.86 | 0.41 |
| `mode_ties plain` | table | 28.72 | 8.49 | 0.30 |
| `sum two_keys` | table | 29.60 | 18.91 | 0.64 |
| `mean sorted` | table | 10.72 | 4.73 | 0.44 |
| `sum keepnull` | table | 15.67 | 8.08 | 0.52 |
| `sum dropnull` | table | 11.18 | 10.03 | 0.90 |
| `agg specs` | table | 14.30 | 5.77 | 0.40 |
| `transform specs` | table | 21.45 | 45.48 | 2.12 |
| `filter groups` | table | 26.19 | 7.26 | 0.28 |
| `count plain` | single column | 8.32 | 5.93 | 0.71 |
| `ndistinct plain` | single column | 58.87 | 115.26 | 1.96 |
| `sum plain` | single column | 9.44 | 3.55 | 0.38 |
| `mean plain` | single column | 9.33 | 3.50 | 0.38 |
| `median plain` | single column | 21.86 | 26.69 | 1.22 |
| `min plain` | single column | 9.81 | 3.49 | 0.36 |
| `max plain` | single column | 9.67 | 3.59 | 0.37 |
| `std plain` | single column | 9.54 | 3.75 | 0.39 |
| `var plain` | single column | 9.84 | 3.72 | 0.38 |
| `mode plain` | single column | 56.03 | 23.53 | 0.42 |
| `agg specs` | single column | 11.08 | 3.64 | 0.33 |
| `transform op` | single column | 10.28 | 44.02 | 4.28 |
| `transform specs` | single column | 21.66 | 42.09 | 1.94 |
| `filter groups` | single column | 13.92 | 6.43 | 0.46 |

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
| `arrange plain` | single column | 91.78 | 25.62 | 0.28 |
| `arrange descending` | single column | 94.13 | 25.15 | 0.27 |
| `arrange ties` | single column | 166.12 | 49.63 | 0.30 |
| `arrange ties_descending` | single column | 154.48 | 55.94 | 0.36 |
| `arrange nulls_last` | single column | 78.30 | 34.91 | 0.45 |
| `arrange nulls_first` | single column | 78.97 | 35.20 | 0.45 |
| `arrange descending_nulls_last` | single column | 80.10 | 36.08 | 0.45 |
| `arrange descending_nulls_first` | single column | 79.06 | 36.70 | 0.46 |
| `arrange text` | single column | 118.99 | 57.55 | 0.48 |
| `arrange text_descending` | single column | 111.81 | 59.77 | 0.53 |
| `order plain` | single column | 98.64 | 30.75 | 0.31 |
| `order ties` | single column | 152.85 | 55.53 | 0.36 |
| `order nulls_first` | single column | 83.33 | 38.46 | 0.46 |
| `order two_keys` | single column | 298.53 | 89.73 | 0.30 |
| `sort plain` | table | 99.23 | 36.72 | 0.37 |
| `sort descending` | table | 99.44 | 32.28 | 0.32 |
| `sort ties` | table | 168.34 | 56.19 | 0.33 |
| `sort ties_descending` | table | 163.33 | 74.74 | 0.46 |
| `sort nulls_last` | table | 80.36 | 43.94 | 0.55 |
| `sort ascending` | table | 95.32 | 36.36 | 0.38 |
| `sort nulls_first` | table | 79.71 | 43.87 | 0.55 |
| `sort descending_nulls_first` | table | 79.65 | 47.61 | 0.60 |
| `sort two_keys` | table | 283.68 | 94.85 | 0.33 |
| `sort two_keys_descending` | table | 287.85 | 99.72 | 0.35 |
| `sort then` | table | 283.97 | 89.23 | 0.31 |
| `sort then_descending` | table | 285.34 | 94.52 | 0.33 |
| `sort head` | table | 94.12 | 17.14 | 0.18 |
| `sort tail` | table | 95.20 | 17.62 | 0.19 |
| `sort two_keys_head` | table | 286.44 | 18.61 | 0.06 |
| `arrange frame` | table | 95.53 | 33.43 | 0.35 |
| `arrange frame_two` | table | 279.50 | 96.65 | 0.35 |
| `arrange frame_specs` | table | 278.78 | 95.13 | 0.34 |
| `arrange frame_nulls_first` | table | 74.34 | 39.97 | 0.54 |
| `sort text` | table | 99.27 | 63.46 | 0.64 |
| `sort text_descending` | table | 97.34 | 69.10 | 0.71 |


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
| core | frame | `filter` | 127.1 | 0.48 | 848.00 | 2.38 |
| core | series | `shift` | 15.3 | 0.28 | 13.00 | 0.19 |
| core | frame | `shift` | 16.7 | 0.27 | 36.00 | 0.40 |
| core | series | `quantile` | 20.8 | 0.91 | 190.60 | 6.66 |
| core | frame | `sum` | 12.2 | 0.43 | 31.30 | 1.02 |
| core | frame | `drop_duplicates` | 14.1 | 0.72 | 68.60 | 3.22 |
| reductions | series | `any__mixed` | 814.8 | 0.37 | 2.20 | 0.00 |
| reductions | series | `all__mixed` | 758.6 | 0.34 | 2.20 | 0.00 |
| reductions | series | `any__false` | 141.9 | 1.65 | 2.20 | 0.02 |
| reductions | series | `all__true` | 119.6 | 1.41 | 2.20 | 0.02 |
| reductions | frame | `sum__keepnull` | 29.3 | 2.14 | 17.30 | 0.99 |
| reductions | frame | `mean__keepnull` | 33.3 | 2.15 | 17.30 | 1.00 |
| reductions | series | `percentiles__five` | 18.1 | 1.09 | 175.50 | 9.44 |
| reductions | frame | `percentiles__five` | 17.2 | 1.15 | 349.00 | 20.63 |
| missing | frame | `mask__plain` | 83.1 | 0.63 | 524.90 | 2.76 |
| missing | frame | `put__scalar` | 123.3 | 1.60 | 543.90 | 5.62 |
| missing | frame | `put__shelf` | 41.3 | 0.52 | 544.00 | 6.16 |
| missing | frame | `dropinvalid__any` | 71.2 | 1.03 | 566.40 | 7.80 |
| missing | frame | `slice__plain` | 588.5 | 0.10 | 15.30 | 0.00 |
| missing | series | `nnull__plain` | 10.6 | 1.29 | 5.40 | 0.52 |
| core | series | `diff` | 17.3 | 1.45 | 15.62 | 1.11 |
| reductions | series | `csmax__plain` | 18.7 | 1.68 | 16.21 | 1.41 |
| reductions | series | `csmin__plain` | 18.6 | 1.58 | 15.66 | 1.41 |
| core | series | `nunique` | 7.4 | 0.40 | 26.57 | 1.31 |
| core | series | `max` | 5.4 | 0.83 | 10.26 | 1.38 |
| core | series | `min` | 5.2 | 0.77 | 10.22 | 1.32 |
| core | series | `median` | 4.7 | 0.71 | 30.01 | 4.18 |
| missing | frame | `dropnull__all` | 12.8 | 2.66 | 18.26 | 6.28 |
| missing | series | `distinct__plain` | 5.7 | 0.27 | 30.84 | 1.47 |
| missing | series | `freq__plain` | 6.8 | 0.37 | 31.20 | 1.87 |
| text | series | `lower__plain` | 4.8 | 0.20 | 56.81 | 2.35 |
| text | series | `upper__plain` | 3.4 | 0.14 | 56.93 | 2.20 |
| text | series | `casefold__plain` | 4.8 | 0.21 | 57.49 | 2.37 |
| text | series | `chars__tail` | 4.8 | 0.13 | 87.61 | 2.40 |
| text | series | `chars__window` | 4.5 | 0.14 | 88.73 | 2.62 |
| text | series | `count__literal` | 5.1 | 1.24 | 203.68 | 48.39 |
| text | series | `matches__search` | 5.4 | 1.07 | 190.22 | 37.25 |
| missing | series | `top__plain` | 4.1 | 0.50 | 30.03 | 5.13 |
| missing | series | `bottom__plain` | 4.4 | 0.50 | 29.84 | 4.97 |
| missing | frame | `isnan__plain` | 5.3 | 0.30 | 6.78 | 0.67 |
| reductions | series | `corr__kendall` | 14.2 | 0.82 | 20.64 | 0.68 |
| group | frame | `sum__keepnull` | 7.2 | 0.52 | 103.28 | 8.08 |
| group | series | `transform__op` | 4.2 | 4.28 | 39.63 | 44.02 |
| group | frame | `transform__specs` | 4.0 | 2.12 | 75.44 | 45.48 |
| missing | series | `ffill__plain` | 3.2 | 0.85 | 4.02 | 1.09 |
| missing | series | `bfill__plain` | 4.6 | 1.45 | 3.90 | 1.11 |
| reductions | frame | `all__true` | 7.0 | 0.52 | 8.80 | 0.67 |
| reductions | frame | `any__mixed` | 6.3 | 0.03 | 7.46 | 0.04 |
| reductions | frame | `describe__plain` | 5.2 | 0.31 | 174.91 | 10.17 |
| reductions | series | `describe__plain` | 4.2 | 0.42 | 87.64 | 9.08 |
| elementwise | series | `pow__scalar` | 5.2 | 0.74 | 12.65 | 1.52 |
| elementwise | frame | `pow__scalar` | 6.8 | 0.92 | 22.57 | 3.00 |
| missing | frame | `top__plain` | 5.7 | 0.41 | 65.80 | 5.17 |
| missing | frame | `bottom__plain` | 6.1 | 0.44 | 66.31 | 5.04 |
| core | series | `dropna` | 3.3 | 0.58 | 8.90 | 1.46 |
| core | series | `ewm_mean` | 5.2 | 0.36 | 34.77 | 2.41 |
| core | frame | `corr` | 3.3 | 0.34 | 24.68 | 2.56 |
| core | frame | `merge` | 2.7 | 1.75 | 71.76 | 49.56 |
| calendar | series | `isnat__plain` | 2.5 | 1.44 | 0.66 | 0.66 |
| missing | series | `dropnan__plain` | 2.7 | 0.67 | 7.10 | 1.60 |
| missing | series | `dropinf__plain` | 2.6 | 0.60 | 7.02 | 1.60 |
| missing | series | `dropposinf__plain` | 2.9 | 0.98 | 8.58 | 2.79 |
| missing | series | `dropneginf__plain` | 3.0 | 0.96 | 8.26 | 2.75 |
| missing | frame | `take__plain` | 4.0 | 0.73 | 1.71 | 0.53 |
| reductions | series | `count__values` | 6.1 | 0.16 | 2.40 | 0.06 |
| reductions | frame | `count__cases` | 3.8 | 0.04 | 4.21 | 0.06 |
| reductions | frame | `csmax__cases` | 4.4 | 0.47 | 19.52 | 2.05 |
| reductions | frame | `csmin__cases` | 4.4 | 0.51 | 19.58 | 2.23 |
| reductions | frame | `corr_with__pearson` | 3.2 | 2.37 | 137.68 | 102.06 |
| reductions | frame | `covar__ddof1` | 4.9 | 0.29 | 39.66 | 2.35 |
| reductions | frame | `covar__complete` | 5.9 | 0.50 | 39.62 | 3.44 |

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

Still more than twice as slow as pandas after the fourth pass, with the cause found and no fix yet:

- `matmul` of a column with itself (about 7 times): the product goes through the general matrix kernel for a vector pair, where a dot product would do.
- Grouped `transform` of one column (4 times) and with several specs (2 times): the group values are broadcast back through a row-length gather.
- `mode` with tied modes (3 times): the ties are ordered afterwards by a general sort of the groups.
- `corr_with` of two tables (2 times), the table `sum` and `mean` with missing cells kept (2 times), `rank` with the lowest tie rule (2 times), `dropnull` with all
  features required (3 times), the regex test `has` (2 times) and `rolling` mean (2 times).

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
