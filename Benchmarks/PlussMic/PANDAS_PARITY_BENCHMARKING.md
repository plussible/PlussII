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
PlussMic was faster in 275 calls, up to two times slower in 73, and more than two times slower in 114. The widest gap is
`fmt plain` on a table, at 341325.4 times the pandas time, so it is the first call to examine.
The slowest ten calls are `fmt plain` (341325.4 times), `csmax plain` (18.7 times), `csmin plain` (18.6 times), `diff` (17.3 times), `corr kendall` (14.2 times), `dropnull all` (12.8 times), `ndistinct keepnull` (10.2 times), `ndistinct dropnull` (9.0 times), `ndistinct cases` (8.9 times), `matmul plain` (8.5 times).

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
| `sum` | table | 1 | 3.0e-08 | 7.7e-16 | agree |
| `mean` | table | 1 | 2.8e-14 | 7.4e-16 | agree |
| `std` | table | 1 | 5.7e-14 | 7.5e-16 | agree |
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
| `sum` | single column | 1.72 | 2.62 | 1.52 |
| `mean` | single column | 2.09 | 2.51 | 1.20 |
| `std` | single column | 5.45 | 3.10 | 0.57 |
| `var` | single column | 3.95 | 3.10 | 0.78 |
| `min` | single column | 1.96 | 10.22 | 5.22 |
| `max` | single column | 1.92 | 10.26 | 5.35 |
| `median` | single column | 6.33 | 30.01 | 4.74 |
| `nunique` | single column | 3.60 | 26.57 | 7.37 |
| `corr` | single column | 8.78 | 8.71 | 0.99 |
| `cumsum` | single column | 5.82 | 2.13 | 0.37 |
| `shift` | single column | 0.85 | 0.19 | 0.22 |
| `diff` | single column | 0.91 | 15.62 | 17.25 |
| `abs` | single column | 0.88 | 0.12 | 0.14 |
| `add` | single column | 0.93 | 0.34 | 0.37 |
| `mul_scalar` | single column | 0.90 | 0.14 | 0.16 |
| `clip` | single column | 5.28 | 0.78 | 0.15 |
| `fillna` | single column | 1.73 | 1.11 | 0.64 |
| `dropna` | single column | 2.62 | 8.27 | 3.15 |
| `filter` | single column | 2.30 | 2.93 | 1.28 |
| `sort` | single column | 82.64 | 44.15 | 0.53 |
| `rank` | single column | 84.18 | 114.11 | 1.36 |
| `quantile` | single column | 7.55 | 38.68 | 5.12 |
| `rolling_mean` | single column | 11.07 | 21.69 | 1.96 |
| `ewm_mean` | single column | 7.03 | 34.96 | 4.97 |
| `sum` | table | 2.26 | 3.55 | 1.57 |
| `mean` | table | 4.02 | 3.53 | 0.88 |
| `std` | table | 9.18 | 4.97 | 0.54 |
| `corr` | table | 7.92 | 25.78 | 3.25 |
| `group_sum` | table | 10.89 | 4.47 | 0.41 |
| `group_mean` | table | 11.00 | 4.48 | 0.41 |
| `group_count` | table | 9.65 | 6.08 | 0.63 |
| `sort` | table | 96.61 | 90.92 | 0.94 |
| `filter` | table | 5.39 | 10.07 | 1.87 |
| `merge` | table | 29.51 | 75.11 | 2.55 |
| `dropna` | table | 10.69 | 18.21 | 1.70 |
| `fillna` | table | 5.95 | 2.10 | 0.35 |
| `cumsum` | table | 12.57 | 4.51 | 0.36 |
| `shift` | table | 1.62 | 0.46 | 0.28 |
| `rank` | table | 182.38 | 248.13 | 1.36 |
| `drop_duplicates` | table | 4.29 | 30.60 | 7.13 |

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
| `add scalar` | single column | 0.77 | 0.21 | 0.27 |
| `add scalar` | table | 0.57 | 0.48 | 0.84 |
| `sub scalar` | single column | 0.78 | 0.15 | 0.19 |
| `sub scalar` | table | 0.58 | 0.65 | 1.12 |
| `mul scalar` | single column | 0.74 | 0.17 | 0.23 |
| `mul scalar` | table | 0.57 | 0.50 | 0.88 |
| `div scalar` | single column | 0.85 | 0.16 | 0.19 |
| `div scalar` | table | 0.57 | 0.49 | 0.86 |
| `truediv scalar` | single column | 0.74 | 0.16 | 0.21 |
| `truediv scalar` | table | 0.64 | 0.39 | 0.61 |
| `floordiv scalar` | single column | 11.42 | 0.85 | 0.07 |
| `floordiv scalar` | table | 21.67 | 1.73 | 0.08 |
| `mod scalar` | single column | 11.98 | 3.69 | 0.31 |
| `mod scalar` | table | 27.41 | 4.43 | 0.16 |
| `pow scalar` | single column | 2.45 | 12.65 | 5.16 |
| `pow scalar` | table | 3.32 | 22.57 | 6.80 |
| `radd scalar` | single column | 0.91 | 0.48 | 0.53 |
| `radd scalar` | table | 0.65 | 0.86 | 1.33 |
| `rsub scalar` | single column | 0.87 | 0.48 | 0.55 |
| `rsub scalar` | table | 0.62 | 0.85 | 1.38 |
| `rmul scalar` | single column | 1.18 | 0.47 | 0.40 |
| `rmul scalar` | table | 0.73 | 0.86 | 1.18 |
| `rdiv scalar` | single column | 1.02 | 0.61 | 0.59 |
| `rdiv scalar` | table | 0.74 | 0.87 | 1.18 |
| `rtruediv scalar` | single column | 1.03 | 0.58 | 0.56 |
| `rtruediv scalar` | table | 0.63 | 0.90 | 1.43 |
| `rfloordiv scalar` | single column | 9.00 | 0.94 | 0.10 |
| `rfloordiv scalar` | table | 15.39 | 1.79 | 0.12 |
| `rmod scalar` | single column | 4.45 | 0.83 | 0.19 |
| `rmod scalar` | table | 7.78 | 1.60 | 0.21 |
| `rpow scalar` | single column | 8.39 | 11.43 | 1.36 |
| `rpow scalar` | table | 15.92 | 22.46 | 1.41 |
| `add shelf` | single column | 0.82 | 0.41 | 0.50 |
| `sub shelf` | single column | 0.81 | 0.34 | 0.42 |
| `mul shelf` | single column | 0.90 | 0.34 | 0.38 |
| `div shelf` | single column | 0.81 | 0.32 | 0.40 |
| `truediv shelf` | single column | 0.78 | 0.34 | 0.43 |
| `floordiv shelf` | single column | 9.82 | 0.59 | 0.06 |
| `mod shelf` | single column | 10.20 | 1.84 | 0.18 |
| `pow shelf` | single column | 11.25 | 11.59 | 1.03 |
| `add frame` | table | 0.65 | 0.97 | 1.49 |
| `sub frame` | table | 0.94 | 0.95 | 1.00 |
| `mul frame` | table | 0.62 | 0.94 | 1.52 |
| `div frame` | table | 0.76 | 0.97 | 1.27 |
| `eq scalar` | single column | 1.17 | 0.47 | 0.40 |
| `eq scalar` | table | 2.96 | 0.83 | 0.28 |
| `ne scalar` | single column | 1.13 | 0.42 | 0.37 |
| `ne scalar` | table | 2.59 | 0.84 | 0.33 |
| `lt scalar` | single column | 1.30 | 0.48 | 0.37 |
| `lt scalar` | table | 3.01 | 0.85 | 0.28 |
| `le scalar` | single column | 1.29 | 0.47 | 0.36 |
| `le scalar` | table | 2.58 | 0.85 | 0.33 |
| `gt scalar` | single column | 1.11 | 0.47 | 0.42 |
| `gt scalar` | table | 2.40 | 0.82 | 0.34 |
| `ge scalar` | single column | 1.14 | 0.47 | 0.41 |
| `ge scalar` | table | 2.43 | 0.84 | 0.35 |
| `compare scalar` | single column | 1.12 | 0.47 | 0.41 |
| `compare scalar` | table | 2.60 | 0.83 | 0.32 |
| `lt nonstrict` | table | 1.60 | 0.82 | 0.51 |
| `gt nonstrict` | table | 1.72 | 0.85 | 0.49 |
| `lt shelf` | single column | 1.95 | 0.44 | 0.22 |
| `ge shelf` | single column | 2.04 | 0.36 | 0.18 |
| `eq shelf` | single column | 1.49 | 0.16 | 0.11 |
| `ne shelf` | single column | 1.13 | 0.16 | 0.14 |
| `le shelf` | single column | 1.23 | 0.15 | 0.13 |
| `gt shelf` | single column | 1.21 | 0.16 | 0.13 |
| `lt missing` | single column | 1.12 | 0.49 | 0.44 |
| `eq missing` | single column | 1.19 | 0.64 | 0.54 |
| `ne missing` | single column | 1.18 | 0.65 | 0.55 |
| `land shelf` | single column | 1.53 | 0.48 | 0.31 |
| `land frame` | table | 2.94 | 1.21 | 0.41 |
| `lor shelf` | single column | 1.01 | 0.41 | 0.41 |
| `lor frame` | table | 2.52 | 1.29 | 0.51 |
| `lxor shelf` | single column | 1.19 | 0.48 | 0.40 |
| `lxor frame` | table | 2.11 | 1.25 | 0.59 |
| `rand shelf` | single column | 0.86 | 0.41 | 0.48 |
| `rand frame` | table | 1.96 | 1.33 | 0.68 |
| `ror shelf` | single column | 1.06 | 0.46 | 0.43 |
| `ror frame` | table | 2.22 | 1.25 | 0.56 |
| `rxor shelf` | single column | 0.99 | 0.51 | 0.51 |
| `rxor frame` | table | 1.80 | 1.24 | 0.69 |
| `abs plain` | single column | 0.71 | 0.13 | 0.18 |
| `abs plain` | table | 1.47 | 0.27 | 0.18 |
| `exp plain` | single column | 3.09 | 1.52 | 0.49 |
| `exp plain` | table | 6.29 | 2.97 | 0.47 |
| `log plain` | single column | 3.39 | 1.50 | 0.44 |
| `log plain` | table | 6.78 | 3.02 | 0.45 |
| `clip plain` | single column | 6.49 | 0.82 | 0.13 |
| `clip plain` | table | 8.54 | 1.68 | 0.20 |
| `round zero` | single column | 0.71 | 0.22 | 0.30 |
| `round zero` | table | 1.58 | 0.52 | 0.33 |
| `round two` | single column | 1.06 | 0.59 | 0.55 |
| `round two` | table | 2.18 | 1.06 | 0.49 |
| `round negative` | single column | 1.04 | 0.61 | 0.58 |
| `between open` | single column | 2.02 | 2.21 | 1.09 |
| `between closed` | single column | 2.00 | 2.62 | 1.31 |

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
| `sum cases` | table | 2 | 3.0e-08 | 7.7e-16 | agree |
| `sum features` | table | 1000000 | 0 | 0 | agree |
| `mean cases` | table | 2 | 2.8e-14 | 7.4e-16 | agree |
| `mean features` | table | 1000000 | 0 | 0 | agree |
| `std cases` | table | 2 | 5.7e-14 | 7.5e-16 | agree |
| `std features` | table | 1000000 | 0 | 0 | agree |
| `var cases` | table | 2 | 7.3e-12 | 1.3e-15 | agree |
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
| `sum keepnull` | table | 2 | 4.7e-09 | 7.7e-16 | agree |
| `mean keepnull` | table | 2 | 4.4e-15 | 7.4e-16 | agree |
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
| `prod plain` | single column | 2.38 | 1.35 | 0.57 |
| `skew plain` | single column | 5.74 | 4.13 | 0.72 |
| `kurtosis plain` | single column | 6.15 | 3.64 | 0.59 |
| `se mean` | single column | 7.86 | 3.36 | 0.43 |
| `std population` | single column | 5.31 | 3.16 | 0.59 |
| `var population` | single column | 3.72 | 3.16 | 0.85 |
| `std ddof2` | single column | 5.18 | 3.24 | 0.63 |
| `var ddof2` | single column | 3.86 | 3.31 | 0.86 |
| `count values` | single column | 0.39 | 2.45 | 6.30 |
| `count bool` | single column | 0.21 | 0.16 | 0.74 |
| `ndistinct dropnull` | single column | 22.95 | 207.61 | 9.05 |
| `ndistinct keepnull` | single column | 21.22 | 217.02 | 10.23 |
| `csmax plain` | single column | 0.86 | 16.21 | 18.75 |
| `csmin plain` | single column | 0.84 | 15.66 | 18.61 |
| `all mixed` | single column | 0.00 | 0.00 | 0.35 |
| `all true` | single column | 0.02 | 0.02 | 1.39 |
| `any mixed` | single column | 0.00 | 0.00 | 0.39 |
| `any false` | single column | 0.01 | 0.02 | 1.63 |
| `corr spearman` | single column | 187.27 | 202.85 | 1.08 |
| `corr kendall` | single column | 1.45 | 20.64 | 14.20 |
| `corr_with pearson` | single column | 8.14 | 6.65 | 0.82 |
| `covar ddof1` | single column | 8.46 | 6.38 | 0.75 |
| `covar ddof0` | single column | 8.34 | 6.41 | 0.77 |
| `matmul plain` | single column | 0.15 | 1.28 | 8.51 |
| `mode tied` | single column | 4.13 | 12.50 | 3.03 |
| `mode single` | single column | 5.06 | 7.93 | 1.57 |
| `percentiles five` | single column | 8.74 | 34.46 | 3.94 |
| `describe plain` | single column | 20.74 | 87.64 | 4.23 |
| `cumprod plain` | single column | 5.19 | 2.25 | 0.43 |
| `cummax plain` | single column | 5.60 | 2.23 | 0.40 |
| `cummin plain` | single column | 5.59 | 2.34 | 0.42 |
| `cumsum keepnull` | single column | 4.03 | 3.89 | 0.97 |
| `cummax keepnull` | single column | 4.03 | 3.92 | 0.97 |
| `rank lowest` | single column | 148.71 | 160.76 | 1.08 |
| `rank highest` | single column | 161.64 | 165.65 | 1.02 |
| `rank first` | single column | 160.52 | 154.83 | 0.96 |
| `rank dense` | single column | 139.29 | 149.51 | 1.07 |
| `rank descending` | single column | 137.51 | 149.69 | 1.09 |
| `rank percentage` | single column | 135.67 | 149.40 | 1.10 |
| `rank nulls_top` | single column | 76.20 | 112.37 | 1.47 |
| `rank nulls_bottom` | single column | 76.37 | 114.66 | 1.50 |
| `sum cases` | table | 2.40 | 3.54 | 1.48 |
| `sum features` | table | 66.38 | 12.61 | 0.19 |
| `mean cases` | table | 3.81 | 3.84 | 1.01 |
| `mean features` | table | 69.09 | 14.44 | 0.21 |
| `std cases` | table | 8.38 | 5.24 | 0.63 |
| `std features` | table | 89.92 | 17.92 | 0.20 |
| `var cases` | table | 6.75 | 4.92 | 0.73 |
| `var features` | table | 83.04 | 17.42 | 0.21 |
| `min cases` | table | 3.56 | 7.03 | 1.98 |
| `min features` | table | 71.47 | 13.79 | 0.19 |
| `max cases` | table | 3.51 | 7.06 | 2.01 |
| `max features` | table | 71.79 | 13.73 | 0.19 |
| `median cases` | table | 10.78 | 67.46 | 6.26 |
| `median features` | table | 139.28 | 17.55 | 0.13 |
| `count cases` | table | 1.13 | 4.35 | 3.85 |
| `count features` | table | 51.89 | 4.83 | 0.09 |
| `prod cases` | table | 4.76 | 5.92 | 1.25 |
| `prod features` | table | 66.43 | 13.30 | 0.20 |
| `skew cases` | table | 10.57 | 7.48 | 0.71 |
| `kurtosis cases` | table | 11.27 | 6.78 | 0.60 |
| `se cases` | table | 14.32 | 6.17 | 0.43 |
| `se features` | table | 126.49 | 21.67 | 0.17 |
| `std ddof0` | table | 9.78 | 6.50 | 0.66 |
| `var ddof0` | table | 7.20 | 6.30 | 0.88 |
| `sum keepnull` | table | 0.46 | 3.58 | 7.78 |
| `mean keepnull` | table | 0.46 | 3.55 | 7.66 |
| `ndistinct cases` | table | 54.00 | 482.67 | 8.94 |
| `csmax cases` | table | 4.46 | 19.95 | 4.48 |
| `csmin cases` | table | 4.26 | 19.78 | 4.65 |
| `all true` | table | 1.25 | 8.80 | 7.02 |
| `any mixed` | table | 1.19 | 7.46 | 6.26 |
| `corr_with pearson` | table | 45.12 | 141.84 | 3.14 |
| `covar ddof1` | table | 8.67 | 42.58 | 4.91 |
| `covar complete` | table | 6.82 | 50.12 | 7.35 |
| `percentiles five` | table | 18.03 | 61.86 | 3.43 |
| `describe plain` | table | 33.71 | 174.91 | 5.19 |
| `mode single` | table | 11.75 | 18.47 | 1.57 |
| `matmul plain` | table | 18.36 | 33.26 | 1.81 |
| `cumprod plain` | table | 12.92 | 4.70 | 0.36 |
| `cummax plain` | table | 12.71 | 4.07 | 0.32 |
| `cummin plain` | table | 12.64 | 3.99 | 0.32 |
| `cumsum keepnull` | table | 7.94 | 8.06 | 1.01 |
| `rank lowest` | table | 141.07 | 303.62 | 2.15 |
| `rank dense` | table | 138.00 | 293.65 | 2.13 |
| `rank descending` | table | 175.88 | 260.03 | 1.48 |
| `rank percentage` | table | 174.16 | 233.91 | 1.34 |
| `rank nulls_top` | table | 171.33 | 237.35 | 1.39 |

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
| `strip plain` | single column | 19.27 | 3.76 | 0.20 |
| `strip chars` | single column | 21.44 | 4.28 | 0.20 |
| `lstrip plain` | single column | 18.28 | 3.62 | 0.20 |
| `lstrip chars` | single column | 20.41 | 4.04 | 0.20 |
| `rstrip plain` | single column | 18.59 | 3.57 | 0.19 |
| `rstrip chars` | single column | 19.57 | 4.11 | 0.21 |
| `lower plain` | single column | 11.95 | 56.81 | 4.75 |
| `upper plain` | single column | 16.51 | 56.93 | 3.45 |
| `casefold plain` | single column | 11.90 | 57.49 | 4.83 |
| `titlecase plain` | single column | 25.05 | 81.94 | 3.27 |
| `length plain` | single column | 17.81 | 2.12 | 0.12 |
| `starts plain` | single column | 28.12 | 1.65 | 0.06 |
| `ends plain` | single column | 28.46 | 1.67 | 0.06 |
| `has literal` | single column | 19.19 | 1.86 | 0.10 |
| `has ignorecase` | single column | 23.04 | 19.04 | 0.83 |
| `has regex` | single column | 48.27 | 102.72 | 2.13 |
| `count literal` | single column | 39.64 | 203.68 | 5.14 |
| `count regex` | single column | 108.71 | 408.49 | 3.76 |
| `matches search` | single column | 35.13 | 190.22 | 5.42 |
| `matches full` | single column | 37.76 | 44.64 | 1.18 |
| `fullmatch plain` | single column | 56.93 | 220.36 | 3.87 |
| `replace literal` | single column | 21.91 | 6.08 | 0.28 |
| `replace regex` | single column | 127.25 | 420.39 | 3.30 |
| `pad left` | single column | 20.90 | 15.28 | 0.73 |
| `pad right` | single column | 21.04 | 14.28 | 0.68 |
| `pad center` | single column | 21.68 | 16.48 | 0.76 |
| `chars window` | single column | 19.72 | 88.73 | 4.50 |
| `chars tail` | single column | 18.14 | 87.61 | 4.83 |
| `chars step` | single column | 20.11 | 87.53 | 4.35 |
| `normalize nfc` | single column | 33.09 | 35.52 | 1.07 |
| `normalize nfd` | single column | 28.91 | 29.51 | 1.02 |
| `normalize nfkc` | single column | 35.53 | 36.78 | 1.04 |
| `normalize nfkd` | single column | 29.90 | 29.90 | 1.00 |
| `encode base64` | single column | 55.68 | 9.49 | 0.17 |
| `split delimiter` | single column | 142.32 | 35.15 | 0.25 |
| `split limit` | single column | 160.52 | 34.70 | 0.22 |
| `split regex` | single column | 199.48 | 268.10 | 1.34 |
| `partition plain` | single column | 161.87 | 13.68 | 0.08 |
| `extract plain` | single column | 121.13 | 226.85 | 1.87 |
| `findall plain` | single column | 125.99 | 425.66 | 3.38 |
| `indicate plain` | single column | 356.80 | 27.74 | 0.08 |
| `strip plain` | table | 35.77 | 6.63 | 0.19 |
| `lstrip plain` | table | 36.11 | 6.35 | 0.18 |
| `rstrip plain` | table | 35.26 | 6.26 | 0.18 |
| `lower plain` | table | 33.35 | 89.74 | 2.69 |
| `upper plain` | table | 39.28 | 82.00 | 2.09 |
| `casefold plain` | table | 31.15 | 82.56 | 2.65 |
| `titlecase plain` | table | 44.87 | 114.79 | 2.56 |
| `length plain` | table | 46.81 | 3.83 | 0.08 |
| `starts plain` | table | 57.81 | 3.35 | 0.06 |
| `ends plain` | table | 57.76 | 3.43 | 0.06 |
| `has literal` | table | 38.07 | 4.73 | 0.12 |
| `count literal` | table | 92.05 | 306.34 | 3.33 |
| `replace literal` | table | 45.01 | 10.07 | 0.22 |
| `pad left` | table | 48.13 | 29.29 | 0.61 |
| `chars window` | table | 43.28 | 119.98 | 2.77 |
| `normalize nfd` | table | 53.46 | 71.09 | 1.33 |
| `encode base64` | table | 111.88 | 32.68 | 0.29 |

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
| `isnat plain` | single column | 0.45 | 1.01 | 2.24 |
| `valid plain` | single column | 0.55 | 0.57 | 1.04 |
| `year plain` | single column | 7.00 | 1.74 | 0.25 |
| `month plain` | single column | 7.25 | 1.93 | 0.27 |
| `day plain` | single column | 7.11 | 1.88 | 0.27 |
| `hour plain` | single column | 7.07 | 1.76 | 0.25 |
| `minute plain` | single column | 7.09 | 1.91 | 0.27 |
| `second plain` | single column | 7.15 | 2.01 | 0.28 |
| `weekday plain` | single column | 10.08 | 2.27 | 0.23 |
| `yearday plain` | single column | 7.53 | 2.02 | 0.27 |
| `quarter plain` | single column | 7.87 | 1.76 | 0.22 |
| `week plain` | single column | 16.80 | 4.00 | 0.24 |
| `weekend plain` | single column | 11.85 | 2.07 | 0.17 |
| `month_start plain` | single column | 7.70 | 2.05 | 0.27 |
| `month_end plain` | single column | 8.28 | 2.88 | 0.35 |
| `leap plain` | single column | 10.82 | 2.20 | 0.20 |
| `weekday_name plain` | single column | 62.57 | 38.03 | 0.61 |
| `month_name plain` | single column | 56.11 | 35.53 | 0.63 |
| `fmt plain` | single column | 433.63 | 73.39 | 0.17 |
| `iso plain` | single column | 1,369.67 | 208.10 | 0.15 |
| `epoch seconds` | single column | 2.77 | 1.43 | 0.52 |
| `epoch millis` | single column | 2.99 | 1.44 | 0.48 |
| `epoch days` | single column | 3.15 | 1.48 | 0.47 |
| `span days` | single column | 6.44 | 1.63 | 0.25 |
| `span seconds` | single column | 4.72 | 1.65 | 0.35 |
| `floor hour` | single column | 3.49 | 0.90 | 0.26 |
| `ceil hour` | single column | 4.18 | 0.81 | 0.19 |
| `round hour` | single column | 49.59 | 0.94 | 0.02 |
| `floor day` | single column | 3.57 | 0.84 | 0.23 |
| `ceil day` | single column | 4.71 | 0.93 | 0.20 |
| `round day` | single column | 49.04 | 0.94 | 0.02 |
| `date plain` | single column | 7.01 | 0.82 | 0.12 |
| `time plain` | single column | 23.13 | 0.87 | 0.04 |
| `shift days` | single column | 2.72 | 1.55 | 0.57 |
| `shift months` | single column | 20.58 | 3.66 | 0.18 |
| `shift years` | single column | 20.71 | 3.63 | 0.18 |
| `shift hours` | single column | 4.87 | 0.73 | 0.15 |
| `period month` | single column | 32.10 | 1.19 | 0.04 |
| `period year` | single column | 26.83 | 1.21 | 0.05 |
| `tz hour` | single column | 204.70 | 5.37 | 0.03 |
| `tz date` | single column | 2,224.59 | 3.33 | 0.00 |
| `utc hour` | single column | 8.10 | 1.89 | 0.23 |
| `year plain` | table | 14.85 | 3.27 | 0.22 |
| `month plain` | table | 14.33 | 3.28 | 0.23 |
| `weekday plain` | table | 19.52 | 4.59 | 0.24 |
| `floor hour` | table | 6.20 | 1.64 | 0.26 |
| `fmt plain` | table | 0.00 | 99.67 | 341325.38 |
| `shift days` | table | 4.58 | 3.12 | 0.68 |
| `epoch seconds` | table | 5.17 | 2.87 | 0.55 |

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
| `isnull plain` | single column | 0.49 | 0.31 | 0.63 |
| `notnull plain` | single column | 0.96 | 0.00 | 0.00 |
| `isnan plain` | single column | 0.50 | 0.32 | 0.65 |
| `notnan plain` | single column | 0.90 | 0.63 | 0.70 |
| `isinf plain` | single column | 0.49 | 0.32 | 0.64 |
| `notinf plain` | single column | 0.76 | 0.64 | 0.83 |
| `isposinf plain` | single column | 1.18 | 1.49 | 1.26 |
| `isneginf plain` | single column | 0.78 | 1.48 | 1.91 |
| `isfinite plain` | single column | 0.50 | 0.38 | 0.77 |
| `invalid plain` | single column | 0.99 | 1.38 | 1.39 |
| `nnull plain` | single column | 0.37 | 0.50 | 1.36 |
| `nnan plain` | single column | 0.36 | 0.50 | 1.40 |
| `nposinf plain` | single column | 0.79 | 1.50 | 1.90 |
| `nneginf plain` | single column | 0.74 | 1.55 | 2.11 |
| `fillnan plain` | single column | 1.69 | 1.10 | 0.65 |
| `fillinf plain` | single column | 1.64 | 1.15 | 0.70 |
| `fillposinf plain` | single column | 2.08 | 2.46 | 1.18 |
| `fillneginf plain` | single column | 1.94 | 2.43 | 1.25 |
| `fillinvalid plain` | single column | 1.93 | 3.30 | 1.71 |
| `dropnan plain` | single column | 2.25 | 7.03 | 3.12 |
| `dropinf plain` | single column | 2.41 | 7.06 | 2.92 |
| `dropposinf plain` | single column | 2.61 | 8.29 | 3.18 |
| `dropneginf plain` | single column | 2.66 | 8.31 | 3.13 |
| `dropinvalid plain` | single column | 4.41 | 7.85 | 1.78 |
| `ffill plain` | single column | 1.28 | 4.02 | 3.15 |
| `ffill limit` | single column | 1.31 | 4.03 | 3.07 |
| `bfill plain` | single column | 0.84 | 3.90 | 4.64 |
| `bfill limit` | single column | 0.86 | 4.00 | 4.64 |
| `interp plain` | single column | 21.56 | 4.39 | 0.20 |
| `interp limit` | single column | 27.35 | 4.40 | 0.16 |
| `ffill run` | single column | 1.30 | 4.15 | 3.20 |
| `ffill run_limit` | single column | 1.25 | 3.06 | 2.46 |
| `bfill run` | single column | 1.25 | 4.31 | 3.43 |
| `bfill run_limit` | single column | 1.24 | 2.97 | 2.39 |
| `interp run` | single column | 19.28 | 4.71 | 0.24 |
| `interp run_limit` | single column | 31.93 | 4.04 | 0.13 |
| `replace number` | single column | 2.10 | 1.04 | 0.50 |
| `put shelf` | single column | 1.63 | 0.65 | 0.39 |
| `put scalar` | single column | 1.47 | 0.37 | 0.25 |
| `put null` | single column | 1.40 | 0.49 | 0.35 |
| `duplicated first` | single column | 5.31 | 34.07 | 6.41 |
| `duplicated last` | single column | 5.35 | 34.04 | 6.37 |
| `repeated plain` | single column | 4.60 | 34.04 | 7.39 |
| `distinct plain` | single column | 5.44 | 30.84 | 5.67 |
| `freq plain` | single column | 4.60 | 31.20 | 6.78 |
| `take plain` | single column | 0.19 | 0.37 | 1.96 |
| `head plain` | single column | 0.01 | 0.00 | 0.05 |
| `tail plain` | single column | 0.01 | 0.00 | 0.05 |
| `slice plain` | single column | 0.01 | 0.00 | 0.05 |
| `view plain` | single column | 0.01 | 0.00 | 0.05 |
| `top plain` | single column | 7.36 | 30.03 | 4.08 |
| `bottom plain` | single column | 6.71 | 29.84 | 4.44 |
| `isnull plain` | table | 1.26 | 0.66 | 0.52 |
| `notnull plain` | table | 2.20 | 0.01 | 0.01 |
| `isnan plain` | table | 1.29 | 6.78 | 5.26 |
| `notnan plain` | table | 2.00 | 7.31 | 3.66 |
| `isinf plain` | table | 1.28 | 6.77 | 5.27 |
| `notinf plain` | table | 2.09 | 7.27 | 3.48 |
| `isposinf plain` | table | 2.27 | 8.69 | 3.83 |
| `isneginf plain` | table | 2.28 | 8.63 | 3.79 |
| `invalid plain` | table | 2.47 | 2.86 | 1.16 |
| `fillnan plain` | table | 2.32 | 6.93 | 2.98 |
| `fillinf plain` | table | 2.47 | 6.96 | 2.82 |
| `fillposinf plain` | table | 3.19 | 8.87 | 2.78 |
| `fillneginf plain` | table | 4.33 | 8.88 | 2.05 |
| `fillinvalid plain` | table | 3.62 | 15.31 | 4.23 |
| `fillnull features` | table | 2.84 | 1.03 | 0.36 |
| `dropnan any` | table | 4.37 | 17.19 | 3.94 |
| `dropnan all` | table | 4.85 | 18.19 | 3.75 |
| `dropinf any` | table | 4.60 | 18.07 | 3.93 |
| `dropposinf any` | table | 6.25 | 20.01 | 3.20 |
| `dropneginf any` | table | 5.81 | 20.15 | 3.47 |
| `dropinvalid any` | table | 5.58 | 17.67 | 3.17 |
| `dropnull all` | table | 1.42 | 18.26 | 12.84 |
| `dropnull threshold` | table | 54.90 | 18.12 | 0.33 |
| `dropnull subset` | table | 5.51 | 14.57 | 2.64 |
| `ffill plain` | table | 3.93 | 4.42 | 1.13 |
| `ffill limit` | table | 3.92 | 4.44 | 1.13 |
| `bfill plain` | table | 3.87 | 4.48 | 1.16 |
| `bfill limit` | table | 3.92 | 4.48 | 1.14 |
| `interp plain` | table | 21.10 | 7.60 | 0.36 |
| `interp limit` | table | 29.84 | 7.62 | 0.26 |
| `replace number` | table | 2.23 | 1.01 | 0.45 |
| `mask plain` | table | 4.08 | 2.62 | 0.64 |
| `put shelf` | table | 10.91 | 6.03 | 0.55 |
| `put scalar` | table | 3.51 | 5.53 | 1.57 |
| `drop_duplicates first` | table | 4.08 | 29.15 | 7.14 |
| `drop_duplicates last` | table | 4.05 | 29.17 | 7.20 |
| `duplicated first` | table | 4.99 | 28.41 | 5.70 |
| `duplicated last` | table | 4.61 | 28.37 | 6.15 |
| `repeated plain` | table | 5.36 | 28.42 | 5.30 |
| `freq plain` | table | 8.70 | 3.47 | 0.40 |
| `take plain` | table | 0.74 | 1.76 | 2.37 |
| `head plain` | table | 0.03 | 0.00 | 0.11 |
| `tail plain` | table | 0.02 | 0.00 | 0.12 |
| `slice plain` | table | 0.02 | 0.00 | 0.09 |
| `view plain` | table | 0.02 | 0.01 | 0.24 |
| `top plain` | table | 11.49 | 65.80 | 5.73 |
| `bottom plain` | table | 10.86 | 66.31 | 6.10 |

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
| `count plain` | table | 9.72 | 5.96 | 0.61 |
| `ndistinct plain` | table | 92.89 | 173.20 | 1.86 |
| `sum plain` | table | 9.33 | 4.47 | 0.48 |
| `mean plain` | table | 9.37 | 4.52 | 0.48 |
| `median plain` | table | 28.74 | 27.48 | 0.96 |
| `min plain` | table | 9.47 | 5.02 | 0.53 |
| `max plain` | table | 9.66 | 5.10 | 0.53 |
| `std plain` | table | 9.49 | 5.79 | 0.61 |
| `var plain` | table | 9.65 | 5.85 | 0.61 |
| `mode plain` | table | 50.27 | 22.99 | 0.46 |
| `mode_ties plain` | table | 25.47 | 8.79 | 0.35 |
| `sum two_keys` | table | 26.30 | 18.41 | 0.70 |
| `mean sorted` | table | 9.28 | 4.95 | 0.53 |
| `sum keepnull` | table | 14.41 | 103.28 | 7.17 |
| `sum dropnull` | table | 9.76 | 10.17 | 1.04 |
| `agg specs` | table | 12.19 | 6.22 | 0.51 |
| `transform specs` | table | 18.76 | 75.44 | 4.02 |
| `filter groups` | table | 23.70 | 17.03 | 0.72 |
| `count plain` | single column | 6.96 | 6.11 | 0.88 |
| `ndistinct plain` | single column | 52.65 | 148.96 | 2.83 |
| `sum plain` | single column | 8.35 | 3.73 | 0.45 |
| `mean plain` | single column | 8.39 | 3.70 | 0.44 |
| `median plain` | single column | 19.56 | 25.22 | 1.29 |
| `min plain` | single column | 8.13 | 3.75 | 0.46 |
| `max plain` | single column | 8.15 | 3.68 | 0.45 |
| `std plain` | single column | 8.21 | 3.93 | 0.48 |
| `var plain` | single column | 8.53 | 3.78 | 0.44 |
| `mode plain` | single column | 49.78 | 22.88 | 0.46 |
| `agg specs` | single column | 10.20 | 3.95 | 0.39 |
| `transform op` | single column | 9.35 | 39.63 | 4.24 |
| `transform specs` | single column | 18.61 | 46.92 | 2.52 |
| `filter groups` | single column | 12.27 | 8.73 | 0.71 |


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
| core | frame | `filter` | 127.1 | 1.87 | 848.00 | 10.07 |
| core | series | `shift` | 15.3 | 0.22 | 13.00 | 0.19 |
| core | frame | `shift` | 16.7 | 0.28 | 36.00 | 0.46 |
| core | series | `quantile` | 20.8 | 5.12 | 190.60 | 38.68 |
| core | frame | `sum` | 12.2 | 1.57 | 31.30 | 3.55 |
| core | frame | `drop_duplicates` | 14.1 | 7.13 | 68.60 | 30.60 |
| reductions | series | `any__mixed` | 814.8 | 0.39 | 2.20 | 0.00 |
| reductions | series | `all__mixed` | 758.6 | 0.35 | 2.20 | 0.00 |
| reductions | series | `any__false` | 141.9 | 1.63 | 2.20 | 0.02 |
| reductions | series | `all__true` | 119.6 | 1.39 | 2.20 | 0.02 |
| reductions | frame | `sum__keepnull` | 29.3 | 7.78 | 17.30 | 3.58 |
| reductions | frame | `mean__keepnull` | 33.3 | 7.66 | 17.30 | 3.55 |
| reductions | series | `percentiles__five` | 18.1 | 3.94 | 175.50 | 34.46 |
| reductions | frame | `percentiles__five` | 17.2 | 3.43 | 349.00 | 61.86 |
| missing | frame | `mask__plain` | 83.1 | 0.64 | 524.90 | 2.62 |
| missing | frame | `put__scalar` | 123.3 | 1.57 | 543.90 | 5.53 |
| missing | frame | `put__shelf` | 41.3 | 0.55 | 544.00 | 6.03 |
| missing | frame | `dropinvalid__any` | 71.2 | 3.17 | 566.40 | 17.67 |
| missing | frame | `slice__plain` | 588.5 | 0.09 | 15.30 | 0.00 |
| missing | series | `nnull__plain` | 10.6 | 1.36 | 5.40 | 0.50 |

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
