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
[`pandas_parity/coverage.md`](pandas_parity/coverage.md)).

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
PlussMic was faster in 226 calls, up to two times slower in 56, and more than two times slower in 180. The widest gap is
`fmt plain` on a table, at 306755.2 times the pandas time, so it is the first call to examine.
The slowest ten calls are `fmt plain` (306755.2 times), `any mixed` (820.6 times), `all mixed` (748.6 times), `slice plain` (592.4 times), `any false` (142.4 times), `filter` (127.2 times), `put scalar` (123.4 times), `all true` (118.9 times), `mask plain` (83.0 times), `dropinvalid any` (71.2 times).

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
| `sum` | table | 1 | 9.3e-08 | 1.5e-14 | agree |
| `mean` | table | 1 | 9.3e-14 | 1.5e-14 | agree |
| `std` | table | 1 | 1.3e-12 | 3.8e-14 | agree |
| `corr` | table | 2 | 5.9e-17 | 5.9e-17 | agree |
| `group_sum` | table | 1000 | 0 | 0 | agree |
| `group_mean` | table | 1000 | 0 | 0 | agree |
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
| `sum` | single column | 1.83 | 2.64 | 1.44 |
| `mean` | single column | 2.06 | 2.67 | 1.30 |
| `std` | single column | 5.59 | 3.54 | 0.63 |
| `var` | single column | 4.11 | 3.21 | 0.78 |
| `min` | single column | 2.02 | 11.60 | 5.74 |
| `max` | single column | 2.11 | 11.77 | 5.58 |
| `median` | single column | 6.94 | 37.28 | 5.37 |
| `nunique` | single column | 3.83 | 23.10 | 6.03 |
| `corr` | single column | 9.60 | 9.53 | 0.99 |
| `cumsum` | single column | 6.11 | 2.30 | 0.38 |
| `shift` | single column | 0.85 | 13.03 | 15.29 |
| `diff` | single column | 1.05 | 16.69 | 15.97 |
| `abs` | single column | 0.88 | 0.11 | 0.12 |
| `add` | single column | 0.99 | 0.41 | 0.42 |
| `mul_scalar` | single column | 1.04 | 0.15 | 0.15 |
| `clip` | single column | 6.22 | 0.84 | 0.14 |
| `fillna` | single column | 2.40 | 1.40 | 0.58 |
| `dropna` | single column | 3.46 | 9.92 | 2.87 |
| `filter` | single column | 2.58 | 6.32 | 2.45 |
| `sort` | single column | 122.57 | 50.81 | 0.41 |
| `rank` | single column | 123.79 | 176.93 | 1.43 |
| `quantile` | single column | 9.16 | 190.64 | 20.81 |
| `rolling_mean` | single column | 15.27 | 32.50 | 2.13 |
| `ewm_mean` | single column | 7.63 | 70.75 | 9.27 |
| `sum` | table | 2.57 | 31.35 | 12.18 |
| `mean` | table | 4.66 | 30.53 | 6.55 |
| `std` | table | 11.01 | 47.70 | 4.33 |
| `corr` | table | 9.26 | 53.12 | 5.74 |
| `group_sum` | table | 15.14 | 107.93 | 7.13 |
| `group_mean` | table | 14.12 | 122.62 | 8.68 |
| `group_count` | table | 14.05 | 75.23 | 5.35 |
| `sort` | table | 163.89 | 154.80 | 0.94 |
| `filter` | table | 6.67 | 848.00 | 127.20 |
| `merge` | table | 57.62 | 235.48 | 4.09 |
| `dropna` | table | 12.61 | 66.31 | 5.26 |
| `fillna` | table | 5.66 | 7.61 | 1.34 |
| `cumsum` | table | 39.97 | 9.52 | 0.24 |
| `shift` | table | 2.16 | 36.02 | 16.68 |
| `rank` | table | 432.01 | 463.72 | 1.07 |
| `drop_duplicates` | table | 4.88 | 68.61 | 14.06 |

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
| `add scalar` | single column | 1.82 | 0.48 | 0.27 |
| `add scalar` | table | 0.62 | 0.37 | 0.59 |
| `sub scalar` | single column | 2.04 | 0.23 | 0.11 |
| `sub scalar` | table | 0.64 | 0.31 | 0.48 |
| `mul scalar` | single column | 1.23 | 0.25 | 0.20 |
| `mul scalar` | table | 0.59 | 0.35 | 0.60 |
| `div scalar` | single column | 1.54 | 0.16 | 0.10 |
| `div scalar` | table | 0.73 | 0.37 | 0.51 |
| `truediv scalar` | single column | 0.93 | 0.16 | 0.17 |
| `truediv scalar` | table | 0.65 | 0.35 | 0.53 |
| `floordiv scalar` | single column | 11.71 | 0.87 | 0.07 |
| `floordiv scalar` | table | 21.60 | 1.57 | 0.07 |
| `mod scalar` | single column | 11.96 | 2.99 | 0.25 |
| `mod scalar` | table | 21.49 | 5.96 | 0.28 |
| `pow scalar` | single column | 3.03 | 11.47 | 3.79 |
| `pow scalar` | table | 3.43 | 23.29 | 6.79 |
| `radd scalar` | single column | 1.10 | 0.47 | 0.43 |
| `radd scalar` | table | 0.70 | 0.91 | 1.30 |
| `rsub scalar` | single column | 1.10 | 0.48 | 0.43 |
| `rsub scalar` | table | 0.71 | 0.87 | 1.22 |
| `rmul scalar` | single column | 0.87 | 0.52 | 0.61 |
| `rmul scalar` | table | 0.66 | 0.88 | 1.35 |
| `rdiv scalar` | single column | 1.06 | 0.54 | 0.51 |
| `rdiv scalar` | table | 0.66 | 0.99 | 1.51 |
| `rtruediv scalar` | single column | 1.00 | 0.47 | 0.47 |
| `rtruediv scalar` | table | 0.65 | 1.00 | 1.53 |
| `rfloordiv scalar` | single column | 10.21 | 0.89 | 0.09 |
| `rfloordiv scalar` | table | 17.36 | 1.86 | 0.11 |
| `rmod scalar` | single column | 5.87 | 1.19 | 0.20 |
| `rmod scalar` | table | 7.78 | 2.32 | 0.30 |
| `rpow scalar` | single column | 9.17 | 11.61 | 1.27 |
| `rpow scalar` | table | 16.64 | 23.47 | 1.41 |
| `add shelf` | single column | 1.04 | 0.41 | 0.39 |
| `sub shelf` | single column | 1.45 | 0.45 | 0.31 |
| `mul shelf` | single column | 1.89 | 0.42 | 0.22 |
| `div shelf` | single column | 1.92 | 0.41 | 0.21 |
| `truediv shelf` | single column | 1.15 | 0.35 | 0.30 |
| `floordiv shelf` | single column | 10.46 | 0.63 | 0.06 |
| `mod shelf` | single column | 10.50 | 2.41 | 0.23 |
| `pow shelf` | single column | 11.75 | 11.56 | 0.98 |
| `add frame` | table | 0.73 | 1.17 | 1.60 |
| `sub frame` | table | 0.66 | 1.21 | 1.84 |
| `mul frame` | table | 0.64 | 1.16 | 1.83 |
| `div frame` | table | 0.65 | 1.18 | 1.80 |
| `eq scalar` | single column | 1.68 | 0.64 | 0.38 |
| `eq scalar` | table | 5.21 | 1.31 | 0.25 |
| `ne scalar` | single column | 2.09 | 0.64 | 0.31 |
| `ne scalar` | table | 3.87 | 1.28 | 0.33 |
| `lt scalar` | single column | 1.80 | 0.63 | 0.35 |
| `lt scalar` | table | 4.55 | 1.41 | 0.31 |
| `le scalar` | single column | 1.46 | 0.63 | 0.43 |
| `le scalar` | table | 3.22 | 1.23 | 0.38 |
| `gt scalar` | single column | 1.50 | 0.63 | 0.42 |
| `gt scalar` | table | 3.63 | 1.27 | 0.35 |
| `ge scalar` | single column | 1.74 | 0.62 | 0.36 |
| `ge scalar` | table | 4.88 | 1.31 | 0.27 |
| `compare scalar` | single column | 1.63 | 0.72 | 0.44 |
| `compare scalar` | table | 4.64 | 1.20 | 0.26 |
| `lt nonstrict` | table | 5.91 | 1.32 | 0.22 |
| `gt nonstrict` | table | 9.10 | 1.29 | 0.14 |
| `lt shelf` | single column | 2.93 | 0.45 | 0.15 |
| `ge shelf` | single column | 2.71 | 0.46 | 0.17 |
| `eq shelf` | single column | 2.04 | 0.17 | 0.08 |
| `ne shelf` | single column | 1.31 | 0.17 | 0.13 |
| `le shelf` | single column | 1.29 | 0.17 | 0.13 |
| `gt shelf` | single column | 1.45 | 0.20 | 0.14 |
| `lt missing` | single column | 1.50 | 0.64 | 0.43 |
| `eq missing` | single column | 1.48 | 0.79 | 0.54 |
| `ne missing` | single column | 1.38 | 0.82 | 0.59 |
| `land shelf` | single column | 1.36 | 0.63 | 0.46 |
| `land frame` | table | 2.95 | 1.77 | 0.60 |
| `lor shelf` | single column | 1.34 | 0.63 | 0.47 |
| `lor frame` | table | 3.10 | 1.96 | 0.63 |
| `lxor shelf` | single column | 1.44 | 0.65 | 0.45 |
| `lxor frame` | table | 2.76 | 1.91 | 0.69 |
| `rand shelf` | single column | 1.48 | 0.64 | 0.43 |
| `rand frame` | table | 3.72 | 1.91 | 0.51 |
| `ror shelf` | single column | 2.36 | 0.64 | 0.27 |
| `ror frame` | table | 4.09 | 1.93 | 0.47 |
| `rxor shelf` | single column | 1.37 | 0.65 | 0.47 |
| `rxor frame` | table | 3.33 | 2.00 | 0.60 |
| `abs plain` | single column | 1.01 | 0.15 | 0.15 |
| `abs plain` | table | 1.90 | 0.34 | 0.18 |
| `exp plain` | single column | 3.54 | 1.53 | 0.43 |
| `exp plain` | table | 6.78 | 2.99 | 0.44 |
| `log plain` | single column | 3.88 | 1.49 | 0.38 |
| `log plain` | table | 8.14 | 2.99 | 0.37 |
| `clip plain` | single column | 7.00 | 0.90 | 0.13 |
| `clip plain` | table | 15.42 | 1.74 | 0.11 |
| `round zero` | single column | 2.57 | 0.21 | 0.08 |
| `round zero` | table | 7.25 | 0.52 | 0.07 |
| `round two` | single column | 1.35 | 0.61 | 0.45 |
| `round two` | table | 3.10 | 1.25 | 0.40 |
| `round negative` | single column | 1.72 | 0.62 | 0.36 |
| `between open` | single column | 2.88 | 1.92 | 0.67 |
| `between closed` | single column | 2.62 | 1.98 | 0.76 |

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
| `sum cases` | table | 2 | 9.3e-08 | 1.5e-14 | agree |
| `sum features` | table | 1000000 | 0 | 0 | agree |
| `mean cases` | table | 2 | 9.3e-14 | 1.5e-14 | agree |
| `mean features` | table | 1000000 | 0 | 0 | agree |
| `std cases` | table | 2 | 1.3e-12 | 3.8e-14 | agree |
| `std features` | table | 1000000 | 0 | 0 | agree |
| `var cases` | table | 2 | 9.5e-11 | 7.5e-14 | agree |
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
| `sum keepnull` | table | 2 | 9.3e-08 | 1.5e-14 | agree |
| `mean keepnull` | table | 2 | 9.3e-14 | 1.5e-14 | agree |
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
| `prod plain` | single column | 2.40 | 1.31 | 0.54 |
| `skew plain` | single column | 6.71 | 4.54 | 0.68 |
| `kurtosis plain` | single column | 6.00 | 4.49 | 0.75 |
| `se mean` | single column | 8.43 | 3.96 | 0.47 |
| `std population` | single column | 5.89 | 3.33 | 0.57 |
| `var population` | single column | 4.84 | 3.28 | 0.68 |
| `std ddof2` | single column | 7.93 | 3.77 | 0.48 |
| `var ddof2` | single column | 5.39 | 4.04 | 0.75 |
| `count values` | single column | 0.58 | 2.47 | 4.22 |
| `count bool` | single column | 0.22 | 2.10 | 9.46 |
| `ndistinct dropnull` | single column | 30.43 | 304.69 | 10.01 |
| `ndistinct keepnull` | single column | 27.65 | 304.42 | 11.01 |
| `csmax plain` | single column | 0.88 | 16.26 | 18.44 |
| `csmin plain` | single column | 0.88 | 16.28 | 18.57 |
| `all mixed` | single column | 0.00 | 2.15 | 748.64 |
| `all true` | single column | 0.02 | 2.15 | 118.92 |
| `any mixed` | single column | 0.00 | 2.15 | 820.61 |
| `any false` | single column | 0.02 | 2.18 | 142.39 |
| `corr spearman` | single column | 210.20 | 227.26 | 1.08 |
| `corr kendall` | single column | 1.17 | 21.30 | 18.22 |
| `corr_with pearson` | single column | 9.24 | 8.88 | 0.96 |
| `covar ddof1` | single column | 10.66 | 7.79 | 0.73 |
| `covar ddof0` | single column | 10.47 | 7.90 | 0.75 |
| `matmul plain` | single column | 0.15 | 1.32 | 8.61 |
| `mode tied` | single column | 5.21 | 11.40 | 2.19 |
| `mode single` | single column | 5.41 | 8.08 | 1.49 |
| `percentiles five` | single column | 9.68 | 175.47 | 18.13 |
| `describe plain` | single column | 31.81 | 114.52 | 3.60 |
| `cumprod plain` | single column | 11.20 | 2.48 | 0.22 |
| `cummax plain` | single column | 6.73 | 2.44 | 0.36 |
| `cummin plain` | single column | 6.25 | 2.46 | 0.39 |
| `cumsum keepnull` | single column | 4.38 | 4.37 | 1.00 |
| `cummax keepnull` | single column | 4.30 | 4.33 | 1.01 |
| `rank lowest` | single column | 282.52 | 310.53 | 1.10 |
| `rank highest` | single column | 271.04 | 324.55 | 1.20 |
| `rank first` | single column | 259.05 | 312.36 | 1.21 |
| `rank dense` | single column | 263.31 | 315.44 | 1.20 |
| `rank descending` | single column | 278.40 | 293.55 | 1.05 |
| `rank percentage` | single column | 259.65 | 275.32 | 1.06 |
| `rank nulls_top` | single column | 86.30 | 121.14 | 1.40 |
| `rank nulls_bottom` | single column | 87.65 | 127.65 | 1.46 |
| `sum cases` | table | 2.98 | 17.77 | 5.96 |
| `sum features` | table | 79.71 | 13.68 | 0.17 |
| `mean cases` | table | 4.66 | 17.39 | 3.73 |
| `mean features` | table | 74.64 | 14.82 | 0.20 |
| `std cases` | table | 10.69 | 26.56 | 2.49 |
| `std features` | table | 108.39 | 20.29 | 0.19 |
| `var cases` | table | 7.06 | 26.83 | 3.80 |
| `var features` | table | 91.57 | 20.04 | 0.22 |
| `min cases` | table | 4.39 | 16.19 | 3.69 |
| `min features` | table | 79.67 | 14.98 | 0.19 |
| `max cases` | table | 4.42 | 15.97 | 3.61 |
| `max features` | table | 74.69 | 14.89 | 0.20 |
| `median cases` | table | 14.53 | 77.92 | 5.36 |
| `median features` | table | 165.31 | 19.12 | 0.12 |
| `count cases` | table | 1.60 | 4.42 | 2.77 |
| `count features` | table | 58.71 | 4.88 | 0.08 |
| `prod cases` | table | 6.20 | 14.59 | 2.35 |
| `prod features` | table | 76.11 | 13.98 | 0.18 |
| `skew cases` | table | 19.05 | 8.74 | 0.46 |
| `kurtosis cases` | table | 23.00 | 8.06 | 0.35 |
| `se cases` | table | 17.33 | 7.37 | 0.43 |
| `se features` | table | 159.55 | 25.29 | 0.16 |
| `std ddof0` | table | 19.94 | 7.48 | 0.38 |
| `var ddof0` | table | 18.73 | 6.97 | 0.37 |
| `sum keepnull` | table | 0.59 | 17.35 | 29.31 |
| `mean keepnull` | table | 0.52 | 17.25 | 33.18 |
| `ndistinct cases` | table | 68.56 | 631.63 | 9.21 |
| `csmax cases` | table | 5.44 | 20.90 | 3.84 |
| `csmin cases` | table | 5.18 | 20.83 | 4.02 |
| `all true` | table | 1.49 | 9.63 | 6.47 |
| `any mixed` | table | 1.44 | 7.82 | 5.43 |
| `corr_with pearson` | table | 60.39 | 147.28 | 2.44 |
| `covar ddof1` | table | 8.94 | 42.43 | 4.75 |
| `covar complete` | table | 7.82 | 43.51 | 5.57 |
| `percentiles five` | table | 20.28 | 349.04 | 17.21 |
| `describe plain` | table | 56.28 | 242.82 | 4.31 |
| `mode single` | table | 19.50 | 18.56 | 0.95 |
| `matmul plain` | table | 22.65 | 48.46 | 2.14 |
| `cumprod plain` | table | 17.63 | 5.22 | 0.30 |
| `cummax plain` | table | 14.50 | 4.54 | 0.31 |
| `cummin plain` | table | 15.44 | 4.52 | 0.29 |
| `cumsum keepnull` | table | 13.49 | 8.27 | 0.61 |
| `rank lowest` | table | 167.90 | 424.35 | 2.53 |
| `rank dense` | table | 164.89 | 427.79 | 2.59 |
| `rank descending` | table | 199.41 | 293.09 | 1.47 |
| `rank percentage` | table | 198.38 | 258.24 | 1.30 |
| `rank nulls_top` | table | 189.58 | 268.26 | 1.42 |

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
| `strip plain` | single column | 19.79 | 4.01 | 0.20 |
| `strip chars` | single column | 55.26 | 4.65 | 0.08 |
| `lstrip plain` | single column | 60.50 | 3.66 | 0.06 |
| `lstrip chars` | single column | 47.79 | 15.84 | 0.33 |
| `rstrip plain` | single column | 46.94 | 9.92 | 0.21 |
| `rstrip chars` | single column | 58.94 | 4.37 | 0.07 |
| `lower plain` | single column | 41.82 | 223.58 | 5.35 |
| `upper plain` | single column | 59.36 | 196.69 | 3.31 |
| `casefold plain` | single column | 18.76 | 218.34 | 11.64 |
| `titlecase plain` | single column | 55.62 | 326.74 | 5.88 |
| `length plain` | single column | 40.63 | 2.25 | 0.06 |
| `starts plain` | single column | 77.92 | 1.72 | 0.02 |
| `ends plain` | single column | 73.99 | 1.76 | 0.02 |
| `has literal` | single column | 57.10 | 2.10 | 0.04 |
| `has ignorecase` | single column | 63.83 | 92.27 | 1.45 |
| `has regex` | single column | 118.39 | 395.36 | 3.34 |
| `count literal` | single column | 101.43 | 763.00 | 7.52 |
| `count regex` | single column | 278.56 | 1,417.93 | 5.09 |
| `matches search` | single column | 101.19 | 535.27 | 5.29 |
| `matches full` | single column | 112.24 | 137.68 | 1.23 |
| `fullmatch plain` | single column | 130.11 | 643.59 | 4.95 |
| `replace literal` | single column | 46.25 | 13.61 | 0.29 |
| `replace regex` | single column | 375.68 | 1,151.45 | 3.06 |
| `pad left` | single column | 63.64 | 32.85 | 0.52 |
| `pad right` | single column | 64.07 | 36.29 | 0.57 |
| `pad center` | single column | 25.68 | 17.03 | 0.66 |
| `chars window` | single column | 47.83 | 256.98 | 5.37 |
| `chars tail` | single column | 64.04 | 229.45 | 3.58 |
| `chars step` | single column | 61.18 | 237.16 | 3.88 |
| `normalize nfc` | single column | 59.84 | 108.07 | 1.81 |
| `normalize nfd` | single column | 46.01 | 84.62 | 1.84 |
| `normalize nfkc` | single column | 80.98 | 39.66 | 0.49 |
| `normalize nfkd` | single column | 72.27 | 42.70 | 0.59 |
| `encode base64` | single column | 143.13 | 29.44 | 0.21 |
| `split delimiter` | single column | 408.22 | 90.74 | 0.22 |
| `split limit` | single column | 446.92 | 105.47 | 0.24 |
| `split regex` | single column | 534.86 | 697.94 | 1.30 |
| `partition plain` | single column | 413.06 | 35.33 | 0.09 |
| `extract plain` | single column | 373.07 | 654.27 | 1.75 |
| `findall plain` | single column | 352.08 | 1,340.45 | 3.81 |
| `indicate plain` | single column | 713.20 | 77.80 | 0.11 |
| `strip plain` | table | 55.87 | 25.69 | 0.46 |
| `lstrip plain` | table | 86.67 | 15.63 | 0.18 |
| `rstrip plain` | table | 50.40 | 6.47 | 0.13 |
| `lower plain` | table | 50.88 | 281.37 | 5.53 |
| `upper plain` | table | 71.84 | 261.15 | 3.64 |
| `casefold plain` | table | 36.73 | 212.39 | 5.78 |
| `titlecase plain` | table | 74.73 | 384.93 | 5.15 |
| `length plain` | table | 82.15 | 3.88 | 0.05 |
| `starts plain` | table | 76.73 | 3.43 | 0.04 |
| `ends plain` | table | 76.87 | 3.53 | 0.05 |
| `has literal` | table | 54.26 | 4.99 | 0.09 |
| `count literal` | table | 116.91 | 870.88 | 7.45 |
| `replace literal` | table | 69.59 | 10.64 | 0.15 |
| `pad left` | table | 72.62 | 59.12 | 0.81 |
| `chars window` | table | 55.91 | 419.10 | 7.50 |
| `normalize nfd` | table | 88.07 | 278.34 | 3.16 |
| `encode base64` | table | 136.69 | 74.55 | 0.55 |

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
| `isnat plain` | single column | 1.06 | 3.04 | 2.85 |
| `valid plain` | single column | 0.89 | 2.16 | 2.42 |
| `year plain` | single column | 11.02 | 7.20 | 0.65 |
| `month plain` | single column | 7.41 | 6.53 | 0.88 |
| `day plain` | single column | 7.90 | 3.50 | 0.44 |
| `hour plain` | single column | 7.47 | 7.41 | 0.99 |
| `minute plain` | single column | 7.96 | 4.90 | 0.62 |
| `second plain` | single column | 9.45 | 4.83 | 0.51 |
| `weekday plain` | single column | 11.00 | 6.83 | 0.62 |
| `yearday plain` | single column | 9.74 | 5.38 | 0.55 |
| `quarter plain` | single column | 8.12 | 7.31 | 0.90 |
| `week plain` | single column | 19.61 | 11.18 | 0.57 |
| `weekend plain` | single column | 12.73 | 8.68 | 0.68 |
| `month_start plain` | single column | 9.93 | 8.38 | 0.84 |
| `month_end plain` | single column | 9.21 | 10.41 | 1.13 |
| `leap plain` | single column | 12.35 | 10.57 | 0.86 |
| `weekday_name plain` | single column | 71.12 | 51.23 | 0.72 |
| `month_name plain` | single column | 72.60 | 45.03 | 0.62 |
| `fmt plain` | single column | 498.17 | 80.29 | 0.16 |
| `iso plain` | single column | 1,789.89 | 223.36 | 0.12 |
| `epoch seconds` | single column | 4.60 | 3.48 | 0.76 |
| `epoch millis` | single column | 9.41 | 3.49 | 0.37 |
| `epoch days` | single column | 4.04 | 2.90 | 0.72 |
| `span days` | single column | 9.48 | 8.82 | 0.93 |
| `span seconds` | single column | 5.36 | 10.38 | 1.93 |
| `floor hour` | single column | 5.39 | 2.75 | 0.51 |
| `ceil hour` | single column | 7.10 | 2.93 | 0.41 |
| `round hour` | single column | 53.14 | 3.15 | 0.06 |
| `floor day` | single column | 13.03 | 2.45 | 0.19 |
| `ceil day` | single column | 6.29 | 2.66 | 0.42 |
| `round day` | single column | 50.79 | 3.26 | 0.06 |
| `date plain` | single column | 9.13 | 2.34 | 0.26 |
| `time plain` | single column | 32.29 | 2.09 | 0.06 |
| `shift days` | single column | 7.53 | 4.26 | 0.57 |
| `shift months` | single column | 23.00 | 7.97 | 0.35 |
| `shift years` | single column | 23.34 | 9.01 | 0.39 |
| `shift hours` | single column | 7.02 | 0.71 | 0.10 |
| `period month` | single column | 33.35 | 2.71 | 0.08 |
| `period year` | single column | 29.84 | 3.37 | 0.11 |
| `tz hour` | single column | 263.62 | 14.75 | 0.06 |
| `tz date` | single column | 2,453.18 | 11.25 | 0.00 |
| `utc hour` | single column | 9.39 | 7.67 | 0.82 |
| `year plain` | table | 15.56 | 13.54 | 0.87 |
| `month plain` | table | 15.88 | 19.30 | 1.22 |
| `weekday plain` | table | 21.81 | 15.49 | 0.71 |
| `floor hour` | table | 16.24 | 6.77 | 0.42 |
| `fmt plain` | table | 0.00 | 115.04 | 306755.19 |
| `shift days` | table | 8.80 | 8.90 | 1.01 |
| `epoch seconds` | table | 8.86 | 6.34 | 0.72 |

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
| `isnull plain` | single column | 1.25 | 1.80 | 1.43 |
| `notnull plain` | single column | 1.63 | 0.00 | 0.00 |
| `isnan plain` | single column | 1.31 | 1.47 | 1.12 |
| `notnan plain` | single column | 1.44 | 2.62 | 1.81 |
| `isinf plain` | single column | 1.38 | 1.09 | 0.79 |
| `notinf plain` | single column | 1.34 | 2.32 | 1.73 |
| `isposinf plain` | single column | 2.12 | 3.64 | 1.72 |
| `isneginf plain` | single column | 2.41 | 3.96 | 1.64 |
| `isfinite plain` | single column | 1.19 | 1.12 | 0.94 |
| `invalid plain` | single column | 2.02 | 4.30 | 2.13 |
| `nnull plain` | single column | 0.51 | 5.37 | 10.57 |
| `nnan plain` | single column | 0.50 | 4.64 | 9.19 |
| `nposinf plain` | single column | 1.32 | 9.01 | 6.80 |
| `nneginf plain` | single column | 1.21 | 8.86 | 7.31 |
| `fillnan plain` | single column | 2.45 | 2.79 | 1.14 |
| `fillinf plain` | single column | 2.27 | 2.64 | 1.16 |
| `fillposinf plain` | single column | 3.00 | 5.39 | 1.79 |
| `fillneginf plain` | single column | 2.90 | 5.26 | 1.81 |
| `fillinvalid plain` | single column | 3.12 | 6.76 | 2.17 |
| `dropnan plain` | single column | 3.36 | 8.73 | 2.60 |
| `dropinf plain` | single column | 3.45 | 8.85 | 2.57 |
| `dropposinf plain` | single column | 4.05 | 13.60 | 3.36 |
| `dropneginf plain` | single column | 3.90 | 11.34 | 2.91 |
| `dropinvalid plain` | single column | 5.20 | 16.99 | 3.26 |
| `ffill plain` | single column | 1.67 | 4.76 | 2.86 |
| `ffill limit` | single column | 1.68 | 4.64 | 2.77 |
| `bfill plain` | single column | 1.69 | 4.65 | 2.75 |
| `bfill limit` | single column | 1.59 | 6.10 | 3.83 |
| `interp plain` | single column | 24.78 | 5.98 | 0.24 |
| `interp limit` | single column | 31.93 | 5.14 | 0.16 |
| `ffill run` | single column | 0.92 | 5.83 | 6.31 |
| `ffill run_limit` | single column | 1.63 | 5.78 | 3.54 |
| `bfill run` | single column | 1.73 | 5.02 | 2.90 |
| `bfill run_limit` | single column | 0.92 | 3.80 | 4.13 |
| `interp run` | single column | 28.59 | 5.66 | 0.20 |
| `interp run_limit` | single column | 39.59 | 4.54 | 0.11 |
| `replace number` | single column | 3.15 | 2.36 | 0.75 |
| `put shelf` | single column | 2.10 | 15.41 | 7.34 |
| `put scalar` | single column | 2.35 | 13.02 | 5.54 |
| `put null` | single column | 2.21 | 5.85 | 2.64 |
| `duplicated first` | single column | 6.79 | 37.54 | 5.53 |
| `duplicated last` | single column | 6.73 | 37.08 | 5.51 |
| `repeated plain` | single column | 6.05 | 36.71 | 6.07 |
| `distinct plain` | single column | 6.34 | 34.49 | 5.44 |
| `freq plain` | single column | 5.45 | 33.97 | 6.23 |
| `take plain` | single column | 0.34 | 0.93 | 2.74 |
| `head plain` | single column | 0.01 | 0.00 | 0.04 |
| `tail plain` | single column | 0.01 | 0.00 | 0.18 |
| `slice plain` | single column | 0.01 | 0.00 | 0.13 |
| `view plain` | single column | 0.01 | 0.00 | 0.05 |
| `top plain` | single column | 11.70 | 52.07 | 4.45 |
| `bottom plain` | single column | 10.69 | 56.81 | 5.32 |
| `isnull plain` | table | 3.05 | 3.40 | 1.11 |
| `notnull plain` | table | 3.63 | 0.02 | 0.01 |
| `isnan plain` | table | 3.09 | 8.58 | 2.77 |
| `notnan plain` | table | 3.12 | 10.95 | 3.51 |
| `isinf plain` | table | 3.14 | 8.98 | 2.86 |
| `notinf plain` | table | 3.46 | 10.84 | 3.14 |
| `isposinf plain` | table | 5.20 | 14.64 | 2.82 |
| `isneginf plain` | table | 5.63 | 16.94 | 3.01 |
| `invalid plain` | table | 5.26 | 10.03 | 1.91 |
| `fillnan plain` | table | 3.35 | 9.57 | 2.86 |
| `fillinf plain` | table | 3.50 | 10.74 | 3.07 |
| `fillposinf plain` | table | 5.91 | 15.70 | 2.66 |
| `fillneginf plain` | table | 6.93 | 16.03 | 2.31 |
| `fillinvalid plain` | table | 4.86 | 25.72 | 5.30 |
| `fillnull features` | table | 3.84 | 2.07 | 0.54 |
| `dropnan any` | table | 5.67 | 38.42 | 6.78 |
| `dropnan all` | table | 7.43 | 35.80 | 4.82 |
| `dropinf any` | table | 6.72 | 37.60 | 5.60 |
| `dropposinf any` | table | 9.53 | 43.09 | 4.52 |
| `dropneginf any` | table | 9.07 | 46.55 | 5.13 |
| `dropinvalid any` | table | 7.96 | 566.38 | 71.19 |
| `dropnull all` | table | 2.64 | 44.69 | 16.91 |
| `dropnull threshold` | table | 81.85 | 36.47 | 0.45 |
| `dropnull subset` | table | 9.17 | 32.67 | 3.56 |
| `ffill plain` | table | 4.78 | 4.89 | 1.02 |
| `ffill limit` | table | 4.37 | 5.09 | 1.16 |
| `bfill plain` | table | 4.31 | 5.37 | 1.25 |
| `bfill limit` | table | 5.62 | 5.24 | 0.93 |
| `interp plain` | table | 40.56 | 9.08 | 0.22 |
| `interp limit` | table | 35.44 | 8.52 | 0.24 |
| `replace number` | table | 3.29 | 2.20 | 0.67 |
| `mask plain` | table | 6.32 | 524.91 | 83.03 |
| `put shelf` | table | 13.17 | 544.00 | 41.31 |
| `put scalar` | table | 4.41 | 543.89 | 123.38 |
| `drop_duplicates first` | table | 8.85 | 36.76 | 4.15 |
| `drop_duplicates last` | table | 5.09 | 36.88 | 7.24 |
| `duplicated first` | table | 7.11 | 31.37 | 4.41 |
| `duplicated last` | table | 6.90 | 34.56 | 5.01 |
| `repeated plain` | table | 7.25 | 31.21 | 4.30 |
| `freq plain` | table | 13.83 | 47.68 | 3.45 |
| `take plain` | table | 1.04 | 3.80 | 3.66 |
| `head plain` | table | 0.03 | 0.00 | 0.11 |
| `tail plain` | table | 0.03 | 0.00 | 0.12 |
| `slice plain` | table | 0.03 | 15.30 | 592.43 |
| `view plain` | table | 0.03 | 0.01 | 0.25 |
| `top plain` | table | 15.60 | 96.09 | 6.16 |
| `bottom plain` | table | 13.12 | 89.89 | 6.85 |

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
| `sum plain` | table | 1000 | 0 | 0 | agree |
| `mean plain` | table | 1000 | 0 | 0 | agree |
| `median plain` | table | 1000 | 0 | 0 | agree |
| `min plain` | table | 1000 | 0 | 0 | agree |
| `max plain` | table | 1000 | 0 | 0 | agree |
| `std plain` | table | 1000 | 0 | 0 | agree |
| `var plain` | table | 1000 | 0 | 0 | agree |
| `mode plain` | table | 1000 | 0 | 0 | agree |
| `mode_ties plain` | table | 2000 | 0 | 0 | agree |
| `sum two_keys` | table | 3000 | 0 | 0 | agree |
| `mean sorted` | table | 1000 | 0 | 0 | agree |
| `sum keepnull` | table | 1001 | 0 | 0 | agree |
| `sum dropnull` | table | 1000 | 0 | 0 | agree |
| `agg specs` | table | 1000 | 1.3e-10 | 2.8e-15 | agree |
| `transform specs` | table | 1000000 | 1.4e-13 | 2.8e-15 | agree |
| `filter groups` | table | 666000 | 0 | 0 | agree |
| `count plain` | single column | 1000 | 0 | 0 | agree |
| `ndistinct plain` | single column | 1000 | 0 | 0 | agree |
| `sum plain` | single column | 1000 | 0 | 0 | agree |
| `mean plain` | single column | 1000 | 0 | 0 | agree |
| `median plain` | single column | 1000 | 0 | 0 | agree |
| `min plain` | single column | 1000 | 0 | 0 | agree |
| `max plain` | single column | 1000 | 0 | 0 | agree |
| `std plain` | single column | 1000 | 0 | 0 | agree |
| `var plain` | single column | 1000 | 2.6e-11 | 4.6e-15 | agree |
| `mode plain` | single column | 1000 | 0 | 0 | agree |
| `agg specs` | single column | 1000 | 1.5e-11 | 2.5e-15 | agree |
| `transform op` | single column | 1000000 | 1.5e-14 | 2.5e-15 | agree |
| `transform specs` | single column | 1000000 | 1.5e-11 | 2.4e-15 | agree |
| `filter groups` | single column | 666000 | 0 | 0 | agree |

**Table 15. Performance: group-by, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `count plain` | table | 12.59 | 59.60 | 4.73 |
| `ndistinct plain` | table | 196.56 | 787.02 | 4.00 |
| `sum plain` | table | 12.46 | 117.39 | 9.42 |
| `mean plain` | table | 19.50 | 153.88 | 7.89 |
| `median plain` | table | 42.12 | 130.14 | 3.09 |
| `min plain` | table | 13.14 | 133.92 | 10.19 |
| `max plain` | table | 14.83 | 103.52 | 6.98 |
| `std plain` | table | 12.99 | 147.44 | 11.35 |
| `var plain` | table | 13.44 | 152.36 | 11.34 |
| `mode plain` | table | 76.21 | 102.84 | 1.35 |
| `mode_ties plain` | table | 33.44 | 77.39 | 2.31 |
| `sum two_keys` | table | 42.67 | 131.97 | 3.09 |
| `mean sorted` | table | 15.69 | 131.53 | 8.38 |
| `sum keepnull` | table | 19.90 | 202.78 | 10.19 |
| `sum dropnull` | table | 15.24 | 235.22 | 15.44 |
| `agg specs` | table | 18.30 | 130.71 | 7.14 |
| `transform specs` | table | 33.95 | 244.14 | 7.19 |
| `filter groups` | table | 34.49 | 106.15 | 3.08 |
| `count plain` | single column | 12.54 | 53.74 | 4.28 |
| `ndistinct plain` | single column | 91.11 | 528.38 | 5.80 |
| `sum plain` | single column | 17.70 | 77.16 | 4.36 |
| `mean plain` | single column | 13.65 | 82.11 | 6.01 |
| `median plain` | single column | 33.92 | 82.60 | 2.43 |
| `min plain` | single column | 21.75 | 69.73 | 3.21 |
| `max plain` | single column | 13.12 | 80.07 | 6.10 |
| `std plain` | single column | 21.05 | 101.52 | 4.82 |
| `var plain` | single column | 14.50 | 95.28 | 6.57 |
| `mode plain` | single column | 98.05 | 87.42 | 0.89 |
| `agg specs` | single column | 15.90 | 81.92 | 5.15 |
| `transform op` | single column | 11.76 | 128.97 | 10.97 |
| `transform specs` | single column | 32.17 | 130.82 | 4.07 |
| `filter groups` | single column | 18.53 | 45.23 | 2.44 |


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
`results.json`; each `--family` replaces only its own rows. `report.py` turns that file into this page and into `coverage.md`. The raw
numbers of the run in this report are in [`pandas_parity/results.json`](pandas_parity/results.json).
