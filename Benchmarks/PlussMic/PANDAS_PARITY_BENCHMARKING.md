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
[`pandas_parity/coverage.md`](PANDAS_PARITY_COVERAGE.md)).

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
PlussMic was faster in 247 calls, up to two times slower in 72, and more than two times slower in 143. The widest gap is
`fmt plain` on a table, at 339774.5 times the pandas time, so it is the first call to examine.
The slowest ten calls are `fmt plain` (339774.5 times), `diff` (20.7 times), `csmax plain` (18.7 times), `csmin plain` (18.6 times), `corr kendall` (18.0 times), `sum dropnull` (12.4 times), `dropnull all` (12.3 times), `ndistinct cases` (10.4 times), `ndistinct keepnull` (9.2 times), `var plain` (9.0 times).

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
| `sum` | single column | 1.53 | 2.57 | 1.68 |
| `mean` | single column | 1.73 | 2.55 | 1.47 |
| `std` | single column | 5.01 | 3.15 | 0.63 |
| `var` | single column | 3.63 | 3.21 | 0.88 |
| `min` | single column | 1.67 | 10.11 | 6.05 |
| `max` | single column | 1.81 | 10.10 | 5.59 |
| `median` | single column | 5.69 | 27.08 | 4.76 |
| `nunique` | single column | 3.44 | 26.88 | 7.82 |
| `corr` | single column | 7.79 | 8.16 | 1.05 |
| `cumsum` | single column | 5.41 | 1.96 | 0.36 |
| `shift` | single column | 0.80 | 0.19 | 0.24 |
| `diff` | single column | 0.78 | 16.07 | 20.68 |
| `abs` | single column | 0.71 | 0.12 | 0.17 |
| `add` | single column | 0.87 | 0.33 | 0.38 |
| `mul_scalar` | single column | 0.76 | 0.15 | 0.19 |
| `clip` | single column | 4.49 | 0.80 | 0.18 |
| `fillna` | single column | 1.56 | 1.03 | 0.66 |
| `dropna` | single column | 2.61 | 8.34 | 3.20 |
| `filter` | single column | 1.89 | 2.86 | 1.52 |
| `sort` | single column | 79.33 | 40.32 | 0.51 |
| `rank` | single column | 79.58 | 106.31 | 1.34 |
| `quantile` | single column | 7.45 | 33.17 | 4.46 |
| `rolling_mean` | single column | 10.80 | 21.08 | 1.95 |
| `ewm_mean` | single column | 6.59 | 35.80 | 5.43 |
| `sum` | table | 2.34 | 3.47 | 1.49 |
| `mean` | table | 3.63 | 3.49 | 0.96 |
| `std` | table | 8.34 | 5.17 | 0.62 |
| `corr` | table | 7.44 | 24.43 | 3.29 |
| `group_sum` | table | 9.05 | 64.74 | 7.15 |
| `group_mean` | table | 8.68 | 76.57 | 8.83 |
| `group_count` | table | 8.22 | 51.75 | 6.30 |
| `sort` | table | 94.11 | 73.65 | 0.78 |
| `filter` | table | 5.22 | 10.07 | 1.93 |
| `merge` | table | 26.61 | 71.69 | 2.69 |
| `dropna` | table | 9.83 | 17.48 | 1.78 |
| `fillna` | table | 5.55 | 1.77 | 0.32 |
| `cumsum` | table | 11.49 | 3.99 | 0.35 |
| `shift` | table | 1.41 | 0.42 | 0.30 |
| `rank` | table | 171.27 | 240.17 | 1.40 |
| `drop_duplicates` | table | 4.49 | 29.64 | 6.60 |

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
| `add scalar` | single column | 0.77 | 0.13 | 0.17 |
| `add scalar` | table | 0.56 | 0.30 | 0.53 |
| `sub scalar` | single column | 0.75 | 0.12 | 0.16 |
| `sub scalar` | table | 0.56 | 0.27 | 0.49 |
| `mul scalar` | single column | 0.78 | 0.12 | 0.15 |
| `mul scalar` | table | 0.61 | 0.26 | 0.44 |
| `div scalar` | single column | 0.78 | 0.11 | 0.15 |
| `div scalar` | table | 0.59 | 0.26 | 0.44 |
| `truediv scalar` | single column | 0.80 | 0.13 | 0.16 |
| `truediv scalar` | table | 0.58 | 0.28 | 0.49 |
| `floordiv scalar` | single column | 11.62 | 0.76 | 0.07 |
| `floordiv scalar` | table | 20.64 | 1.41 | 0.07 |
| `mod scalar` | single column | 11.14 | 1.84 | 0.17 |
| `mod scalar` | table | 21.34 | 3.67 | 0.17 |
| `pow scalar` | single column | 2.00 | 11.20 | 5.61 |
| `pow scalar` | table | 3.29 | 22.76 | 6.91 |
| `radd scalar` | single column | 0.75 | 0.48 | 0.64 |
| `radd scalar` | table | 0.58 | 0.88 | 1.51 |
| `rsub scalar` | single column | 0.75 | 0.46 | 0.61 |
| `rsub scalar` | table | 0.56 | 0.90 | 1.62 |
| `rmul scalar` | single column | 0.73 | 0.45 | 0.61 |
| `rmul scalar` | table | 0.55 | 0.86 | 1.55 |
| `rdiv scalar` | single column | 0.75 | 0.47 | 0.63 |
| `rdiv scalar` | table | 0.57 | 0.87 | 1.51 |
| `rtruediv scalar` | single column | 0.74 | 0.46 | 0.62 |
| `rtruediv scalar` | table | 0.58 | 0.95 | 1.63 |
| `rfloordiv scalar` | single column | 7.65 | 0.86 | 0.11 |
| `rfloordiv scalar` | table | 14.42 | 1.67 | 0.12 |
| `rmod scalar` | single column | 4.24 | 0.81 | 0.19 |
| `rmod scalar` | table | 7.39 | 1.56 | 0.21 |
| `rpow scalar` | single column | 8.49 | 11.20 | 1.32 |
| `rpow scalar` | table | 16.22 | 22.51 | 1.39 |
| `add shelf` | single column | 0.82 | 0.35 | 0.42 |
| `sub shelf` | single column | 0.90 | 0.36 | 0.40 |
| `mul shelf` | single column | 0.85 | 0.38 | 0.45 |
| `div shelf` | single column | 0.81 | 0.34 | 0.42 |
| `truediv shelf` | single column | 0.93 | 0.40 | 0.42 |
| `floordiv shelf` | single column | 10.01 | 0.60 | 0.06 |
| `mod shelf` | single column | 9.98 | 1.52 | 0.15 |
| `pow shelf` | single column | 10.61 | 11.18 | 1.05 |
| `add frame` | table | 0.65 | 0.93 | 1.42 |
| `sub frame` | table | 0.63 | 0.95 | 1.52 |
| `mul frame` | table | 0.60 | 0.94 | 1.58 |
| `div frame` | table | 0.60 | 0.95 | 1.59 |
| `eq scalar` | single column | 1.21 | 0.41 | 0.34 |
| `eq scalar` | table | 2.47 | 0.81 | 0.33 |
| `ne scalar` | single column | 1.23 | 0.41 | 0.33 |
| `ne scalar` | table | 2.43 | 0.85 | 0.35 |
| `lt scalar` | single column | 1.15 | 0.41 | 0.35 |
| `lt scalar` | table | 2.46 | 0.85 | 0.34 |
| `le scalar` | single column | 1.12 | 0.42 | 0.38 |
| `le scalar` | table | 2.46 | 0.85 | 0.35 |
| `gt scalar` | single column | 1.31 | 0.41 | 0.32 |
| `gt scalar` | table | 2.58 | 0.83 | 0.32 |
| `ge scalar` | single column | 1.18 | 0.41 | 0.34 |
| `ge scalar` | table | 2.41 | 0.83 | 0.34 |
| `compare scalar` | single column | 1.15 | 0.40 | 0.35 |
| `compare scalar` | table | 3.03 | 0.83 | 0.27 |
| `lt nonstrict` | table | 2.63 | 0.83 | 0.32 |
| `gt nonstrict` | table | 2.59 | 0.83 | 0.32 |
| `lt shelf` | single column | 1.97 | 0.42 | 0.21 |
| `ge shelf` | single column | 1.97 | 0.41 | 0.21 |
| `eq shelf` | single column | 1.14 | 0.15 | 0.13 |
| `ne shelf` | single column | 1.21 | 0.16 | 0.13 |
| `le shelf` | single column | 1.20 | 0.15 | 0.13 |
| `gt shelf` | single column | 1.15 | 0.15 | 0.13 |
| `lt missing` | single column | 1.11 | 0.41 | 0.37 |
| `eq missing` | single column | 1.11 | 0.58 | 0.52 |
| `ne missing` | single column | 1.22 | 0.58 | 0.48 |
| `land shelf` | single column | 1.09 | 0.43 | 0.39 |
| `land frame` | table | 1.88 | 1.22 | 0.64 |
| `lor shelf` | single column | 1.22 | 0.42 | 0.35 |
| `lor frame` | table | 2.08 | 1.28 | 0.62 |
| `lxor shelf` | single column | 1.21 | 0.39 | 0.32 |
| `lxor frame` | table | 2.29 | 1.26 | 0.55 |
| `rand shelf` | single column | 0.93 | 0.41 | 0.44 |
| `rand frame` | table | 2.47 | 1.25 | 0.50 |
| `ror shelf` | single column | 1.28 | 0.41 | 0.32 |
| `ror frame` | table | 2.55 | 1.26 | 0.49 |
| `rxor shelf` | single column | 1.20 | 0.39 | 0.33 |
| `rxor frame` | table | 2.19 | 1.27 | 0.58 |
| `abs plain` | single column | 0.76 | 0.14 | 0.19 |
| `abs plain` | table | 1.53 | 0.26 | 0.17 |
| `exp plain` | single column | 3.17 | 1.50 | 0.47 |
| `exp plain` | table | 6.02 | 2.95 | 0.49 |
| `log plain` | single column | 3.37 | 1.49 | 0.44 |
| `log plain` | table | 6.35 | 2.94 | 0.46 |
| `clip plain` | single column | 4.53 | 0.79 | 0.17 |
| `clip plain` | table | 8.40 | 1.69 | 0.20 |
| `round zero` | single column | 0.75 | 0.17 | 0.23 |
| `round zero` | table | 1.60 | 0.50 | 0.31 |
| `round two` | single column | 1.12 | 0.52 | 0.46 |
| `round two` | table | 2.31 | 1.06 | 0.46 |
| `round negative` | single column | 1.10 | 0.52 | 0.48 |
| `between open` | single column | 2.03 | 1.22 | 0.60 |
| `between closed` | single column | 1.95 | 1.24 | 0.63 |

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
| `prod plain` | single column | 2.11 | 1.33 | 0.63 |
| `skew plain` | single column | 5.32 | 4.06 | 0.76 |
| `kurtosis plain` | single column | 4.94 | 3.38 | 0.68 |
| `se mean` | single column | 7.22 | 3.05 | 0.42 |
| `std population` | single column | 5.02 | 3.16 | 0.63 |
| `var population` | single column | 3.61 | 3.16 | 0.87 |
| `std ddof2` | single column | 5.04 | 3.12 | 0.62 |
| `var ddof2` | single column | 3.65 | 2.97 | 0.81 |
| `count values` | single column | 0.43 | 2.39 | 5.54 |
| `count bool` | single column | 0.22 | 0.16 | 0.72 |
| `ndistinct dropnull` | single column | 22.06 | 188.47 | 8.54 |
| `ndistinct keepnull` | single column | 20.01 | 183.43 | 9.17 |
| `csmax plain` | single column | 0.84 | 15.67 | 18.72 |
| `csmin plain` | single column | 0.84 | 15.62 | 18.64 |
| `all mixed` | single column | 0.00 | 0.00 | 0.33 |
| `all true` | single column | 0.02 | 0.02 | 1.39 |
| `any mixed` | single column | 0.00 | 0.00 | 0.38 |
| `any false` | single column | 0.02 | 0.02 | 1.61 |
| `corr spearman` | single column | 176.25 | 200.97 | 1.14 |
| `corr kendall` | single column | 1.15 | 20.67 | 18.03 |
| `corr_with pearson` | single column | 8.46 | 6.48 | 0.77 |
| `covar ddof1` | single column | 8.34 | 5.95 | 0.71 |
| `covar ddof0` | single column | 8.44 | 5.88 | 0.70 |
| `matmul plain` | single column | 0.16 | 1.26 | 7.99 |
| `mode tied` | single column | 3.85 | 13.01 | 3.38 |
| `mode single` | single column | 4.92 | 7.99 | 1.62 |
| `percentiles five` | single column | 8.82 | 33.14 | 3.76 |
| `describe plain` | single column | 21.15 | 84.82 | 4.01 |
| `cumprod plain` | single column | 5.04 | 2.20 | 0.44 |
| `cummax plain` | single column | 5.47 | 2.03 | 0.37 |
| `cummin plain` | single column | 5.43 | 2.04 | 0.37 |
| `cumsum keepnull` | single column | 3.96 | 3.94 | 0.99 |
| `cummax keepnull` | single column | 3.83 | 3.86 | 1.01 |
| `rank lowest` | single column | 140.95 | 184.24 | 1.31 |
| `rank highest` | single column | 111.25 | 179.74 | 1.62 |
| `rank first` | single column | 110.03 | 181.78 | 1.65 |
| `rank dense` | single column | 138.66 | 177.86 | 1.28 |
| `rank descending` | single column | 148.19 | 175.76 | 1.19 |
| `rank percentage` | single column | 146.83 | 164.72 | 1.12 |
| `rank nulls_top` | single column | 77.79 | 110.70 | 1.42 |
| `rank nulls_bottom` | single column | 77.14 | 123.85 | 1.61 |
| `sum cases` | table | 2.45 | 3.62 | 1.47 |
| `sum features` | table | 67.55 | 12.88 | 0.19 |
| `mean cases` | table | 3.53 | 3.62 | 1.02 |
| `mean features` | table | 68.36 | 14.15 | 0.21 |
| `std cases` | table | 8.15 | 4.97 | 0.61 |
| `std features` | table | 90.26 | 17.89 | 0.20 |
| `var cases` | table | 5.80 | 4.97 | 0.86 |
| `var features` | table | 83.33 | 17.79 | 0.21 |
| `min cases` | table | 3.47 | 7.05 | 2.03 |
| `min features` | table | 72.05 | 13.93 | 0.19 |
| `max cases` | table | 3.36 | 7.07 | 2.10 |
| `max features` | table | 72.07 | 13.97 | 0.19 |
| `median cases` | table | 10.47 | 66.54 | 6.35 |
| `median features` | table | 141.68 | 17.79 | 0.13 |
| `count cases` | table | 1.11 | 4.21 | 3.78 |
| `count features` | table | 52.58 | 4.65 | 0.09 |
| `prod cases` | table | 4.95 | 5.76 | 1.16 |
| `prod features` | table | 67.81 | 12.92 | 0.19 |
| `skew cases` | table | 10.91 | 7.31 | 0.67 |
| `kurtosis cases` | table | 10.43 | 6.64 | 0.64 |
| `se cases` | table | 14.43 | 5.95 | 0.41 |
| `se features` | table | 128.58 | 22.26 | 0.17 |
| `std ddof0` | table | 9.27 | 6.11 | 0.66 |
| `var ddof0` | table | 7.41 | 5.97 | 0.81 |
| `sum keepnull` | table | 0.46 | 3.49 | 7.63 |
| `mean keepnull` | table | 0.45 | 3.46 | 7.65 |
| `ndistinct cases` | table | 47.12 | 490.04 | 10.40 |
| `csmax cases` | table | 4.36 | 19.97 | 4.58 |
| `csmin cases` | table | 4.33 | 19.99 | 4.62 |
| `all true` | table | 1.35 | 8.90 | 6.58 |
| `any mixed` | table | 1.24 | 7.42 | 5.99 |
| `corr_with pearson` | table | 43.85 | 140.70 | 3.21 |
| `covar ddof1` | table | 8.18 | 40.72 | 4.98 |
| `covar complete` | table | 6.44 | 40.28 | 6.26 |
| `percentiles five` | table | 17.43 | 63.48 | 3.64 |
| `describe plain` | table | 33.46 | 187.32 | 5.60 |
| `mode single` | table | 11.40 | 18.37 | 1.61 |
| `matmul plain` | table | 19.07 | 32.92 | 1.73 |
| `cumprod plain` | table | 12.92 | 4.71 | 0.36 |
| `cummax plain` | table | 13.03 | 3.93 | 0.30 |
| `cummin plain` | table | 12.82 | 3.93 | 0.31 |
| `cumsum keepnull` | table | 8.16 | 7.34 | 0.90 |
| `rank lowest` | table | 137.52 | 313.33 | 2.28 |
| `rank dense` | table | 136.45 | 302.75 | 2.22 |
| `rank descending` | table | 174.68 | 251.97 | 1.44 |
| `rank percentage` | table | 172.97 | 227.26 | 1.31 |
| `rank nulls_top` | table | 168.63 | 232.12 | 1.38 |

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
| `strip plain` | single column | 18.44 | 3.67 | 0.20 |
| `strip chars` | single column | 21.10 | 4.24 | 0.20 |
| `lstrip plain` | single column | 17.94 | 3.47 | 0.19 |
| `lstrip chars` | single column | 19.83 | 3.89 | 0.20 |
| `rstrip plain` | single column | 17.82 | 3.50 | 0.20 |
| `rstrip chars` | single column | 19.66 | 3.99 | 0.20 |
| `lower plain` | single column | 11.52 | 55.93 | 4.86 |
| `upper plain` | single column | 16.14 | 54.87 | 3.40 |
| `casefold plain` | single column | 11.45 | 56.08 | 4.90 |
| `titlecase plain` | single column | 23.83 | 73.94 | 3.10 |
| `length plain` | single column | 17.26 | 2.14 | 0.12 |
| `starts plain` | single column | 27.00 | 1.66 | 0.06 |
| `ends plain` | single column | 27.61 | 1.70 | 0.06 |
| `has literal` | single column | 17.79 | 1.85 | 0.10 |
| `has ignorecase` | single column | 22.41 | 19.87 | 0.89 |
| `has regex` | single column | 47.32 | 100.69 | 2.13 |
| `count literal` | single column | 38.80 | 200.97 | 5.18 |
| `count regex` | single column | 103.96 | 405.56 | 3.90 |
| `matches search` | single column | 34.32 | 189.77 | 5.53 |
| `matches full` | single column | 36.71 | 44.12 | 1.20 |
| `fullmatch plain` | single column | 55.49 | 220.78 | 3.98 |
| `replace literal` | single column | 21.42 | 6.06 | 0.28 |
| `replace regex` | single column | 122.60 | 416.94 | 3.40 |
| `pad left` | single column | 20.14 | 15.02 | 0.75 |
| `pad right` | single column | 20.25 | 14.20 | 0.70 |
| `pad center` | single column | 20.80 | 16.35 | 0.79 |
| `chars window` | single column | 18.85 | 87.52 | 4.64 |
| `chars tail` | single column | 17.24 | 89.33 | 5.18 |
| `chars step` | single column | 19.32 | 90.07 | 4.66 |
| `normalize nfc` | single column | 31.61 | 35.16 | 1.11 |
| `normalize nfd` | single column | 27.57 | 28.75 | 1.04 |
| `normalize nfkc` | single column | 34.73 | 35.83 | 1.03 |
| `normalize nfkd` | single column | 30.60 | 29.24 | 0.96 |
| `encode base64` | single column | 56.67 | 9.46 | 0.17 |
| `split delimiter` | single column | 141.07 | 36.94 | 0.26 |
| `split limit` | single column | 159.67 | 35.29 | 0.22 |
| `split regex` | single column | 195.15 | 265.33 | 1.36 |
| `partition plain` | single column | 164.22 | 13.73 | 0.08 |
| `extract plain` | single column | 148.19 | 221.31 | 1.49 |
| `findall plain` | single column | 155.34 | 413.46 | 2.66 |
| `indicate plain` | single column | 351.98 | 27.30 | 0.08 |
| `strip plain` | table | 35.63 | 6.43 | 0.18 |
| `lstrip plain` | table | 35.64 | 6.10 | 0.17 |
| `rstrip plain` | table | 34.83 | 6.12 | 0.18 |
| `lower plain` | table | 32.13 | 80.59 | 2.51 |
| `upper plain` | table | 39.20 | 80.15 | 2.04 |
| `casefold plain` | table | 30.90 | 92.85 | 3.00 |
| `titlecase plain` | table | 45.10 | 114.80 | 2.55 |
| `length plain` | table | 49.05 | 3.66 | 0.07 |
| `starts plain` | table | 59.58 | 3.23 | 0.05 |
| `ends plain` | table | 58.60 | 3.36 | 0.06 |
| `has literal` | table | 38.42 | 4.59 | 0.12 |
| `count literal` | table | 92.48 | 302.95 | 3.28 |
| `replace literal` | table | 46.26 | 10.70 | 0.23 |
| `pad left` | table | 46.80 | 95.15 | 2.03 |
| `chars window` | table | 42.23 | 124.50 | 2.95 |
| `normalize nfd` | table | 51.33 | 70.49 | 1.37 |
| `encode base64` | table | 114.44 | 32.40 | 0.28 |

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
| `isnat plain` | single column | 0.49 | 0.65 | 1.33 |
| `valid plain` | single column | 0.59 | 0.42 | 0.72 |
| `year plain` | single column | 6.71 | 1.57 | 0.23 |
| `month plain` | single column | 6.66 | 1.43 | 0.21 |
| `day plain` | single column | 6.64 | 1.41 | 0.21 |
| `hour plain` | single column | 6.63 | 1.57 | 0.24 |
| `minute plain` | single column | 6.64 | 1.44 | 0.22 |
| `second plain` | single column | 6.66 | 1.47 | 0.22 |
| `weekday plain` | single column | 9.78 | 1.98 | 0.20 |
| `yearday plain` | single column | 7.08 | 1.80 | 0.25 |
| `quarter plain` | single column | 7.55 | 1.52 | 0.20 |
| `week plain` | single column | 15.20 | 3.34 | 0.22 |
| `weekend plain` | single column | 10.74 | 1.84 | 0.17 |
| `month_start plain` | single column | 6.76 | 1.78 | 0.26 |
| `month_end plain` | single column | 7.87 | 2.46 | 0.31 |
| `leap plain` | single column | 10.16 | 1.88 | 0.18 |
| `weekday_name plain` | single column | 58.19 | 36.22 | 0.62 |
| `month_name plain` | single column | 51.25 | 34.93 | 0.68 |
| `fmt plain` | single column | 409.05 | 73.00 | 0.18 |
| `iso plain` | single column | 1,334.45 | 191.14 | 0.14 |
| `epoch seconds` | single column | 1.89 | 1.37 | 0.73 |
| `epoch millis` | single column | 1.98 | 1.37 | 0.69 |
| `epoch days` | single column | 2.09 | 1.37 | 0.66 |
| `span days` | single column | 6.51 | 1.48 | 0.23 |
| `span seconds` | single column | 3.97 | 1.47 | 0.37 |
| `floor hour` | single column | 3.36 | 0.70 | 0.21 |
| `ceil hour` | single column | 3.67 | 0.70 | 0.19 |
| `round hour` | single column | 46.49 | 0.81 | 0.02 |
| `floor day` | single column | 3.46 | 0.70 | 0.20 |
| `ceil day` | single column | 3.60 | 0.69 | 0.19 |
| `round day` | single column | 44.44 | 0.84 | 0.02 |
| `date plain` | single column | 5.58 | 0.74 | 0.13 |
| `time plain` | single column | 20.70 | 0.77 | 0.04 |
| `shift days` | single column | 2.16 | 1.39 | 0.64 |
| `shift months` | single column | 20.04 | 3.17 | 0.16 |
| `shift years` | single column | 20.03 | 3.18 | 0.16 |
| `shift hours` | single column | 4.91 | 0.70 | 0.14 |
| `period month` | single column | 31.85 | 1.04 | 0.03 |
| `period year` | single column | 26.57 | 1.06 | 0.04 |
| `tz hour` | single column | 187.55 | 4.56 | 0.02 |
| `tz date` | single column | 2,115.97 | 2.97 | 0.00 |
| `utc hour` | single column | 8.09 | 1.66 | 0.21 |
| `year plain` | table | 13.39 | 3.03 | 0.23 |
| `month plain` | table | 13.36 | 3.02 | 0.23 |
| `weekday plain` | table | 19.45 | 4.13 | 0.21 |
| `floor hour` | table | 6.42 | 1.45 | 0.23 |
| `fmt plain` | table | 0.00 | 99.21 | 339774.55 |
| `shift days` | table | 5.26 | 2.73 | 0.52 |
| `epoch seconds` | table | 3.63 | 2.77 | 0.76 |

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
| `isnull plain` | single column | 0.56 | 0.37 | 0.65 |
| `notnull plain` | single column | 1.02 | 0.00 | 0.00 |
| `isnan plain` | single column | 0.53 | 0.32 | 0.61 |
| `notnan plain` | single column | 0.62 | 0.68 | 1.09 |
| `isinf plain` | single column | 0.56 | 0.35 | 0.63 |
| `notinf plain` | single column | 1.02 | 0.70 | 0.69 |
| `isposinf plain` | single column | 1.35 | 1.48 | 1.10 |
| `isneginf plain` | single column | 1.38 | 1.57 | 1.14 |
| `isfinite plain` | single column | 0.99 | 0.45 | 0.45 |
| `invalid plain` | single column | 1.52 | 1.56 | 1.03 |
| `nnull plain` | single column | 0.44 | 0.51 | 1.14 |
| `nnan plain` | single column | 0.49 | 0.51 | 1.05 |
| `nposinf plain` | single column | 0.94 | 1.63 | 1.74 |
| `nneginf plain` | single column | 0.77 | 1.61 | 2.10 |
| `fillnan plain` | single column | 1.96 | 1.21 | 0.62 |
| `fillinf plain` | single column | 1.85 | 1.16 | 0.63 |
| `fillposinf plain` | single column | 2.39 | 2.51 | 1.05 |
| `fillneginf plain` | single column | 2.21 | 2.59 | 1.17 |
| `fillinvalid plain` | single column | 2.17 | 3.61 | 1.66 |
| `dropnan plain` | single column | 2.41 | 7.40 | 3.06 |
| `dropinf plain` | single column | 2.69 | 7.34 | 2.73 |
| `dropposinf plain` | single column | 2.34 | 8.33 | 3.56 |
| `dropneginf plain` | single column | 2.25 | 8.40 | 3.74 |
| `dropinvalid plain` | single column | 4.30 | 8.10 | 1.88 |
| `ffill plain` | single column | 1.43 | 4.10 | 2.88 |
| `ffill limit` | single column | 1.19 | 4.16 | 3.49 |
| `bfill plain` | single column | 1.44 | 4.05 | 2.81 |
| `bfill limit` | single column | 1.30 | 4.21 | 3.25 |
| `interp plain` | single column | 23.27 | 4.30 | 0.18 |
| `interp limit` | single column | 28.47 | 4.53 | 0.16 |
| `ffill run` | single column | 1.17 | 4.38 | 3.75 |
| `ffill run_limit` | single column | 1.15 | 3.16 | 2.74 |
| `bfill run` | single column | 1.20 | 4.12 | 3.43 |
| `bfill run_limit` | single column | 1.13 | 3.04 | 2.70 |
| `interp run` | single column | 20.50 | 4.84 | 0.24 |
| `interp run_limit` | single column | 32.33 | 3.89 | 0.12 |
| `replace number` | single column | 2.20 | 1.02 | 0.46 |
| `put shelf` | single column | 1.47 | 0.60 | 0.41 |
| `put scalar` | single column | 1.40 | 0.37 | 0.26 |
| `put null` | single column | 1.42 | 0.49 | 0.34 |
| `duplicated first` | single column | 5.83 | 34.58 | 5.93 |
| `duplicated last` | single column | 5.63 | 34.53 | 6.13 |
| `repeated plain` | single column | 5.20 | 35.34 | 6.79 |
| `distinct plain` | single column | 5.49 | 31.27 | 5.70 |
| `freq plain` | single column | 4.77 | 31.38 | 6.57 |
| `take plain` | single column | 0.26 | 0.39 | 1.52 |
| `head plain` | single column | 0.01 | 0.00 | 0.06 |
| `tail plain` | single column | 0.01 | 0.00 | 0.05 |
| `slice plain` | single column | 0.01 | 0.00 | 0.05 |
| `view plain` | single column | 0.01 | 0.00 | 0.05 |
| `top plain` | single column | 9.12 | 30.54 | 3.35 |
| `bottom plain` | single column | 7.73 | 31.19 | 4.03 |
| `isnull plain` | table | 2.09 | 0.70 | 0.33 |
| `notnull plain` | table | 2.11 | 0.01 | 0.01 |
| `isnan plain` | table | 1.36 | 6.85 | 5.04 |
| `notnan plain` | table | 1.88 | 7.48 | 3.97 |
| `isinf plain` | table | 1.63 | 6.67 | 4.09 |
| `notinf plain` | table | 2.10 | 7.45 | 3.55 |
| `isposinf plain` | table | 2.76 | 8.75 | 3.17 |
| `isneginf plain` | table | 2.52 | 8.73 | 3.47 |
| `invalid plain` | table | 2.55 | 3.13 | 1.23 |
| `fillnan plain` | table | 2.52 | 6.96 | 2.77 |
| `fillinf plain` | table | 2.42 | 6.95 | 2.87 |
| `fillposinf plain` | table | 3.62 | 8.97 | 2.48 |
| `fillneginf plain` | table | 3.31 | 8.95 | 2.71 |
| `fillinvalid plain` | table | 3.39 | 15.40 | 4.54 |
| `fillnull features` | table | 2.92 | 1.06 | 0.36 |
| `dropnan any` | table | 4.29 | 17.60 | 4.10 |
| `dropnan all` | table | 4.72 | 18.60 | 3.94 |
| `dropinf any` | table | 4.54 | 18.53 | 4.08 |
| `dropposinf any` | table | 6.03 | 20.62 | 3.42 |
| `dropneginf any` | table | 5.66 | 20.56 | 3.63 |
| `dropinvalid any` | table | 5.69 | 18.11 | 3.18 |
| `dropnull all` | table | 1.50 | 18.44 | 12.34 |
| `dropnull threshold` | table | 55.70 | 18.25 | 0.33 |
| `dropnull subset` | table | 5.62 | 14.75 | 2.62 |
| `ffill plain` | table | 3.95 | 4.48 | 1.13 |
| `ffill limit` | table | 3.93 | 4.58 | 1.17 |
| `bfill plain` | table | 3.90 | 4.54 | 1.16 |
| `bfill limit` | table | 3.91 | 4.47 | 1.14 |
| `interp plain` | table | 24.42 | 7.81 | 0.32 |
| `interp limit` | table | 29.72 | 7.84 | 0.26 |
| `replace number` | table | 2.50 | 1.01 | 0.40 |
| `mask plain` | table | 4.30 | 2.65 | 0.62 |
| `put shelf` | table | 10.92 | 6.12 | 0.56 |
| `put scalar` | table | 3.28 | 5.62 | 1.71 |
| `drop_duplicates first` | table | 4.33 | 29.80 | 6.89 |
| `drop_duplicates last` | table | 4.20 | 29.64 | 7.05 |
| `duplicated first` | table | 4.83 | 29.18 | 6.04 |
| `duplicated last` | table | 4.61 | 28.78 | 6.25 |
| `repeated plain` | table | 5.49 | 28.97 | 5.28 |
| `freq plain` | table | 9.60 | 39.50 | 4.12 |
| `take plain` | table | 0.61 | 1.71 | 2.78 |
| `head plain` | table | 0.03 | 0.00 | 0.11 |
| `tail plain` | table | 0.02 | 0.00 | 0.11 |
| `slice plain` | table | 0.02 | 0.00 | 0.09 |
| `view plain` | table | 0.02 | 0.01 | 0.26 |
| `top plain` | table | 11.88 | 67.28 | 5.67 |
| `bottom plain` | table | 10.41 | 68.12 | 6.55 |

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
| `count plain` | table | 9.27 | 49.06 | 5.29 |
| `ndistinct plain` | table | 97.37 | 289.64 | 2.97 |
| `sum plain` | table | 9.74 | 62.29 | 6.40 |
| `mean plain` | table | 9.88 | 73.40 | 7.43 |
| `median plain` | table | 29.27 | 73.85 | 2.52 |
| `min plain` | table | 10.47 | 62.59 | 5.98 |
| `max plain` | table | 10.72 | 62.13 | 5.80 |
| `std plain` | table | 10.79 | 91.35 | 8.47 |
| `var plain` | table | 10.14 | 91.01 | 8.98 |
| `mode plain` | table | 51.38 | 60.71 | 1.18 |
| `mode_ties plain` | table | 26.44 | 41.33 | 1.56 |
| `sum two_keys` | table | 27.32 | 70.43 | 2.58 |
| `mean sorted` | table | 9.91 | 73.25 | 7.39 |
| `sum keepnull` | table | 14.36 | 124.08 | 8.64 |
| `sum dropnull` | table | 10.03 | 124.61 | 12.43 |
| `agg specs` | table | 13.03 | 75.33 | 5.78 |
| `transform specs` | table | 19.41 | 140.17 | 7.22 |
| `filter groups` | table | 25.07 | 51.04 | 2.04 |
| `count plain` | single column | 7.51 | 35.58 | 4.74 |
| `ndistinct plain` | single column | 52.48 | 164.76 | 3.14 |
| `sum plain` | single column | 8.59 | 43.59 | 5.07 |
| `mean plain` | single column | 8.21 | 48.93 | 5.96 |
| `median plain` | single column | 19.12 | 49.57 | 2.59 |
| `min plain` | single column | 8.58 | 43.69 | 5.09 |
| `max plain` | single column | 8.96 | 43.65 | 4.87 |
| `std plain` | single column | 9.12 | 58.04 | 6.37 |
| `var plain` | single column | 8.59 | 57.87 | 6.73 |
| `mode plain` | single column | 48.98 | 52.45 | 1.07 |
| `agg specs` | single column | 10.07 | 54.28 | 5.39 |
| `transform op` | single column | 9.07 | 80.55 | 8.88 |
| `transform specs` | single column | 18.04 | 87.34 | 4.84 |
| `filter groups` | single column | 12.30 | 32.90 | 2.68 |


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

**Table 16. Performance: calls that were more than ten times slower than pandas, before and after the fixes**
| Family | Group | Call | Ratio before | Ratio after | PlussMic ms before | PlussMic ms after |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| core | frame | `filter` | 127.1 | 1.93 | 848.00 | 10.07 |
| core | series | `shift` | 15.3 | 0.24 | 13.00 | 0.19 |
| core | frame | `shift` | 16.7 | 0.30 | 36.00 | 0.42 |
| core | series | `quantile` | 20.8 | 4.46 | 190.60 | 33.17 |
| core | frame | `sum` | 12.2 | 1.49 | 31.30 | 3.47 |
| core | frame | `drop_duplicates` | 14.1 | 6.60 | 68.60 | 29.64 |
| reductions | series | `any__mixed` | 814.8 | 0.38 | 2.20 | 0.00 |
| reductions | series | `all__mixed` | 758.6 | 0.33 | 2.20 | 0.00 |
| reductions | series | `any__false` | 141.9 | 1.61 | 2.20 | 0.02 |
| reductions | series | `all__true` | 119.6 | 1.39 | 2.20 | 0.02 |
| reductions | frame | `sum__keepnull` | 29.3 | 7.63 | 17.30 | 3.49 |
| reductions | frame | `mean__keepnull` | 33.3 | 7.65 | 17.30 | 3.46 |
| reductions | series | `percentiles__five` | 18.1 | 3.76 | 175.50 | 33.14 |
| reductions | frame | `percentiles__five` | 17.2 | 3.64 | 349.00 | 63.48 |
| missing | frame | `mask__plain` | 83.1 | 0.62 | 524.90 | 2.65 |
| missing | frame | `put__scalar` | 123.3 | 1.71 | 543.90 | 5.62 |
| missing | frame | `put__shelf` | 41.3 | 0.56 | 544.00 | 6.12 |
| missing | frame | `dropinvalid__any` | 71.2 | 3.18 | 566.40 | 18.11 |
| missing | frame | `slice__plain` | 588.5 | 0.09 | 15.30 | 0.00 |
| missing | series | `nnull__plain` | 10.6 | 1.14 | 5.40 | 0.51 |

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

Still more than eight times slower than pandas, with the cause found and no fix yet:

- `ts().diff` (about 20 times): the call goes through four passes over the column (fill the missing cells, take the difference, test for NaN, test whether any
  is NaN) where one would do.
- `csmax` and `csmin` (about 18 times): each row is compared through the row-comparison helper one at a time; a numeric column can use a single arg-max.
- `corr` with the Kendall method (about 18 times) and `ndistinct` (about 9 times, which identifies each value by its shortest text): both build text or pair lists per value.
- Grouped `sum`, `mean`, `std`, `var`, `transform` (8 to 12 times): the groups are found through a text-keyed hash of every row before the values are reduced.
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
`results.json`; each `--family` replaces only its own rows. `report.py` turns that file into this page and into `coverage.md`. The raw
numbers of the run in this report are in [`pandas_parity/results.json`](../../PlussMic/benchmarks/pandas_parity/results.json).
