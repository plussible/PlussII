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
PlussMic was faster in 389 calls, up to two times slower in 78, and more than two times slower in 30. The widest gap is
`matmul plain` on a single column, at 7.5 times the pandas time, so it is the first call to examine.
The slowest ten calls are `matmul plain` (7.5 times), `count values` (6.1 times), `covar complete` (5.9 times), `ewm_mean` (5.2 times), `covar ddof1` (4.9 times), `dropnull all` (4.6 times), `csmin cases` (4.4 times), `csmax cases` (4.4 times), `transform op` (4.1 times), `take plain` (4.0 times).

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
| `sum` | single column | 1.59 | 2.56 | 1.61 |
| `mean` | single column | 1.76 | 2.52 | 1.43 |
| `std` | single column | 5.04 | 3.11 | 0.62 |
| `var` | single column | 3.67 | 3.14 | 0.86 |
| `min` | single column | 1.72 | 1.10 | 0.64 |
| `max` | single column | 1.72 | 1.14 | 0.66 |
| `median` | single column | 6.01 | 4.14 | 0.69 |
| `nunique` | single column | 3.30 | 1.30 | 0.39 |
| `corr` | single column | 8.16 | 8.19 | 1.00 |
| `cumsum` | single column | 5.65 | 2.40 | 0.42 |
| `shift` | single column | 0.76 | 0.22 | 0.29 |
| `diff` | single column | 0.78 | 1.24 | 1.58 |
| `abs` | single column | 0.78 | 0.15 | 0.19 |
| `add` | single column | 0.82 | 0.43 | 0.53 |
| `mul_scalar` | single column | 0.79 | 0.15 | 0.20 |
| `clip` | single column | 4.49 | 0.90 | 0.20 |
| `fillna` | single column | 1.63 | 1.23 | 0.76 |
| `dropna` | single column | 2.66 | 8.90 | 3.34 |
| `filter` | single column | 1.89 | 2.93 | 1.55 |
| `sort` | single column | 79.26 | 40.92 | 0.52 |
| `rank` | single column | 77.98 | 107.76 | 1.38 |
| `quantile` | single column | 7.32 | 6.58 | 0.90 |
| `rolling_mean` | single column | 10.52 | 21.53 | 2.05 |
| `ewm_mean` | single column | 6.69 | 34.77 | 5.20 |
| `sum` | table | 2.31 | 1.04 | 0.45 |
| `mean` | table | 3.65 | 1.00 | 0.28 |
| `std` | table | 8.56 | 2.27 | 0.27 |
| `corr` | table | 7.45 | 24.68 | 3.31 |
| `group_sum` | table | 8.95 | 4.52 | 0.51 |
| `group_mean` | table | 8.78 | 4.38 | 0.50 |
| `group_count` | table | 8.50 | 5.80 | 0.68 |
| `sort` | table | 94.12 | 73.62 | 0.78 |
| `filter` | table | 5.13 | 4.36 | 0.85 |
| `merge` | table | 27.05 | 71.76 | 2.65 |
| `dropna` | table | 9.99 | 7.32 | 0.73 |
| `fillna` | table | 5.34 | 1.84 | 0.35 |
| `cumsum` | table | 12.07 | 3.98 | 0.33 |
| `shift` | table | 1.51 | 0.41 | 0.27 |
| `rank` | table | 169.78 | 235.07 | 1.38 |
| `drop_duplicates` | table | 4.16 | 3.22 | 0.77 |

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
| `add scalar` | single column | 0.79 | 0.12 | 0.15 |
| `add scalar` | table | 0.59 | 0.30 | 0.51 |
| `sub scalar` | single column | 0.77 | 0.11 | 0.14 |
| `sub scalar` | table | 0.62 | 0.27 | 0.43 |
| `mul scalar` | single column | 0.84 | 0.11 | 0.13 |
| `mul scalar` | table | 0.58 | 0.34 | 0.58 |
| `div scalar` | single column | 0.79 | 0.11 | 0.14 |
| `div scalar` | table | 0.58 | 0.36 | 0.61 |
| `truediv scalar` | single column | 0.80 | 0.10 | 0.12 |
| `truediv scalar` | table | 0.58 | 0.34 | 0.58 |
| `floordiv scalar` | single column | 11.57 | 0.71 | 0.06 |
| `floordiv scalar` | table | 21.25 | 1.48 | 0.07 |
| `mod scalar` | single column | 11.81 | 1.65 | 0.14 |
| `mod scalar` | table | 21.20 | 4.33 | 0.20 |
| `pow scalar` | single column | 2.12 | 1.20 | 0.57 |
| `pow scalar` | table | 3.26 | 3.51 | 1.08 |
| `radd scalar` | single column | 0.77 | 0.44 | 0.57 |
| `radd scalar` | table | 0.58 | 0.93 | 1.60 |
| `rsub scalar` | single column | 0.76 | 0.44 | 0.58 |
| `rsub scalar` | table | 0.57 | 1.03 | 1.80 |
| `rmul scalar` | single column | 0.77 | 0.44 | 0.57 |
| `rmul scalar` | table | 0.58 | 0.87 | 1.49 |
| `rdiv scalar` | single column | 0.79 | 0.54 | 0.68 |
| `rdiv scalar` | table | 0.57 | 0.98 | 1.70 |
| `rtruediv scalar` | single column | 0.82 | 0.44 | 0.54 |
| `rtruediv scalar` | table | 0.59 | 0.86 | 1.46 |
| `rfloordiv scalar` | single column | 8.21 | 0.84 | 0.10 |
| `rfloordiv scalar` | table | 15.18 | 1.69 | 0.11 |
| `rmod scalar` | single column | 4.33 | 0.74 | 0.17 |
| `rmod scalar` | table | 7.48 | 1.55 | 0.21 |
| `rpow scalar` | single column | 8.51 | 10.99 | 1.29 |
| `rpow scalar` | table | 16.02 | 22.28 | 1.39 |
| `add shelf` | single column | 0.87 | 0.34 | 0.39 |
| `sub shelf` | single column | 0.85 | 0.34 | 0.40 |
| `mul shelf` | single column | 0.82 | 0.34 | 0.41 |
| `div shelf` | single column | 0.93 | 0.39 | 0.42 |
| `truediv shelf` | single column | 0.88 | 0.33 | 0.38 |
| `floordiv shelf` | single column | 9.96 | 0.64 | 0.06 |
| `mod shelf` | single column | 10.04 | 1.51 | 0.15 |
| `pow shelf` | single column | 10.94 | 11.21 | 1.02 |
| `add frame` | table | 0.61 | 0.92 | 1.50 |
| `sub frame` | table | 0.63 | 0.95 | 1.51 |
| `mul frame` | table | 0.61 | 0.95 | 1.56 |
| `div frame` | table | 0.62 | 0.99 | 1.59 |
| `eq scalar` | single column | 1.24 | 0.45 | 0.36 |
| `eq scalar` | table | 2.61 | 0.97 | 0.37 |
| `ne scalar` | single column | 1.13 | 0.42 | 0.37 |
| `ne scalar` | table | 2.64 | 0.97 | 0.37 |
| `lt scalar` | single column | 1.17 | 0.44 | 0.37 |
| `lt scalar` | table | 2.63 | 0.93 | 0.35 |
| `le scalar` | single column | 1.14 | 0.43 | 0.38 |
| `le scalar` | table | 2.71 | 0.94 | 0.35 |
| `gt scalar` | single column | 1.25 | 0.42 | 0.34 |
| `gt scalar` | table | 2.63 | 0.97 | 0.37 |
| `ge scalar` | single column | 1.19 | 0.42 | 0.36 |
| `ge scalar` | table | 2.41 | 0.95 | 0.39 |
| `compare scalar` | single column | 1.12 | 0.41 | 0.36 |
| `compare scalar` | table | 2.47 | 0.98 | 0.40 |
| `lt nonstrict` | table | 2.46 | 0.94 | 0.38 |
| `gt nonstrict` | table | 2.55 | 0.94 | 0.37 |
| `lt shelf` | single column | 2.01 | 0.40 | 0.20 |
| `ge shelf` | single column | 1.94 | 0.36 | 0.19 |
| `eq shelf` | single column | 1.15 | 0.15 | 0.13 |
| `ne shelf` | single column | 1.13 | 0.16 | 0.14 |
| `le shelf` | single column | 1.17 | 0.16 | 0.14 |
| `gt shelf` | single column | 1.13 | 0.15 | 0.13 |
| `lt missing` | single column | 1.20 | 0.43 | 0.36 |
| `eq missing` | single column | 1.19 | 0.61 | 0.51 |
| `ne missing` | single column | 1.12 | 0.58 | 0.52 |
| `land shelf` | single column | 1.13 | 0.41 | 0.36 |
| `land frame` | table | 2.47 | 1.33 | 0.54 |
| `lor shelf` | single column | 1.44 | 0.42 | 0.29 |
| `lor frame` | table | 2.52 | 1.52 | 0.60 |
| `lxor shelf` | single column | 1.04 | 0.43 | 0.41 |
| `lxor frame` | table | 2.16 | 1.43 | 0.66 |
| `rand shelf` | single column | 1.19 | 0.43 | 0.36 |
| `rand frame` | table | 2.12 | 1.32 | 0.62 |
| `ror shelf` | single column | 1.01 | 0.40 | 0.40 |
| `ror frame` | table | 2.37 | 1.25 | 0.53 |
| `rxor shelf` | single column | 0.94 | 0.42 | 0.45 |
| `rxor frame` | table | 2.18 | 1.31 | 0.60 |
| `abs plain` | single column | 0.73 | 0.13 | 0.18 |
| `abs plain` | table | 1.56 | 0.29 | 0.18 |
| `exp plain` | single column | 3.23 | 1.49 | 0.46 |
| `exp plain` | table | 6.24 | 2.99 | 0.48 |
| `log plain` | single column | 3.28 | 1.49 | 0.45 |
| `log plain` | table | 6.24 | 2.98 | 0.48 |
| `clip plain` | single column | 4.45 | 0.78 | 0.17 |
| `clip plain` | table | 8.19 | 1.63 | 0.20 |
| `round zero` | single column | 0.82 | 0.19 | 0.23 |
| `round zero` | table | 1.90 | 0.51 | 0.27 |
| `round two` | single column | 1.20 | 0.57 | 0.47 |
| `round two` | table | 2.47 | 1.10 | 0.45 |
| `round negative` | single column | 1.19 | 0.56 | 0.47 |
| `between open` | single column | 2.08 | 1.25 | 0.60 |
| `between closed` | single column | 2.08 | 1.27 | 0.61 |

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
| `corr_with pearson` | table | 2 | 5.1e-18 | 5.1e-18 | agree |
| `covar ddof1` | table | 2 | 7.8e-11 | 1.4e-13 | agree |
| `covar complete` | table | 2 | 1.8e-12 | 1.4e-15 | agree |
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
| `prod plain` | single column | 2.07 | 1.27 | 0.61 |
| `skew plain` | single column | 5.48 | 3.83 | 0.70 |
| `kurtosis plain` | single column | 5.51 | 3.43 | 0.62 |
| `se mean` | single column | 7.46 | 3.19 | 0.43 |
| `std population` | single column | 4.99 | 3.11 | 0.62 |
| `var population` | single column | 3.54 | 3.12 | 0.88 |
| `std ddof2` | single column | 5.10 | 3.11 | 0.61 |
| `var ddof2` | single column | 3.62 | 2.96 | 0.82 |
| `count values` | single column | 0.40 | 2.40 | 6.08 |
| `count bool` | single column | 0.21 | 0.16 | 0.74 |
| `ndistinct dropnull` | single column | 21.05 | 32.22 | 1.53 |
| `ndistinct keepnull` | single column | 19.43 | 32.17 | 1.66 |
| `csmax plain` | single column | 0.83 | 1.40 | 1.69 |
| `csmin plain` | single column | 0.81 | 1.40 | 1.72 |
| `all mixed` | single column | 0.00 | 0.00 | 0.38 |
| `all true` | single column | 0.02 | 0.02 | 1.42 |
| `any mixed` | single column | 0.00 | 0.00 | 0.39 |
| `any false` | single column | 0.01 | 0.02 | 1.67 |
| `corr spearman` | single column | 178.89 | 206.20 | 1.15 |
| `corr kendall` | single column | 0.78 | 0.72 | 0.92 |
| `corr_with pearson` | single column | 8.37 | 7.25 | 0.87 |
| `covar ddof1` | single column | 8.63 | 6.33 | 0.73 |
| `covar ddof0` | single column | 8.48 | 6.52 | 0.77 |
| `matmul plain` | single column | 0.18 | 1.32 | 7.46 |
| `mode tied` | single column | 4.21 | 13.63 | 3.24 |
| `mode single` | single column | 4.76 | 8.23 | 1.73 |
| `percentiles five` | single column | 8.45 | 9.52 | 1.13 |
| `describe plain` | single column | 20.64 | 9.39 | 0.46 |
| `cumprod plain` | single column | 5.28 | 2.28 | 0.43 |
| `cummax plain` | single column | 5.35 | 2.19 | 0.41 |
| `cummin plain` | single column | 5.32 | 2.17 | 0.41 |
| `cumsum keepnull` | single column | 3.91 | 3.81 | 0.97 |
| `cummax keepnull` | single column | 4.03 | 3.86 | 0.96 |
| `rank lowest` | single column | 111.96 | 182.08 | 1.63 |
| `rank highest` | single column | 109.65 | 159.16 | 1.45 |
| `rank first` | single column | 117.21 | 151.73 | 1.29 |
| `rank dense` | single column | 110.46 | 150.49 | 1.36 |
| `rank descending` | single column | 109.42 | 151.11 | 1.38 |
| `rank percentage` | single column | 113.60 | 159.61 | 1.41 |
| `rank nulls_top` | single column | 75.91 | 113.35 | 1.49 |
| `rank nulls_bottom` | single column | 76.55 | 115.78 | 1.51 |
| `sum cases` | table | 2.57 | 1.00 | 0.39 |
| `sum features` | table | 66.62 | 12.46 | 0.19 |
| `mean cases` | table | 3.82 | 0.99 | 0.26 |
| `mean features` | table | 66.98 | 13.42 | 0.20 |
| `std cases` | table | 8.26 | 2.22 | 0.27 |
| `std features` | table | 88.72 | 16.75 | 0.19 |
| `var cases` | table | 5.85 | 2.26 | 0.39 |
| `var features` | table | 82.31 | 16.43 | 0.20 |
| `min cases` | table | 3.55 | 1.29 | 0.36 |
| `min features` | table | 71.26 | 13.74 | 0.19 |
| `max cases` | table | 3.51 | 1.29 | 0.37 |
| `max features` | table | 70.46 | 13.65 | 0.19 |
| `median cases` | table | 10.29 | 4.02 | 0.39 |
| `median features` | table | 140.23 | 17.15 | 0.12 |
| `count cases` | table | 1.12 | 4.22 | 3.78 |
| `count features` | table | 51.64 | 4.70 | 0.09 |
| `prod cases` | table | 4.72 | 1.36 | 0.29 |
| `prod features` | table | 66.12 | 12.96 | 0.20 |
| `skew cases` | table | 10.80 | 7.31 | 0.68 |
| `kurtosis cases` | table | 11.14 | 6.62 | 0.59 |
| `se cases` | table | 14.94 | 6.04 | 0.40 |
| `se features` | table | 128.04 | 19.74 | 0.15 |
| `std ddof0` | table | 9.73 | 5.90 | 0.61 |
| `var ddof0` | table | 7.42 | 5.84 | 0.79 |
| `sum keepnull` | table | 0.46 | 0.97 | 2.09 |
| `mean keepnull` | table | 0.46 | 0.97 | 2.10 |
| `ndistinct cases` | table | 45.71 | 65.69 | 1.44 |
| `csmax cases` | table | 4.40 | 19.52 | 4.44 |
| `csmin cases` | table | 4.40 | 19.58 | 4.45 |
| `all true` | table | 1.29 | 1.01 | 0.78 |
| `any mixed` | table | 1.23 | 0.03 | 0.03 |
| `corr_with pearson` | table | 43.33 | 137.68 | 3.18 |
| `covar ddof1` | table | 8.17 | 39.66 | 4.85 |
| `covar complete` | table | 6.67 | 39.62 | 5.94 |
| `percentiles five` | table | 18.04 | 20.82 | 1.15 |
| `describe plain` | table | 33.52 | 10.10 | 0.30 |
| `mode single` | table | 11.56 | 17.86 | 1.54 |
| `matmul plain` | table | 19.22 | 26.04 | 1.35 |
| `cumprod plain` | table | 12.99 | 4.66 | 0.36 |
| `cummax plain` | table | 12.77 | 4.05 | 0.32 |
| `cummin plain` | table | 12.75 | 4.01 | 0.31 |
| `cumsum keepnull` | table | 8.02 | 7.16 | 0.89 |
| `rank lowest` | table | 138.31 | 318.09 | 2.30 |
| `rank dense` | table | 137.87 | 277.12 | 2.01 |
| `rank descending` | table | 173.84 | 252.00 | 1.45 |
| `rank percentage` | table | 174.05 | 230.54 | 1.32 |
| `rank nulls_top` | table | 168.41 | 234.62 | 1.39 |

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
| `strip plain` | single column | 18.61 | 1.76 | 0.09 |
| `strip chars` | single column | 21.29 | 4.19 | 0.20 |
| `lstrip plain` | single column | 18.04 | 1.70 | 0.09 |
| `lstrip chars` | single column | 20.71 | 3.82 | 0.18 |
| `rstrip plain` | single column | 18.25 | 1.71 | 0.09 |
| `rstrip chars` | single column | 19.24 | 3.97 | 0.21 |
| `lower plain` | single column | 11.51 | 2.23 | 0.19 |
| `upper plain` | single column | 16.57 | 2.18 | 0.13 |
| `casefold plain` | single column | 11.72 | 2.28 | 0.19 |
| `titlecase plain` | single column | 24.83 | 22.74 | 0.92 |
| `length plain` | single column | 18.07 | 2.12 | 0.12 |
| `starts plain` | single column | 27.99 | 1.64 | 0.06 |
| `ends plain` | single column | 28.66 | 1.74 | 0.06 |
| `has literal` | single column | 18.14 | 1.83 | 0.10 |
| `has ignorecase` | single column | 23.06 | 19.78 | 0.86 |
| `has regex` | single column | 48.09 | 103.70 | 2.16 |
| `count literal` | single column | 40.59 | 41.23 | 1.02 |
| `count regex` | single column | 108.08 | 95.88 | 0.89 |
| `matches search` | single column | 35.43 | 37.56 | 1.06 |
| `matches full` | single column | 37.55 | 13.19 | 0.35 |
| `fullmatch plain` | single column | 56.84 | 64.89 | 1.14 |
| `replace literal` | single column | 22.05 | 6.17 | 0.28 |
| `replace regex` | single column | 126.62 | 124.59 | 0.98 |
| `pad left` | single column | 20.53 | 15.04 | 0.73 |
| `pad right` | single column | 20.49 | 14.05 | 0.69 |
| `pad center` | single column | 21.41 | 16.29 | 0.76 |
| `chars window` | single column | 19.45 | 2.51 | 0.13 |
| `chars tail` | single column | 18.34 | 2.35 | 0.13 |
| `chars step` | single column | 20.03 | 3.93 | 0.20 |
| `normalize nfc` | single column | 33.40 | 12.18 | 0.36 |
| `normalize nfd` | single column | 28.80 | 9.11 | 0.32 |
| `normalize nfkc` | single column | 35.08 | 11.55 | 0.33 |
| `normalize nfkd` | single column | 29.86 | 10.97 | 0.37 |
| `encode base64` | single column | 54.99 | 9.41 | 0.17 |
| `split delimiter` | single column | 139.86 | 31.22 | 0.22 |
| `split limit` | single column | 159.68 | 29.92 | 0.19 |
| `split regex` | single column | 199.93 | 254.56 | 1.27 |
| `partition plain` | single column | 158.65 | 11.74 | 0.07 |
| `extract plain` | single column | 122.83 | 231.69 | 1.89 |
| `findall plain` | single column | 124.79 | 102.42 | 0.82 |
| `indicate plain` | single column | 345.88 | 24.33 | 0.07 |
| `strip plain` | table | 35.69 | 3.44 | 0.10 |
| `lstrip plain` | table | 36.14 | 3.21 | 0.09 |
| `rstrip plain` | table | 36.05 | 3.24 | 0.09 |
| `lower plain` | table | 33.24 | 12.04 | 0.36 |
| `upper plain` | table | 40.38 | 11.19 | 0.28 |
| `casefold plain` | table | 31.79 | 12.05 | 0.38 |
| `titlecase plain` | table | 45.34 | 31.92 | 0.70 |
| `length plain` | table | 48.86 | 3.80 | 0.08 |
| `starts plain` | table | 58.75 | 3.31 | 0.06 |
| `ends plain` | table | 59.36 | 3.51 | 0.06 |
| `has literal` | table | 39.08 | 4.63 | 0.12 |
| `count literal` | table | 92.00 | 56.97 | 0.62 |
| `replace literal` | table | 46.10 | 10.23 | 0.22 |
| `pad left` | table | 48.25 | 29.10 | 0.60 |
| `chars window` | table | 43.78 | 4.91 | 0.11 |
| `normalize nfd` | table | 52.71 | 24.03 | 0.46 |
| `encode base64` | table | 111.86 | 31.71 | 0.28 |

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
| `isnat plain` | single column | 0.26 | 0.66 | 2.55 |
| `valid plain` | single column | 0.52 | 0.47 | 0.90 |
| `year plain` | single column | 6.93 | 1.44 | 0.21 |
| `month plain` | single column | 6.75 | 1.41 | 0.21 |
| `day plain` | single column | 6.97 | 1.52 | 0.22 |
| `hour plain` | single column | 6.81 | 1.43 | 0.21 |
| `minute plain` | single column | 7.23 | 1.41 | 0.19 |
| `second plain` | single column | 7.01 | 1.54 | 0.22 |
| `weekday plain` | single column | 10.02 | 1.97 | 0.20 |
| `yearday plain` | single column | 7.81 | 1.78 | 0.23 |
| `quarter plain` | single column | 7.84 | 1.52 | 0.19 |
| `week plain` | single column | 17.42 | 3.37 | 0.19 |
| `weekend plain` | single column | 11.74 | 1.84 | 0.16 |
| `month_start plain` | single column | 7.66 | 1.79 | 0.23 |
| `month_end plain` | single column | 8.26 | 2.51 | 0.30 |
| `leap plain` | single column | 10.49 | 1.93 | 0.18 |
| `weekday_name plain` | single column | 60.89 | 36.76 | 0.60 |
| `month_name plain` | single column | 54.90 | 35.12 | 0.64 |
| `fmt plain` | single column | 416.59 | 73.39 | 0.18 |
| `iso plain` | single column | 1,392.99 | 194.23 | 0.14 |
| `epoch seconds` | single column | 1.79 | 1.39 | 0.77 |
| `epoch millis` | single column | 3.09 | 1.38 | 0.45 |
| `epoch days` | single column | 1.92 | 1.44 | 0.75 |
| `span days` | single column | 7.39 | 1.54 | 0.21 |
| `span seconds` | single column | 4.44 | 1.65 | 0.37 |
| `floor hour` | single column | 4.62 | 0.78 | 0.17 |
| `ceil hour` | single column | 4.06 | 0.77 | 0.19 |
| `round hour` | single column | 49.31 | 0.94 | 0.02 |
| `floor day` | single column | 4.58 | 0.78 | 0.17 |
| `ceil day` | single column | 4.88 | 0.80 | 0.16 |
| `round day` | single column | 50.85 | 0.92 | 0.02 |
| `date plain` | single column | 6.56 | 0.77 | 0.12 |
| `time plain` | single column | 23.30 | 0.86 | 0.04 |
| `shift days` | single column | 2.35 | 1.56 | 0.66 |
| `shift months` | single column | 21.44 | 3.41 | 0.16 |
| `shift years` | single column | 20.77 | 3.64 | 0.18 |
| `shift hours` | single column | 5.76 | 0.72 | 0.12 |
| `period month` | single column | 32.98 | 1.05 | 0.03 |
| `period year` | single column | 27.17 | 1.06 | 0.04 |
| `tz hour` | single column | 203.57 | 4.58 | 0.02 |
| `tz date` | single column | 2,213.61 | 3.03 | 0.00 |
| `utc hour` | single column | 8.67 | 1.61 | 0.19 |
| `year plain` | table | 14.07 | 2.85 | 0.20 |
| `month plain` | table | 13.81 | 2.87 | 0.21 |
| `weekday plain` | table | 20.13 | 3.97 | 0.20 |
| `floor hour` | table | 8.51 | 1.37 | 0.16 |
| `fmt plain` | table | 382.98 | 98.65 | 0.26 |
| `shift days` | table | 6.49 | 2.86 | 0.44 |
| `epoch seconds` | table | 5.50 | 2.80 | 0.51 |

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
| `isnull plain` | single column | 0.87 | 0.42 | 0.49 |
| `notnull plain` | single column | 1.09 | 0.00 | 0.00 |
| `isnan plain` | single column | 0.87 | 0.33 | 0.38 |
| `notnan plain` | single column | 1.18 | 0.68 | 0.58 |
| `isinf plain` | single column | 0.94 | 0.34 | 0.36 |
| `notinf plain` | single column | 1.00 | 0.72 | 0.71 |
| `isposinf plain` | single column | 1.30 | 1.50 | 1.16 |
| `isneginf plain` | single column | 1.45 | 1.46 | 1.01 |
| `isfinite plain` | single column | 0.87 | 0.43 | 0.49 |
| `invalid plain` | single column | 1.74 | 1.57 | 0.90 |
| `nnull plain` | single column | 0.39 | 0.53 | 1.35 |
| `nnan plain` | single column | 0.35 | 0.51 | 1.44 |
| `nposinf plain` | single column | 1.01 | 1.75 | 1.74 |
| `nneginf plain` | single column | 0.96 | 1.68 | 1.76 |
| `fillnan plain` | single column | 1.70 | 1.33 | 0.78 |
| `fillinf plain` | single column | 1.80 | 1.22 | 0.68 |
| `fillposinf plain` | single column | 2.18 | 2.48 | 1.14 |
| `fillneginf plain` | single column | 2.14 | 2.49 | 1.16 |
| `fillinvalid plain` | single column | 1.97 | 3.76 | 1.91 |
| `dropnan plain` | single column | 2.62 | 7.10 | 2.71 |
| `dropinf plain` | single column | 2.67 | 7.02 | 2.63 |
| `dropposinf plain` | single column | 2.96 | 8.58 | 2.90 |
| `dropneginf plain` | single column | 2.78 | 8.26 | 2.97 |
| `dropinvalid plain` | single column | 4.81 | 8.31 | 1.73 |
| `ffill plain` | single column | 0.76 | 1.09 | 1.43 |
| `ffill limit` | single column | 0.76 | 1.10 | 1.44 |
| `bfill plain` | single column | 1.26 | 1.20 | 0.95 |
| `bfill limit` | single column | 1.25 | 1.36 | 1.09 |
| `interp plain` | single column | 23.24 | 5.05 | 0.22 |
| `interp limit` | single column | 28.65 | 4.63 | 0.16 |
| `ffill run` | single column | 1.28 | 1.18 | 0.92 |
| `ffill run_limit` | single column | 1.41 | 1.13 | 0.80 |
| `bfill run` | single column | 1.31 | 1.14 | 0.87 |
| `bfill run_limit` | single column | 1.30 | 1.10 | 0.84 |
| `interp run` | single column | 22.50 | 4.87 | 0.22 |
| `interp run_limit` | single column | 33.17 | 3.89 | 0.12 |
| `replace number` | single column | 2.12 | 1.04 | 0.49 |
| `put shelf` | single column | 1.55 | 0.68 | 0.44 |
| `put scalar` | single column | 1.53 | 0.41 | 0.27 |
| `put null` | single column | 1.31 | 0.58 | 0.44 |
| `duplicated first` | single column | 5.95 | 2.66 | 0.45 |
| `duplicated last` | single column | 5.42 | 2.79 | 0.52 |
| `repeated plain` | single column | 5.09 | 2.23 | 0.44 |
| `distinct plain` | single column | 5.31 | 1.58 | 0.30 |
| `freq plain` | single column | 4.64 | 1.90 | 0.41 |
| `take plain` | single column | 0.29 | 0.38 | 1.32 |
| `head plain` | single column | 0.01 | 0.00 | 0.05 |
| `tail plain` | single column | 0.01 | 0.00 | 0.06 |
| `slice plain` | single column | 0.01 | 0.00 | 0.06 |
| `view plain` | single column | 0.01 | 0.00 | 0.05 |
| `top plain` | single column | 9.01 | 5.22 | 0.58 |
| `bottom plain` | single column | 7.60 | 4.98 | 0.65 |
| `isnull plain` | table | 2.00 | 0.73 | 0.37 |
| `notnull plain` | table | 1.94 | 0.01 | 0.01 |
| `isnan plain` | table | 1.45 | 0.68 | 0.47 |
| `notnan plain` | table | 1.79 | 1.45 | 0.81 |
| `isinf plain` | table | 1.18 | 0.70 | 0.59 |
| `notinf plain` | table | 2.53 | 1.49 | 0.59 |
| `isposinf plain` | table | 3.98 | 3.08 | 0.77 |
| `isneginf plain` | table | 3.60 | 3.18 | 0.88 |
| `invalid plain` | table | 3.11 | 3.15 | 1.01 |
| `fillnan plain` | table | 2.44 | 2.25 | 0.92 |
| `fillinf plain` | table | 2.40 | 2.43 | 1.01 |
| `fillposinf plain` | table | 2.87 | 4.99 | 1.73 |
| `fillneginf plain` | table | 3.20 | 5.30 | 1.65 |
| `fillinvalid plain` | table | 3.33 | 6.31 | 1.89 |
| `fillnull features` | table | 2.76 | 1.07 | 0.39 |
| `dropnan any` | table | 4.16 | 6.03 | 1.45 |
| `dropnan all` | table | 4.69 | 6.68 | 1.42 |
| `dropinf any` | table | 4.60 | 6.71 | 1.46 |
| `dropposinf any` | table | 5.92 | 8.73 | 1.48 |
| `dropneginf any` | table | 5.42 | 8.96 | 1.65 |
| `dropinvalid any` | table | 5.23 | 11.92 | 2.28 |
| `dropnull all` | table | 1.22 | 5.63 | 4.62 |
| `dropnull threshold` | table | 54.94 | 11.59 | 0.21 |
| `dropnull subset` | table | 5.58 | 7.85 | 1.41 |
| `ffill plain` | table | 3.95 | 1.49 | 0.38 |
| `ffill limit` | table | 3.94 | 1.47 | 0.37 |
| `bfill plain` | table | 3.88 | 1.52 | 0.39 |
| `bfill limit` | table | 3.88 | 1.51 | 0.39 |
| `interp plain` | table | 24.19 | 7.51 | 0.31 |
| `interp limit` | table | 28.65 | 7.51 | 0.26 |
| `replace number` | table | 2.27 | 1.00 | 0.44 |
| `mask plain` | table | 4.04 | 2.67 | 0.66 |
| `put shelf` | table | 10.65 | 6.16 | 0.58 |
| `put scalar` | table | 3.18 | 5.66 | 1.78 |
| `drop_duplicates first` | table | 4.18 | 3.21 | 0.77 |
| `drop_duplicates last` | table | 4.07 | 3.20 | 0.79 |
| `duplicated first` | table | 5.21 | 2.42 | 0.46 |
| `duplicated last` | table | 4.88 | 2.39 | 0.49 |
| `repeated plain` | table | 5.41 | 2.39 | 0.44 |
| `freq plain` | table | 9.26 | 3.19 | 0.35 |
| `take plain` | table | 0.43 | 1.71 | 4.01 |
| `head plain` | table | 0.03 | 0.00 | 0.15 |
| `tail plain` | table | 0.02 | 0.00 | 0.12 |
| `slice plain` | table | 0.02 | 0.00 | 0.09 |
| `view plain` | table | 0.02 | 0.01 | 0.24 |
| `top plain` | table | 12.04 | 5.22 | 0.43 |
| `bottom plain` | table | 10.67 | 4.96 | 0.46 |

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
| `count plain` | table | 10.13 | 5.82 | 0.57 |
| `ndistinct plain` | table | 99.11 | 118.29 | 1.19 |
| `sum plain` | table | 11.03 | 4.26 | 0.39 |
| `mean plain` | table | 11.05 | 4.26 | 0.39 |
| `median plain` | table | 30.88 | 27.16 | 0.88 |
| `min plain` | table | 11.32 | 4.74 | 0.42 |
| `max plain` | table | 10.67 | 4.85 | 0.45 |
| `std plain` | table | 10.93 | 5.60 | 0.51 |
| `var plain` | table | 10.40 | 5.79 | 0.56 |
| `mode plain` | table | 54.34 | 23.07 | 0.42 |
| `mode_ties plain` | table | 28.14 | 8.50 | 0.30 |
| `sum two_keys` | table | 29.22 | 17.92 | 0.61 |
| `mean sorted` | table | 10.52 | 4.71 | 0.45 |
| `sum keepnull` | table | 15.18 | 8.26 | 0.54 |
| `sum dropnull` | table | 10.52 | 10.04 | 0.95 |
| `agg specs` | table | 13.72 | 5.98 | 0.44 |
| `transform specs` | table | 20.38 | 48.06 | 2.36 |
| `filter groups` | table | 25.72 | 10.47 | 0.41 |
| `count plain` | single column | 7.64 | 5.92 | 0.78 |
| `ndistinct plain` | single column | 58.52 | 100.51 | 1.72 |
| `sum plain` | single column | 9.51 | 3.41 | 0.36 |
| `mean plain` | single column | 9.60 | 3.39 | 0.35 |
| `median plain` | single column | 20.80 | 25.21 | 1.21 |
| `min plain` | single column | 9.28 | 3.49 | 0.38 |
| `max plain` | single column | 9.46 | 3.59 | 0.38 |
| `std plain` | single column | 9.52 | 3.88 | 0.41 |
| `var plain` | single column | 9.55 | 3.80 | 0.40 |
| `mode plain` | single column | 54.71 | 22.83 | 0.42 |
| `agg specs` | single column | 10.88 | 4.37 | 0.40 |
| `transform op` | single column | 10.27 | 41.73 | 4.06 |
| `transform specs` | single column | 20.82 | 44.83 | 2.15 |
| `filter groups` | single column | 13.49 | 8.50 | 0.63 |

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
| `arrange plain` | single column | 92.20 | 30.70 | 0.33 |
| `arrange descending` | single column | 91.76 | 31.54 | 0.34 |
| `arrange ties` | single column | 158.78 | 80.11 | 0.50 |
| `arrange ties_descending` | single column | 150.66 | 77.03 | 0.51 |
| `arrange nulls_last` | single column | 78.23 | 40.21 | 0.51 |
| `arrange nulls_first` | single column | 77.20 | 39.83 | 0.52 |
| `arrange descending_nulls_last` | single column | 80.64 | 44.89 | 0.56 |
| `arrange descending_nulls_first` | single column | 79.27 | 42.75 | 0.54 |
| `arrange text` | single column | 117.04 | 58.63 | 0.50 |
| `arrange text_descending` | single column | 111.82 | 61.11 | 0.55 |
| `order plain` | single column | 100.11 | 46.57 | 0.47 |
| `order ties` | single column | 163.55 | 70.30 | 0.43 |
| `order nulls_first` | single column | 81.50 | 57.96 | 0.71 |
| `order two_keys` | single column | 299.97 | 113.29 | 0.38 |
| `sort plain` | table | 98.83 | 75.08 | 0.76 |
| `sort descending` | table | 99.71 | 73.73 | 0.74 |
| `sort ties` | table | 158.05 | 98.35 | 0.62 |
| `sort ties_descending` | table | 170.80 | 97.55 | 0.57 |
| `sort nulls_last` | table | 82.57 | 80.69 | 0.98 |
| `sort ascending` | table | 97.90 | 74.43 | 0.76 |
| `sort nulls_first` | table | 82.83 | 73.99 | 0.89 |
| `sort descending_nulls_first` | table | 85.31 | 83.71 | 0.98 |
| `sort two_keys` | table | 285.75 | 141.64 | 0.50 |
| `sort two_keys_descending` | table | 286.37 | 144.15 | 0.50 |
| `sort then` | table | 282.76 | 144.81 | 0.51 |
| `sort then_descending` | table | 280.20 | 143.12 | 0.51 |
| `sort head` | table | 92.57 | 17.02 | 0.18 |
| `sort tail` | table | 95.22 | 17.49 | 0.18 |
| `sort two_keys_head` | table | 280.78 | 18.28 | 0.07 |
| `arrange frame` | table | 95.42 | 73.37 | 0.77 |
| `arrange frame_two` | table | 278.52 | 141.62 | 0.51 |
| `arrange frame_specs` | table | 281.90 | 138.20 | 0.49 |
| `arrange frame_nulls_first` | table | 74.39 | 68.57 | 0.92 |
| `sort text` | table | 98.35 | 65.26 | 0.66 |
| `sort text_descending` | table | 99.52 | 70.49 | 0.71 |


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
| core | frame | `filter` | 127.1 | 0.85 | 848.00 | 4.36 |
| core | series | `shift` | 15.3 | 0.29 | 13.00 | 0.22 |
| core | frame | `shift` | 16.7 | 0.27 | 36.00 | 0.41 |
| core | series | `quantile` | 20.8 | 0.90 | 190.60 | 6.58 |
| core | frame | `sum` | 12.2 | 0.45 | 31.30 | 1.04 |
| core | frame | `drop_duplicates` | 14.1 | 0.77 | 68.60 | 3.22 |
| reductions | series | `any__mixed` | 814.8 | 0.39 | 2.20 | 0.00 |
| reductions | series | `all__mixed` | 758.6 | 0.38 | 2.20 | 0.00 |
| reductions | series | `any__false` | 141.9 | 1.67 | 2.20 | 0.02 |
| reductions | series | `all__true` | 119.6 | 1.42 | 2.20 | 0.02 |
| reductions | frame | `sum__keepnull` | 29.3 | 2.09 | 17.30 | 0.97 |
| reductions | frame | `mean__keepnull` | 33.3 | 2.10 | 17.30 | 0.97 |
| reductions | series | `percentiles__five` | 18.1 | 1.13 | 175.50 | 9.52 |
| reductions | frame | `percentiles__five` | 17.2 | 1.15 | 349.00 | 20.82 |
| missing | frame | `mask__plain` | 83.1 | 0.66 | 524.90 | 2.67 |
| missing | frame | `put__scalar` | 123.3 | 1.78 | 543.90 | 5.66 |
| missing | frame | `put__shelf` | 41.3 | 0.58 | 544.00 | 6.16 |
| missing | frame | `dropinvalid__any` | 71.2 | 2.28 | 566.40 | 11.92 |
| missing | frame | `slice__plain` | 588.5 | 0.09 | 15.30 | 0.00 |
| missing | series | `nnull__plain` | 10.6 | 1.35 | 5.40 | 0.53 |
| core | series | `diff` | 17.3 | 1.58 | 15.62 | 1.24 |
| reductions | series | `csmax__plain` | 18.7 | 1.69 | 16.21 | 1.40 |
| reductions | series | `csmin__plain` | 18.6 | 1.72 | 15.66 | 1.40 |
| core | series | `nunique` | 7.4 | 0.39 | 26.57 | 1.30 |
| core | series | `max` | 5.4 | 0.66 | 10.26 | 1.14 |
| core | series | `min` | 5.2 | 0.64 | 10.22 | 1.10 |
| core | series | `median` | 4.7 | 0.69 | 30.01 | 4.14 |
| missing | frame | `dropnull__all` | 12.8 | 4.62 | 18.26 | 5.63 |
| missing | series | `distinct__plain` | 5.7 | 0.30 | 30.84 | 1.58 |
| missing | series | `freq__plain` | 6.8 | 0.41 | 31.20 | 1.90 |
| text | series | `lower__plain` | 4.8 | 0.19 | 56.81 | 2.23 |
| text | series | `upper__plain` | 3.4 | 0.13 | 56.93 | 2.18 |
| text | series | `casefold__plain` | 4.8 | 0.19 | 57.49 | 2.28 |
| text | series | `chars__tail` | 4.8 | 0.13 | 87.61 | 2.35 |
| text | series | `chars__window` | 4.5 | 0.13 | 88.73 | 2.51 |
| text | series | `count__literal` | 5.1 | 1.02 | 203.68 | 41.23 |
| text | series | `matches__search` | 5.4 | 1.06 | 190.22 | 37.56 |
| missing | series | `top__plain` | 4.1 | 0.58 | 30.03 | 5.22 |
| missing | series | `bottom__plain` | 4.4 | 0.65 | 29.84 | 4.98 |
| missing | frame | `isnan__plain` | 5.3 | 0.47 | 6.78 | 0.68 |
| reductions | series | `corr__kendall` | 14.2 | 0.92 | 20.64 | 0.72 |
| group | frame | `sum__keepnull` | 7.2 | 0.54 | 103.28 | 8.26 |
| group | series | `transform__op` | 4.2 | 4.06 | 39.63 | 41.73 |
| group | frame | `transform__specs` | 4.0 | 2.36 | 75.44 | 48.06 |
| missing | series | `ffill__plain` | 3.2 | 1.43 | 4.02 | 1.09 |
| missing | series | `bfill__plain` | 4.6 | 0.95 | 3.90 | 1.20 |
| reductions | frame | `all__true` | 7.0 | 0.78 | 8.80 | 1.01 |
| reductions | frame | `any__mixed` | 6.3 | 0.03 | 7.46 | 0.03 |
| reductions | frame | `describe__plain` | 5.2 | 0.30 | 174.91 | 10.10 |
| reductions | series | `describe__plain` | 4.2 | 0.46 | 87.64 | 9.39 |
| elementwise | series | `pow__scalar` | 5.2 | 0.57 | 12.65 | 1.20 |
| elementwise | frame | `pow__scalar` | 6.8 | 1.08 | 22.57 | 3.51 |
| missing | frame | `top__plain` | 5.7 | 0.43 | 65.80 | 5.22 |
| missing | frame | `bottom__plain` | 6.1 | 0.46 | 66.31 | 4.96 |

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
