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

Table 1 counts the public methods of `Shelf`, `DataFrame` and their accessors that this comparison covers. 591 of the
701 methods are compared and agree, 1 are compared and differ, 4 have a pandas counterpart and are
not compared yet, 19 only return a value the object already holds (a count, a name or a type; listed and not timed, because timing a read of a stored number measures the clock), and 86 have no pandas counterpart (the full list, with the pandas call or the reason for each method, is in
[`PANDAS_PARITY_COVERAGE.md`](PANDAS_PARITY_COVERAGE.md)).

**Table 1. Accuracy: how many methods of each family are compared with pandas**

| Family | Methods | Compared, agree | Compared, differ | Not yet compared | Stored value, not timed | No pandas equivalent |
| --- | --- | --- | --- | --- | --- | --- |
| Shelf | 175 | 140 | 0 | 0 | 6 | 29 |
| DataFrame | 200 | 154 | 0 | 4 | 8 | 34 |
| Shelf text | 24 | 23 | 0 | 0 | 0 | 1 |
| DataFrame text | 24 | 23 | 0 | 0 | 0 | 1 |
| Shelf calendar | 32 | 31 | 1 | 0 | 0 | 0 |
| DataFrame calendar | 32 | 32 | 0 | 0 | 0 | 0 |
| Shelf time series | 28 | 23 | 0 | 0 | 0 | 5 |
| DataFrame time series | 33 | 27 | 0 | 0 | 0 | 6 |
| DataFrame resample | 11 | 11 | 0 | 0 | 0 | 0 |
| DataFrame window | 5 | 5 | 0 | 0 | 0 | 0 |
| Shelf group | 14 | 14 | 0 | 0 | 0 | 0 |
| DataFrame group | 16 | 15 | 0 | 0 | 0 | 1 |
| Shelf sort | 3 | 2 | 0 | 0 | 0 | 1 |
| DataFrame sort | 11 | 10 | 0 | 0 | 0 | 1 |
| Shelf labels | 24 | 23 | 0 | 0 | 0 | 1 |
| DataFrame labels | 32 | 30 | 0 | 0 | 2 | 0 |
| Shelf cast | 4 | 4 | 0 | 0 | 0 | 0 |
| DataFrame cast | 4 | 4 | 0 | 0 | 0 | 0 |
| DataFrame contingency | 11 | 6 | 0 | 0 | 3 | 2 |
| DataFrame column selection | 8 | 8 | 0 | 0 | 0 | 0 |
| DataFrame case selection | 7 | 6 | 0 | 0 | 0 | 1 |
| DataFrame SQL | 2 | 0 | 0 | 0 | 0 | 2 |
| DataFrame prepared SQL | 1 | 0 | 0 | 0 | 0 | 1 |
| **All** | **701** | **591** | **1** | **4** | **19** | **86** |

## Summary

Across 848 calls, 847 agree and 1 do not. The largest relative difference among calls that have values to compare is 5.0e-01 (`span days_reversed`).
PlussMic was faster in 670 calls, up to two times slower in 145, and more than two times slower in 32. The widest gap is
`transform cells` on a single column, at 15.4 times the pandas time, so it is the first call to examine.
The slowest ten calls are `transform cells` (15.4 times), `map cells` (14.9 times), `labels_map tag` (12.5 times), `map cells` (12.5 times), `label_map tag` (5.5 times), `align plain` (4.8 times), `align plain` (4.3 times), `stack plain` (4.0 times), `resampler last` (3.9 times), `isnull plain` (3.7 times).

## Where the two libraries differ by design

31 calls are counted as agreeing with a stated difference. A comparison, a logical operation or a similar call on a cell that is
missing returns a missing cell in PlussMic, and returns false in pandas (true for not-equal). The comparison pages of the
reference describe this: a missing value is never equal or unequal to anything, including another missing value. For these calls
the cells that are not missing are compared with the 1e-8 rule, and the missing cells of the result must be exactly the missing cells
of the input. The calls are: `eq scalar` (table), `ne scalar` (table), `lt scalar` (table), `le scalar` (table), `gt scalar` (table), `ge scalar` (table), `compare scalar` (table), `lt nonstrict` (table), `gt nonstrict` (table), `lt missing` (single column), `eq missing` (single column), `ne missing` (single column), `land frame` (table), `lor frame` (table), `lxor frame` (table), `rand frame` (table), `ror frame` (table), `rxor frame` (table), `eq exact` (single column), `eq exact` (table), `ne exact` (single column), `ne exact` (table), `lt exact` (single column), `lt exact` (table), `le exact` (single column), `le exact` (table), `gt exact` (single column), `gt exact` (table), `ge exact` (single column), `ge exact` (table), `has number` (table).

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
| `rolling_mean` | single column | 1000000 | 4.5e-13 | 4.0e-13 | agree |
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
| `sum` | single column | 1.56 | 2.55 | 1.63 |
| `mean` | single column | 1.76 | 2.51 | 1.43 |
| `std` | single column | 4.88 | 3.12 | 0.64 |
| `var` | single column | 3.68 | 3.13 | 0.85 |
| `min` | single column | 1.76 | 1.06 | 0.60 |
| `max` | single column | 1.69 | 1.06 | 0.63 |
| `median` | single column | 5.93 | 4.12 | 0.70 |
| `nunique` | single column | 3.28 | 2.10 | 0.64 |
| `corr` | single column | 7.60 | 2.33 | 0.31 |
| `cumsum` | single column | 5.35 | 2.00 | 0.37 |
| `shift` | single column | 0.71 | 0.18 | 0.26 |
| `diff` | single column | 0.74 | 0.50 | 0.68 |
| `abs` | single column | 0.67 | 0.13 | 0.19 |
| `add` | single column | 0.78 | 0.29 | 0.37 |
| `mul_scalar` | single column | 0.69 | 0.10 | 0.14 |
| `clip` | single column | 4.92 | 0.77 | 0.16 |
| `fillna` | single column | 1.49 | 1.05 | 0.71 |
| `dropna` | single column | 2.40 | 1.39 | 0.58 |
| `filter` | single column | 1.84 | 1.30 | 0.70 |
| `sort` | single column | 77.59 | 34.77 | 0.45 |
| `rank` | single column | 76.91 | 67.24 | 0.87 |
| `quantile` | single column | 7.04 | 6.69 | 0.95 |
| `rolling_mean` | single column | 10.24 | 10.86 | 1.06 |
| `ewm_mean` | single column | 6.53 | 2.38 | 0.36 |
| `sum` | table | 2.13 | 0.42 | 0.20 |
| `mean` | table | 3.84 | 0.42 | 0.11 |
| `std` | table | 8.51 | 1.60 | 0.19 |
| `corr` | table | 7.49 | 2.58 | 0.34 |
| `group_sum` | table | 8.87 | 4.24 | 0.48 |
| `group_mean` | table | 8.54 | 4.31 | 0.50 |
| `group_count` | table | 8.88 | 5.84 | 0.66 |
| `sort` | table | 93.16 | 33.43 | 0.36 |
| `filter` | table | 5.34 | 2.46 | 0.46 |
| `merge` | table | 27.85 | 28.68 | 1.03 |
| `dropna` | table | 9.49 | 3.51 | 0.37 |
| `fillna` | table | 4.95 | 1.86 | 0.38 |
| `cumsum` | table | 11.77 | 4.17 | 0.35 |
| `shift` | table | 1.40 | 0.48 | 0.34 |
| `rank` | table | 171.06 | 142.76 | 0.83 |
| `drop_duplicates` | table | 4.04 | 4.15 | 1.03 |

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
| `add scalar` | single column | 1.02 | 0.14 | 0.14 |
| `add scalar` | table | 0.61 | 0.27 | 0.44 |
| `sub scalar` | single column | 0.99 | 0.11 | 0.12 |
| `sub scalar` | table | 0.60 | 0.24 | 0.40 |
| `mul scalar` | single column | 0.76 | 0.11 | 0.15 |
| `mul scalar` | table | 0.55 | 0.24 | 0.44 |
| `div scalar` | single column | 0.77 | 0.11 | 0.14 |
| `div scalar` | table | 0.55 | 0.23 | 0.42 |
| `truediv scalar` | single column | 0.74 | 0.11 | 0.15 |
| `truediv scalar` | table | 0.56 | 0.24 | 0.43 |
| `floordiv scalar` | single column | 11.10 | 0.73 | 0.07 |
| `floordiv scalar` | table | 20.63 | 1.40 | 0.07 |
| `mod scalar` | single column | 11.17 | 1.83 | 0.16 |
| `mod scalar` | table | 20.59 | 3.31 | 0.16 |
| `pow scalar` | single column | 2.01 | 1.48 | 0.74 |
| `pow scalar` | table | 3.17 | 2.44 | 0.77 |
| `radd scalar` | single column | 0.71 | 0.46 | 0.65 |
| `radd scalar` | table | 0.55 | 0.86 | 1.57 |
| `rsub scalar` | single column | 0.69 | 0.46 | 0.67 |
| `rsub scalar` | table | 0.55 | 0.86 | 1.57 |
| `rmul scalar` | single column | 0.68 | 0.44 | 0.65 |
| `rmul scalar` | table | 0.54 | 0.86 | 1.59 |
| `rdiv scalar` | single column | 0.68 | 0.45 | 0.66 |
| `rdiv scalar` | table | 0.54 | 0.87 | 1.60 |
| `rtruediv scalar` | single column | 0.69 | 0.45 | 0.65 |
| `rtruediv scalar` | table | 0.54 | 0.85 | 1.57 |
| `rfloordiv scalar` | single column | 7.53 | 0.86 | 0.11 |
| `rfloordiv scalar` | table | 14.24 | 1.66 | 0.12 |
| `rmod scalar` | single column | 4.00 | 0.77 | 0.19 |
| `rmod scalar` | table | 7.22 | 1.49 | 0.21 |
| `rpow scalar` | single column | 8.08 | 11.02 | 1.36 |
| `rpow scalar` | table | 15.60 | 21.74 | 1.39 |
| `add shelf` | single column | 0.75 | 0.33 | 0.44 |
| `sub shelf` | single column | 0.73 | 0.30 | 0.41 |
| `mul shelf` | single column | 0.74 | 0.32 | 0.43 |
| `div shelf` | single column | 0.74 | 0.32 | 0.44 |
| `truediv shelf` | single column | 0.78 | 0.33 | 0.42 |
| `floordiv shelf` | single column | 9.54 | 0.59 | 0.06 |
| `mod shelf` | single column | 9.98 | 1.36 | 0.14 |
| `pow shelf` | single column | 10.44 | 11.00 | 1.05 |
| `add frame` | table | 0.58 | 0.88 | 1.51 |
| `sub frame` | table | 0.57 | 0.88 | 1.54 |
| `mul frame` | table | 0.57 | 0.91 | 1.59 |
| `div frame` | table | 0.57 | 0.90 | 1.57 |
| `eq scalar` | single column | 1.06 | 0.37 | 0.35 |
| `eq scalar` | table | 2.24 | 0.74 | 0.33 |
| `ne scalar` | single column | 1.06 | 0.36 | 0.34 |
| `ne scalar` | table | 2.45 | 0.76 | 0.31 |
| `lt scalar` | single column | 1.04 | 0.37 | 0.35 |
| `lt scalar` | table | 2.41 | 0.77 | 0.32 |
| `le scalar` | single column | 1.09 | 0.37 | 0.34 |
| `le scalar` | table | 2.25 | 0.85 | 0.38 |
| `gt scalar` | single column | 1.06 | 0.37 | 0.35 |
| `gt scalar` | table | 2.31 | 0.86 | 0.37 |
| `ge scalar` | single column | 1.07 | 0.36 | 0.34 |
| `ge scalar` | table | 2.33 | 0.84 | 0.36 |
| `compare scalar` | single column | 1.18 | 0.37 | 0.31 |
| `compare scalar` | table | 2.32 | 0.85 | 0.37 |
| `lt nonstrict` | table | 2.39 | 0.82 | 0.34 |
| `gt nonstrict` | table | 2.45 | 0.86 | 0.35 |
| `lt shelf` | single column | 1.84 | 0.36 | 0.19 |
| `ge shelf` | single column | 1.84 | 0.34 | 0.19 |
| `eq shelf` | single column | 1.11 | 0.16 | 0.14 |
| `ne shelf` | single column | 1.14 | 0.16 | 0.14 |
| `le shelf` | single column | 1.12 | 0.15 | 0.14 |
| `gt shelf` | single column | 1.08 | 0.16 | 0.14 |
| `lt missing` | single column | 1.09 | 0.38 | 0.34 |
| `eq missing` | single column | 1.09 | 0.53 | 0.49 |
| `ne missing` | single column | 1.12 | 0.54 | 0.48 |
| `land shelf` | single column | 1.12 | 0.36 | 0.33 |
| `land frame` | table | 2.11 | 1.28 | 0.61 |
| `lor shelf` | single column | 0.96 | 0.38 | 0.40 |
| `lor frame` | table | 1.97 | 1.19 | 0.61 |
| `lxor shelf` | single column | 0.90 | 0.36 | 0.41 |
| `lxor frame` | table | 2.17 | 1.21 | 0.56 |
| `rand shelf` | single column | 0.96 | 0.37 | 0.39 |
| `rand frame` | table | 2.06 | 1.15 | 0.56 |
| `ror shelf` | single column | 0.90 | 0.37 | 0.41 |
| `ror frame` | table | 2.01 | 1.19 | 0.59 |
| `rxor shelf` | single column | 1.01 | 0.37 | 0.36 |
| `rxor frame` | table | 2.07 | 1.16 | 0.56 |
| `abs plain` | single column | 0.64 | 0.10 | 0.16 |
| `abs plain` | table | 1.38 | 0.22 | 0.16 |
| `exp plain` | single column | 3.14 | 1.44 | 0.46 |
| `exp plain` | table | 6.06 | 2.92 | 0.48 |
| `log plain` | single column | 3.16 | 1.46 | 0.46 |
| `log plain` | table | 5.94 | 2.89 | 0.49 |
| `clip plain` | single column | 3.91 | 0.76 | 0.20 |
| `clip plain` | table | 7.07 | 1.62 | 0.23 |
| `round zero` | single column | 0.65 | 0.14 | 0.21 |
| `round zero` | table | 1.38 | 0.49 | 0.36 |
| `round two` | single column | 1.00 | 0.47 | 0.47 |
| `round two` | table | 2.08 | 1.10 | 0.53 |
| `round negative` | single column | 0.97 | 0.47 | 0.48 |
| `between open` | single column | 1.67 | 1.13 | 0.67 |
| `between closed` | single column | 1.70 | 1.11 | 0.65 |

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
| `prod plain` | single column | 1.54 | 1.24 | 0.80 |
| `skew plain` | single column | 4.54 | 3.65 | 0.80 |
| `kurtosis plain` | single column | 4.57 | 3.31 | 0.72 |
| `se mean` | single column | 7.12 | 2.92 | 0.41 |
| `std population` | single column | 4.62 | 3.05 | 0.66 |
| `var population` | single column | 3.42 | 3.05 | 0.89 |
| `std ddof2` | single column | 4.67 | 2.91 | 0.62 |
| `var ddof2` | single column | 3.41 | 2.88 | 0.84 |
| `count values` | single column | 0.47 | 0.06 | 0.12 |
| `count bool` | single column | 0.21 | 0.15 | 0.73 |
| `ndistinct dropnull` | single column | 19.87 | 29.10 | 1.46 |
| `ndistinct keepnull` | single column | 18.43 | 29.23 | 1.59 |
| `csmax plain` | single column | 0.81 | 1.38 | 1.71 |
| `csmin plain` | single column | 0.81 | 1.39 | 1.72 |
| `all mixed` | single column | 0.00 | 0.00 | 0.19 |
| `all true` | single column | 0.02 | 0.02 | 1.38 |
| `any mixed` | single column | 0.00 | 0.00 | 0.19 |
| `any false` | single column | 0.01 | 0.02 | 1.61 |
| `corr spearman` | single column | 170.34 | 187.19 | 1.10 |
| `corr kendall` | single column | 0.77 | 0.68 | 0.88 |
| `corr_with pearson` | single column | 7.07 | 2.10 | 0.30 |
| `covar ddof1` | single column | 7.02 | 2.11 | 0.30 |
| `covar ddof0` | single column | 7.05 | 2.11 | 0.30 |
| `matmul plain` | single column | 0.14 | 0.12 | 0.84 |
| `mode tied` | single column | 3.32 | 4.13 | 1.24 |
| `mode single` | single column | 4.58 | 3.67 | 0.80 |
| `percentiles five` | single column | 8.06 | 9.32 | 1.16 |
| `describe plain` | single column | 18.89 | 8.96 | 0.47 |
| `cumprod plain` | single column | 4.81 | 2.12 | 0.44 |
| `cummax plain` | single column | 5.23 | 1.94 | 0.37 |
| `cummin plain` | single column | 5.23 | 1.98 | 0.38 |
| `cumsum keepnull` | single column | 3.89 | 3.81 | 0.98 |
| `cummax keepnull` | single column | 3.88 | 3.80 | 0.98 |
| `rank lowest` | single column | 109.50 | 77.16 | 0.70 |
| `rank highest` | single column | 108.05 | 77.10 | 0.71 |
| `rank first` | single column | 108.18 | 77.05 | 0.71 |
| `rank dense` | single column | 108.16 | 77.14 | 0.71 |
| `rank descending` | single column | 117.25 | 77.13 | 0.66 |
| `rank percentage` | single column | 110.26 | 77.11 | 0.70 |
| `rank nulls_top` | single column | 72.82 | 69.53 | 0.95 |
| `rank nulls_bottom` | single column | 75.00 | 69.63 | 0.93 |
| `sum cases` | table | 2.35 | 0.42 | 0.18 |
| `sum features` | table | 66.49 | 12.21 | 0.18 |
| `mean cases` | table | 3.90 | 0.40 | 0.10 |
| `mean features` | table | 66.99 | 13.17 | 0.20 |
| `std cases` | table | 7.97 | 1.57 | 0.20 |
| `std features` | table | 88.40 | 18.68 | 0.21 |
| `var cases` | table | 5.73 | 1.57 | 0.27 |
| `var features` | table | 81.92 | 17.65 | 0.22 |
| `min cases` | table | 3.28 | 1.26 | 0.38 |
| `min features` | table | 70.80 | 12.48 | 0.18 |
| `max cases` | table | 3.54 | 1.26 | 0.36 |
| `max features` | table | 70.38 | 12.46 | 0.18 |
| `median cases` | table | 9.96 | 4.06 | 0.41 |
| `median features` | table | 138.68 | 16.18 | 0.12 |
| `count cases` | table | 1.04 | 0.06 | 0.06 |
| `count features` | table | 51.54 | 4.60 | 0.09 |
| `prod cases` | table | 4.29 | 1.30 | 0.30 |
| `prod features` | table | 65.69 | 12.80 | 0.19 |
| `skew cases` | table | 10.01 | 7.11 | 0.71 |
| `kurtosis cases` | table | 10.48 | 6.48 | 0.62 |
| `se cases` | table | 14.03 | 5.84 | 0.42 |
| `se features` | table | 125.15 | 21.13 | 0.17 |
| `std ddof0` | table | 8.89 | 5.85 | 0.66 |
| `var ddof0` | table | 6.89 | 5.76 | 0.84 |
| `sum keepnull` | table | 0.45 | 0.41 | 0.91 |
| `mean keepnull` | table | 0.45 | 0.42 | 0.94 |
| `ndistinct cases` | table | 43.96 | 60.90 | 1.39 |
| `csmax cases` | table | 4.19 | 2.01 | 0.48 |
| `csmin cases` | table | 4.11 | 2.19 | 0.53 |
| `all true` | table | 1.19 | 0.65 | 0.55 |
| `any mixed` | table | 1.16 | 0.02 | 0.02 |
| `corr_with pearson` | table | 40.39 | 4.97 | 0.12 |
| `covar ddof1` | table | 7.97 | 2.31 | 0.29 |
| `covar complete` | table | 6.21 | 3.21 | 0.52 |
| `percentiles five` | table | 16.96 | 20.32 | 1.20 |
| `describe plain` | table | 30.85 | 9.83 | 0.32 |
| `mode single` | table | 11.01 | 8.20 | 0.74 |
| `matmul plain` | table | 17.52 | 21.40 | 1.22 |
| `cumprod plain` | table | 12.41 | 4.42 | 0.36 |
| `cummax plain` | table | 12.25 | 3.82 | 0.31 |
| `cummin plain` | table | 12.23 | 3.85 | 0.31 |
| `cumsum keepnull` | table | 7.83 | 7.24 | 0.92 |
| `rank lowest` | table | 133.32 | 149.45 | 1.12 |
| `rank dense` | table | 133.85 | 149.52 | 1.12 |
| `rank descending` | table | 170.27 | 139.15 | 0.82 |
| `rank percentage` | table | 167.76 | 139.16 | 0.83 |
| `rank nulls_top` | table | 163.95 | 142.87 | 0.87 |

## Text

The text calls run on the first 200,000 rows of a text column built the same way on both sides: three spellings of "item", a number and a
suffix, with spaces around them, and one row in 50 missing. The `normalize` and `encode` calls run on a second column that mixes the composed and
the decomposed spelling of "café". The `indicate` call runs on a third column of two tags from a list of six, separated by a bar.
A text result is compared through a checksum of each string (the crc32 of its bytes plus 2^32 times its length), which both sides compute after
the clock stops, so a result agrees only when every string is the same.

85 of the 85 calls in this family agree. Table 8 gives the accuracy of each call and Table 9 its time.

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
| `split delimiter` | table | 200000 | 0 | 0 | agree |
| `split limit` | table | 200000 | 0 | 0 | agree |
| `split regex` | table | 200000 | 0 | 0 | agree |
| `partition plain` | table | 200000 | 0 | 0 | agree |
| `extract plain` | table | 200000 | 0 | 0 | agree |
| `findall plain` | table | 200000 | 0 | 0 | agree |
| `indicate plain` | table | 200000 | 0 | 0 | agree |
| `matches search` | table | 200000 | 0 | 0 | agree |
| `fullmatch plain` | table | 200000 | 0 | 0 | agree |
| `direct_strip plain` | single column | 200000 | 0 | 0 | agree |
| `direct_lstrip plain` | single column | 200000 | 0 | 0 | agree |
| `direct_rstrip plain` | single column | 200000 | 0 | 0 | agree |
| `direct_lower plain` | single column | 200000 | 0 | 0 | agree |
| `direct_upper plain` | single column | 200000 | 0 | 0 | agree |
| `direct_casefold plain` | single column | 200000 | 0 | 0 | agree |
| `direct_titlecase plain` | single column | 200000 | 0 | 0 | agree |
| `direct_starts plain` | single column | 200000 | 0 | 0 | agree |
| `direct_ends plain` | single column | 200000 | 0 | 0 | agree |
| `direct_matches search` | single column | 200000 | 0 | 0 | agree |
| `direct_fullmatch plain` | single column | 200000 | 0 | 0 | agree |
| `direct_pad left` | single column | 200000 | 0 | 0 | agree |
| `direct_chars window` | single column | 200000 | 0 | 0 | agree |
| `direct_normalize nfd` | single column | 200000 | 0 | 0 | agree |
| `direct_split delimiter` | single column | 200000 | 0 | 0 | agree |
| `direct_partition plain` | single column | 200000 | 0 | 0 | agree |
| `direct_extract plain` | single column | 200000 | 0 | 0 | agree |
| `direct_indicate plain` | single column | 200000 | 0 | 0 | agree |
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
| `strip plain` | single column | 17.70 | 1.77 | 0.10 |
| `strip chars` | single column | 20.22 | 4.17 | 0.21 |
| `lstrip plain` | single column | 17.10 | 1.72 | 0.10 |
| `lstrip chars` | single column | 19.17 | 3.74 | 0.19 |
| `rstrip plain` | single column | 17.11 | 1.71 | 0.10 |
| `rstrip chars` | single column | 18.30 | 3.88 | 0.21 |
| `lower plain` | single column | 10.95 | 2.07 | 0.19 |
| `upper plain` | single column | 15.50 | 2.21 | 0.14 |
| `casefold plain` | single column | 11.07 | 2.21 | 0.20 |
| `titlecase plain` | single column | 23.66 | 19.76 | 0.84 |
| `length plain` | single column | 16.99 | 2.06 | 0.12 |
| `starts plain` | single column | 26.60 | 1.60 | 0.06 |
| `ends plain` | single column | 27.18 | 1.65 | 0.06 |
| `has literal` | single column | 17.42 | 1.80 | 0.10 |
| `has ignorecase` | single column | 21.97 | 18.60 | 0.85 |
| `has regex` | single column | 46.06 | 31.23 | 0.68 |
| `count literal` | single column | 38.57 | 27.27 | 0.71 |
| `count regex` | single column | 105.74 | 105.54 | 1.00 |
| `matches search` | single column | 33.98 | 16.70 | 0.49 |
| `matches full` | single column | 36.10 | 13.80 | 0.38 |
| `fullmatch plain` | single column | 54.83 | 56.42 | 1.03 |
| `replace literal` | single column | 21.20 | 5.89 | 0.28 |
| `replace regex` | single column | 121.79 | 132.46 | 1.09 |
| `pad left` | single column | 19.75 | 14.44 | 0.73 |
| `pad right` | single column | 19.79 | 13.71 | 0.69 |
| `pad center` | single column | 20.55 | 15.87 | 0.77 |
| `chars window` | single column | 18.56 | 2.51 | 0.14 |
| `chars tail` | single column | 17.24 | 2.19 | 0.13 |
| `chars step` | single column | 18.91 | 3.58 | 0.19 |
| `normalize nfc` | single column | 30.50 | 10.99 | 0.36 |
| `normalize nfd` | single column | 26.73 | 9.85 | 0.37 |
| `normalize nfkc` | single column | 32.58 | 10.74 | 0.33 |
| `normalize nfkd` | single column | 27.82 | 11.83 | 0.43 |
| `encode base64` | single column | 52.73 | 9.16 | 0.17 |
| `split delimiter` | single column | 122.61 | 33.22 | 0.27 |
| `split limit` | single column | 145.59 | 33.07 | 0.23 |
| `split regex` | single column | 184.62 | 253.65 | 1.37 |
| `partition plain` | single column | 152.49 | 11.59 | 0.08 |
| `extract plain` | single column | 116.83 | 78.35 | 0.67 |
| `findall plain` | single column | 117.35 | 128.65 | 1.10 |
| `indicate plain` | single column | 337.14 | 28.01 | 0.08 |
| `split delimiter` | table | 125.61 | 33.36 | 0.27 |
| `split limit` | table | 148.48 | 32.90 | 0.22 |
| `split regex` | table | 186.11 | 253.70 | 1.36 |
| `partition plain` | table | 151.59 | 11.60 | 0.08 |
| `extract plain` | table | 118.09 | 80.04 | 0.68 |
| `findall plain` | table | 117.38 | 128.93 | 1.10 |
| `indicate plain` | table | 333.88 | 27.54 | 0.08 |
| `matches search` | table | 68.41 | 49.64 | 0.73 |
| `fullmatch plain` | table | 88.85 | 60.02 | 0.68 |
| `direct_strip plain` | single column | 16.38 | 1.79 | 0.11 |
| `direct_lstrip plain` | single column | 16.07 | 1.72 | 0.11 |
| `direct_rstrip plain` | single column | 16.25 | 1.71 | 0.11 |
| `direct_lower plain` | single column | 10.28 | 2.12 | 0.21 |
| `direct_upper plain` | single column | 14.73 | 2.17 | 0.15 |
| `direct_casefold plain` | single column | 10.25 | 2.14 | 0.21 |
| `direct_titlecase plain` | single column | 22.68 | 19.33 | 0.85 |
| `direct_starts plain` | single column | 26.67 | 1.60 | 0.06 |
| `direct_ends plain` | single column | 27.14 | 1.65 | 0.06 |
| `direct_matches search` | single column | 33.58 | 40.87 | 1.22 |
| `direct_fullmatch plain` | single column | 54.37 | 45.11 | 0.83 |
| `direct_pad left` | single column | 18.52 | 14.47 | 0.78 |
| `direct_chars window` | single column | 17.44 | 2.50 | 0.14 |
| `direct_normalize nfd` | single column | 26.90 | 10.70 | 0.40 |
| `direct_split delimiter` | single column | 128.93 | 33.53 | 0.26 |
| `direct_partition plain` | single column | 152.08 | 11.50 | 0.08 |
| `direct_extract plain` | single column | 120.34 | 82.89 | 0.69 |
| `direct_indicate plain` | single column | 337.07 | 27.61 | 0.08 |
| `strip plain` | table | 34.70 | 3.24 | 0.09 |
| `lstrip plain` | table | 33.93 | 3.17 | 0.09 |
| `rstrip plain` | table | 33.59 | 3.15 | 0.09 |
| `lower plain` | table | 30.25 | 11.99 | 0.40 |
| `upper plain` | table | 37.88 | 12.31 | 0.33 |
| `casefold plain` | table | 29.99 | 11.84 | 0.39 |
| `titlecase plain` | table | 42.62 | 31.16 | 0.73 |
| `length plain` | table | 46.23 | 3.58 | 0.08 |
| `starts plain` | table | 56.00 | 3.16 | 0.06 |
| `ends plain` | table | 56.74 | 3.29 | 0.06 |
| `has literal` | table | 36.88 | 4.48 | 0.12 |
| `count literal` | table | 88.56 | 82.24 | 0.93 |
| `replace literal` | table | 43.80 | 9.88 | 0.23 |
| `pad left` | table | 45.65 | 28.25 | 0.62 |
| `chars window` | table | 41.44 | 4.81 | 0.12 |
| `normalize nfd` | table | 50.18 | 20.48 | 0.41 |
| `encode base64` | table | 107.66 | 30.49 | 0.28 |

## Dates and times

The date calls run on the first 500,000 rows of a column of instants that start at 2020-09-13 12:26:40 UTC and advance by 2,113 seconds a row,
so they cross about 33 years including leap days, month ends and daylight-saving changes, with one row in 40 missing. A second column is 36 hours
later. A result that is a timestamp is compared as whole seconds since the epoch, and a text result through a checksum of each string. The pandas
side converts time zones with Python's `zoneinfo` rules: pandas's default time zone handling stops its daylight-saving table at the year 2037, and
this data runs past it. `span` in days is a count of whole days in PlussMic (the reference says so), so it is compared with the whole days of
pandas's time difference.

75 of the 76 calls in this family agree. Table 10 gives the accuracy of each call and Table 11 its time.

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
| `localize new_york` | single column | 500000 | 0 | 0 | agree |
| `span days_reversed` | single column | 500000 | 1.0e+00 | 5.0e-01 | differs |
| `localize new_york` | table | 500000 | 0 | 0 | agree |
| `isnat plain` | table | 500000 | 0 | 0 | agree |
| `valid plain` | table | 500000 | 0 | 0 | agree |
| `day plain` | table | 500000 | 0 | 0 | agree |
| `hour plain` | table | 500000 | 0 | 0 | agree |
| `minute plain` | table | 500000 | 0 | 0 | agree |
| `second plain` | table | 500000 | 0 | 0 | agree |
| `yearday plain` | table | 500000 | 0 | 0 | agree |
| `quarter plain` | table | 500000 | 0 | 0 | agree |
| `week plain` | table | 500000 | 0 | 0 | agree |
| `weekend plain` | table | 500000 | 0 | 0 | agree |
| `month_start plain` | table | 500000 | 0 | 0 | agree |
| `month_end plain` | table | 500000 | 0 | 0 | agree |
| `leap plain` | table | 500000 | 0 | 0 | agree |
| `weekday_name plain` | table | 500000 | 0 | 0 | agree |
| `month_name plain` | table | 500000 | 0 | 0 | agree |
| `iso plain` | table | 500000 | 0 | 0 | agree |
| `span days` | table | 500000 | 0 | 0 | agree |
| `ceil hour` | table | 500000 | 0 | 0 | agree |
| `round hour` | table | 500000 | 0 | 0 | agree |
| `date plain` | table | 500000 | 0 | 0 | agree |
| `time plain` | table | 500000 | 0 | 0 | agree |
| `period month` | table | 500000 | 0 | 0 | agree |
| `tz hour` | table | 500000 | 0 | 0 | agree |
| `utc hour` | table | 500000 | 0 | 0 | agree |

**Table 11. Performance: dates and times, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `isnat plain` | single column | 0.24 | 0.57 | 2.36 |
| `valid plain` | single column | 0.43 | 0.39 | 0.92 |
| `year plain` | single column | 6.39 | 1.31 | 0.20 |
| `month plain` | single column | 6.39 | 1.31 | 0.21 |
| `day plain` | single column | 6.36 | 1.31 | 0.21 |
| `hour plain` | single column | 6.36 | 1.31 | 0.21 |
| `minute plain` | single column | 6.42 | 1.31 | 0.20 |
| `second plain` | single column | 6.35 | 1.31 | 0.21 |
| `weekday plain` | single column | 9.53 | 1.85 | 0.19 |
| `yearday plain` | single column | 7.00 | 1.67 | 0.24 |
| `quarter plain` | single column | 7.25 | 1.42 | 0.20 |
| `week plain` | single column | 14.62 | 3.21 | 0.22 |
| `weekend plain` | single column | 10.28 | 1.69 | 0.16 |
| `month_start plain` | single column | 6.57 | 1.68 | 0.26 |
| `month_end plain` | single column | 7.04 | 2.36 | 0.33 |
| `leap plain` | single column | 9.11 | 1.81 | 0.20 |
| `weekday_name plain` | single column | 55.34 | 35.56 | 0.64 |
| `month_name plain` | single column | 49.27 | 34.37 | 0.70 |
| `fmt plain` | single column | 405.56 | 71.52 | 0.18 |
| `iso plain` | single column | 1,342.26 | 185.82 | 0.14 |
| `epoch seconds` | single column | 1.67 | 1.43 | 0.86 |
| `epoch millis` | single column | 1.93 | 1.38 | 0.71 |
| `epoch days` | single column | 1.97 | 1.34 | 0.68 |
| `span days` | single column | 5.91 | 1.35 | 0.23 |
| `span seconds` | single column | 3.60 | 1.35 | 0.38 |
| `floor hour` | single column | 2.94 | 0.66 | 0.23 |
| `ceil hour` | single column | 3.07 | 0.64 | 0.21 |
| `round hour` | single column | 44.77 | 0.74 | 0.02 |
| `floor day` | single column | 2.81 | 0.66 | 0.23 |
| `ceil day` | single column | 3.17 | 0.64 | 0.20 |
| `round day` | single column | 45.50 | 0.76 | 0.02 |
| `date plain` | single column | 5.49 | 0.64 | 0.12 |
| `time plain` | single column | 21.39 | 0.69 | 0.03 |
| `shift days` | single column | 2.31 | 1.25 | 0.54 |
| `shift months` | single column | 19.01 | 2.95 | 0.16 |
| `shift years` | single column | 18.83 | 2.95 | 0.16 |
| `shift hours` | single column | 4.50 | 0.69 | 0.15 |
| `period month` | single column | 29.54 | 0.98 | 0.03 |
| `period year` | single column | 25.43 | 0.97 | 0.04 |
| `tz hour` | single column | 182.24 | 4.38 | 0.02 |
| `tz date` | single column | 2,037.97 | 2.73 | 0.00 |
| `utc hour` | single column | 7.35 | 1.56 | 0.21 |
| `year plain` | table | 13.27 | 2.75 | 0.21 |
| `month plain` | table | 13.10 | 2.72 | 0.21 |
| `weekday plain` | table | 18.99 | 3.73 | 0.20 |
| `floor hour` | table | 6.05 | 1.27 | 0.21 |
| `fmt plain` | table | 355.41 | 96.00 | 0.27 |
| `shift days` | table | 4.42 | 2.58 | 0.58 |
| `epoch seconds` | table | 4.35 | 2.80 | 0.64 |
| `localize new_york` | single column | 1,887.10 | 10.81 | 0.01 |
| `span days_reversed` | single column | 6.13 | 1.42 | 0.23 |
| `localize new_york` | table | 3,794.32 | 21.66 | 0.01 |
| `isnat plain` | table | 0.78 | 1.18 | 1.51 |
| `valid plain` | table | 0.74 | 0.86 | 1.17 |
| `day plain` | table | 12.60 | 2.71 | 0.22 |
| `hour plain` | table | 12.66 | 2.75 | 0.22 |
| `minute plain` | table | 12.75 | 2.88 | 0.23 |
| `second plain` | table | 12.80 | 2.77 | 0.22 |
| `yearday plain` | table | 13.69 | 3.57 | 0.26 |
| `quarter plain` | table | 14.10 | 2.90 | 0.21 |
| `week plain` | table | 29.72 | 6.46 | 0.22 |
| `weekend plain` | table | 22.71 | 3.37 | 0.15 |
| `month_start plain` | table | 13.79 | 3.40 | 0.25 |
| `month_end plain` | table | 14.85 | 4.70 | 0.32 |
| `leap plain` | table | 19.44 | 3.66 | 0.19 |
| `weekday_name plain` | table | 110.05 | 71.05 | 0.65 |
| `month_name plain` | table | 100.32 | 68.19 | 0.68 |
| `iso plain` | table | 2,663.72 | 372.17 | 0.14 |
| `span days` | table | 11.65 | 2.94 | 0.25 |
| `ceil hour` | table | 6.25 | 1.30 | 0.21 |
| `round hour` | table | 87.78 | 1.50 | 0.02 |
| `date plain` | table | 10.47 | 1.31 | 0.13 |
| `time plain` | table | 44.39 | 1.42 | 0.03 |
| `period month` | table | 58.63 | 1.98 | 0.03 |
| `tz hour` | table | 365.21 | 8.78 | 0.02 |
| `utc hour` | table | 15.06 | 3.25 | 0.22 |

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
| `isnull plain` | single column | 0.48 | 0.32 | 0.66 |
| `notnull plain` | single column | 0.91 | 0.00 | 0.00 |
| `isnan plain` | single column | 0.49 | 0.30 | 0.61 |
| `notnan plain` | single column | 0.53 | 0.59 | 1.11 |
| `isinf plain` | single column | 0.49 | 0.30 | 0.60 |
| `notinf plain` | single column | 0.54 | 0.59 | 1.09 |
| `isposinf plain` | single column | 1.17 | 1.42 | 1.21 |
| `isneginf plain` | single column | 1.12 | 1.41 | 1.25 |
| `isfinite plain` | single column | 0.48 | 0.37 | 0.78 |
| `invalid plain` | single column | 1.10 | 1.37 | 1.25 |
| `nnull plain` | single column | 0.33 | 0.06 | 0.18 |
| `nnan plain` | single column | 0.34 | 0.32 | 0.94 |
| `nposinf plain` | single column | 0.78 | 0.32 | 0.41 |
| `nneginf plain` | single column | 0.77 | 0.32 | 0.42 |
| `fillnan plain` | single column | 1.38 | 1.09 | 0.79 |
| `fillinf plain` | single column | 0.98 | 1.08 | 1.10 |
| `fillposinf plain` | single column | 1.63 | 2.32 | 1.42 |
| `fillneginf plain` | single column | 1.59 | 2.22 | 1.40 |
| `fillinvalid plain` | single column | 1.62 | 3.22 | 1.99 |
| `dropnan plain` | single column | 2.01 | 1.54 | 0.77 |
| `dropinf plain` | single column | 1.90 | 1.53 | 0.81 |
| `dropposinf plain` | single column | 2.02 | 2.66 | 1.32 |
| `dropneginf plain` | single column | 2.24 | 2.68 | 1.19 |
| `dropinvalid plain` | single column | 3.97 | 3.48 | 0.88 |
| `ffill plain` | single column | 1.23 | 1.06 | 0.86 |
| `ffill limit` | single column | 1.23 | 1.07 | 0.87 |
| `bfill plain` | single column | 1.23 | 1.07 | 0.87 |
| `bfill limit` | single column | 1.22 | 1.07 | 0.87 |
| `interp plain` | single column | 20.76 | 4.28 | 0.21 |
| `interp limit` | single column | 26.60 | 4.29 | 0.16 |
| `ffill run` | single column | 1.22 | 1.09 | 0.89 |
| `ffill run_limit` | single column | 1.29 | 1.03 | 0.80 |
| `bfill run` | single column | 1.33 | 1.09 | 0.81 |
| `bfill run_limit` | single column | 1.22 | 1.03 | 0.85 |
| `interp run` | single column | 19.57 | 4.58 | 0.23 |
| `interp run_limit` | single column | 32.89 | 3.65 | 0.11 |
| `replace number` | single column | 2.12 | 0.97 | 0.46 |
| `put shelf` | single column | 1.49 | 0.63 | 0.42 |
| `put scalar` | single column | 1.32 | 0.36 | 0.27 |
| `put null` | single column | 1.35 | 0.47 | 0.35 |
| `duplicated first` | single column | 5.58 | 3.05 | 0.55 |
| `duplicated last` | single column | 5.37 | 3.07 | 0.57 |
| `repeated plain` | single column | 4.90 | 2.57 | 0.52 |
| `distinct plain` | single column | 5.29 | 1.96 | 0.37 |
| `freq plain` | single column | 4.74 | 2.34 | 0.49 |
| `take plain` | single column | 0.24 | 0.12 | 0.51 |
| `head plain` | single column | 0.01 | 0.00 | 0.05 |
| `tail plain` | single column | 0.01 | 0.00 | 0.05 |
| `slice plain` | single column | 0.01 | 0.00 | 0.05 |
| `view plain` | single column | 0.01 | 0.00 | 0.05 |
| `top plain` | single column | 8.93 | 5.09 | 0.57 |
| `bottom plain` | single column | 7.41 | 4.86 | 0.66 |
| `isnull plain` | table | 1.79 | 0.61 | 0.34 |
| `notnull plain` | table | 2.02 | 0.01 | 0.01 |
| `isnan plain` | table | 1.86 | 0.61 | 0.33 |
| `notnan plain` | table | 2.24 | 1.22 | 0.54 |
| `isinf plain` | table | 1.93 | 0.60 | 0.31 |
| `notinf plain` | table | 2.23 | 1.22 | 0.55 |
| `isposinf plain` | table | 3.06 | 2.87 | 0.94 |
| `isneginf plain` | table | 3.03 | 2.85 | 0.94 |
| `invalid plain` | table | 3.34 | 2.80 | 0.84 |
| `fillnan plain` | table | 2.32 | 2.04 | 0.88 |
| `fillinf plain` | table | 2.69 | 2.23 | 0.83 |
| `fillposinf plain` | table | 3.55 | 4.57 | 1.29 |
| `fillneginf plain` | table | 3.49 | 4.54 | 1.30 |
| `fillinvalid plain` | table | 3.23 | 5.46 | 1.69 |
| `fillnull features` | table | 2.65 | 1.00 | 0.38 |
| `dropnan any` | table | 4.21 | 2.95 | 0.70 |
| `dropnan all` | table | 4.70 | 2.96 | 0.63 |
| `dropinf any` | table | 4.58 | 2.99 | 0.65 |
| `dropposinf any` | table | 5.58 | 5.21 | 0.93 |
| `dropneginf any` | table | 5.46 | 5.15 | 0.94 |
| `dropinvalid any` | table | 5.57 | 7.59 | 1.36 |
| `dropnull all` | table | 1.45 | 0.84 | 0.58 |
| `dropnull threshold` | table | 54.99 | 2.38 | 0.04 |
| `dropnull subset` | table | 5.36 | 2.37 | 0.44 |
| `ffill plain` | table | 3.85 | 1.42 | 0.37 |
| `ffill limit` | table | 3.85 | 1.46 | 0.38 |
| `bfill plain` | table | 3.79 | 1.47 | 0.39 |
| `bfill limit` | table | 3.79 | 1.47 | 0.39 |
| `interp plain` | table | 23.07 | 7.45 | 0.32 |
| `interp limit` | table | 28.58 | 7.42 | 0.26 |
| `replace number` | table | 2.25 | 0.97 | 0.43 |
| `mask plain` | table | 4.14 | 2.61 | 0.63 |
| `put shelf` | table | 10.47 | 5.91 | 0.56 |
| `put scalar` | table | 3.19 | 5.42 | 1.70 |
| `drop_duplicates first` | table | 4.03 | 3.96 | 0.98 |
| `drop_duplicates last` | table | 3.95 | 3.98 | 1.01 |
| `duplicated first` | table | 4.83 | 3.13 | 0.65 |
| `duplicated last` | table | 4.49 | 3.13 | 0.70 |
| `repeated plain` | table | 5.08 | 3.13 | 0.61 |
| `freq plain` | table | 8.55 | 3.21 | 0.38 |
| `take plain` | table | 0.74 | 0.53 | 0.72 |
| `head plain` | table | 0.02 | 0.00 | 0.11 |
| `tail plain` | table | 0.02 | 0.00 | 0.11 |
| `slice plain` | table | 0.02 | 0.02 | 0.88 |
| `view plain` | table | 0.02 | 0.01 | 0.27 |
| `top plain` | table | 10.97 | 5.08 | 0.46 |
| `bottom plain` | table | 10.26 | 4.87 | 0.47 |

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
| `count plain` | table | 9.45 | 5.75 | 0.61 |
| `ndistinct plain` | table | 96.03 | 93.84 | 0.98 |
| `sum plain` | table | 10.02 | 4.34 | 0.43 |
| `mean plain` | table | 9.96 | 4.35 | 0.44 |
| `median plain` | table | 28.92 | 27.92 | 0.97 |
| `min plain` | table | 9.83 | 4.78 | 0.49 |
| `max plain` | table | 9.83 | 4.95 | 0.50 |
| `std plain` | table | 9.96 | 5.58 | 0.56 |
| `var plain` | table | 10.71 | 5.58 | 0.52 |
| `mode plain` | table | 51.23 | 23.12 | 0.45 |
| `mode_ties plain` | table | 26.25 | 8.38 | 0.32 |
| `sum two_keys` | table | 27.32 | 17.88 | 0.65 |
| `mean sorted` | table | 9.85 | 4.64 | 0.47 |
| `sum keepnull` | table | 14.44 | 8.22 | 0.57 |
| `sum dropnull` | table | 10.00 | 9.80 | 0.98 |
| `agg specs` | table | 12.92 | 5.89 | 0.46 |
| `transform specs` | table | 19.48 | 6.47 | 0.33 |
| `filter groups` | table | 24.76 | 7.19 | 0.29 |
| `count plain` | single column | 7.64 | 5.84 | 0.76 |
| `ndistinct plain` | single column | 54.67 | 92.13 | 1.69 |
| `sum plain` | single column | 8.89 | 3.52 | 0.40 |
| `mean plain` | single column | 8.43 | 3.51 | 0.42 |
| `median plain` | single column | 19.93 | 25.04 | 1.26 |
| `min plain` | single column | 8.67 | 3.68 | 0.42 |
| `max plain` | single column | 9.04 | 3.67 | 0.41 |
| `std plain` | single column | 8.63 | 3.75 | 0.43 |
| `var plain` | single column | 8.81 | 3.78 | 0.43 |
| `mode plain` | single column | 51.93 | 23.07 | 0.44 |
| `agg specs` | single column | 10.83 | 3.70 | 0.34 |
| `transform op` | single column | 9.28 | 4.18 | 0.45 |
| `transform specs` | single column | 19.08 | 5.15 | 0.27 |
| `filter groups` | single column | 13.00 | 6.31 | 0.49 |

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
| `arrange plain` | single column | 91.16 | 24.90 | 0.27 |
| `arrange descending` | single column | 91.70 | 24.27 | 0.26 |
| `arrange ties` | single column | 129.22 | 44.79 | 0.35 |
| `arrange ties_descending` | single column | 126.47 | 47.85 | 0.38 |
| `arrange nulls_last` | single column | 74.53 | 35.68 | 0.48 |
| `arrange nulls_first` | single column | 73.57 | 35.57 | 0.48 |
| `arrange descending_nulls_last` | single column | 76.68 | 35.72 | 0.47 |
| `arrange descending_nulls_first` | single column | 75.39 | 35.36 | 0.47 |
| `arrange text` | single column | 99.05 | 56.45 | 0.57 |
| `arrange text_descending` | single column | 97.26 | 59.16 | 0.61 |
| `order plain` | single column | 95.03 | 29.29 | 0.31 |
| `order ties` | single column | 116.33 | 48.25 | 0.41 |
| `order nulls_first` | single column | 79.00 | 38.36 | 0.49 |
| `order two_keys` | single column | 284.06 | 73.58 | 0.26 |
| `sort plain` | table | 94.79 | 34.32 | 0.36 |
| `sort descending` | table | 95.21 | 34.10 | 0.36 |
| `sort ties` | table | 119.27 | 63.82 | 0.54 |
| `sort ties_descending` | table | 116.57 | 58.31 | 0.50 |
| `sort nulls_last` | table | 78.70 | 42.23 | 0.54 |
| `sort ascending` | table | 91.91 | 32.97 | 0.36 |
| `sort nulls_first` | table | 77.88 | 42.63 | 0.55 |
| `sort descending_nulls_first` | table | 81.43 | 43.65 | 0.54 |
| `sort two_keys` | table | 284.66 | 79.90 | 0.28 |
| `sort two_keys_descending` | table | 287.09 | 77.94 | 0.27 |
| `sort then` | table | 278.10 | 76.69 | 0.28 |
| `sort then_descending` | table | 281.31 | 80.92 | 0.29 |
| `sort head` | table | 92.03 | 17.09 | 0.19 |
| `sort tail` | table | 93.77 | 17.53 | 0.19 |
| `sort two_keys_head` | table | 289.72 | 18.30 | 0.06 |
| `arrange frame` | table | 96.26 | 32.49 | 0.34 |
| `arrange frame_two` | table | 284.86 | 77.30 | 0.27 |
| `arrange frame_specs` | table | 285.58 | 76.32 | 0.27 |
| `arrange frame_nulls_first` | table | 75.10 | 40.13 | 0.53 |
| `sort text` | table | 98.43 | 62.67 | 0.64 |
| `sort text_descending` | table | 103.69 | 70.23 | 0.68 |

## Time series: shifts, returns, rolling, expanding and exponential windows

The window calls run on a column `a` (a missing cell in one row of 31) and on `b`, with 1,000,000 rows. A moving window of 10 rows (1,000 for
`mean_wide`) has one observation as its least (`min_periods=1`) unless the row names `min_count`; `std` and `var` need two. The returns calls run on
`b` shifted above zero so that the ratios and logarithms are defined. The exponential calls use `alpha` 0.1 (0.9 for `alpha_large`); `not_adjusted`
is pandas's `adjust=False` and `ignore_nulls` is `ignore_na=True`. The frame calls run on two columns and are compared column by column.

34 of the 34 calls in this family agree. Table 18 gives the accuracy of each call and Table 19 its time.

**Table 18. Accuracy: time series: shifts, returns, rolling, expanding and exponential windows, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `lag one` | single column | 1000000 | 0 | 0 | agree |
| `lag five` | single column | 1000000 | 0 | 0 | agree |
| `lead one` | single column | 1000000 | 0 | 0 | agree |
| `lead five` | single column | 1000000 | 0 | 0 | agree |
| `diff three` | single column | 1000000 | 0 | 0 | agree |
| `returns positive` | single column | 1000000 | 0 | 0 | agree |
| `returns five` | single column | 1000000 | 0 | 0 | agree |
| `log_returns positive` | single column | 1000000 | 9.8e-16 | 9.8e-16 | agree |
| `rolling sum` | single column | 1000000 | 3.9e-12 | 3.5e-12 | agree |
| `rolling min` | single column | 1000000 | 0 | 0 | agree |
| `rolling max` | single column | 1000000 | 0 | 0 | agree |
| `rolling std` | single column | 1000000 | 6.0e-10 | 2.3e-10 | agree |
| `rolling var` | single column | 1000000 | 3.3e-09 | 4.5e-10 | agree |
| `rolling mean_wide` | single column | 1000000 | 5.7e-14 | 5.5e-15 | agree |
| `rolling sum_min_count` | single column | 1000000 | 3.9e-12 | 3.5e-12 | agree |
| `expanding mean` | single column | 1000000 | 0 | 0 | agree |
| `expanding sum` | single column | 1000000 | 0 | 0 | agree |
| `expanding max` | single column | 1000000 | 0 | 0 | agree |
| `ewm std` | single column | 1000000 | 6.2e-13 | 3.2e-13 | agree |
| `ewm var` | single column | 1000000 | 4.2e-12 | 4.5e-13 | agree |
| `ewm not_adjusted` | single column | 1000000 | 0 | 0 | agree |
| `ewm ignore_nulls` | single column | 1000000 | 2.3e-13 | 3.3e-14 | agree |
| `ewm alpha_large` | single column | 1000000 | 5.7e-14 | 1.2e-14 | agree |
| `lag one` | table | 1000000 | 0 | 0 | agree |
| `lead five` | table | 1000000 | 0 | 0 | agree |
| `diff one` | table | 1000000 | 0 | 0 | agree |
| `returns positive` | table | 1000000 | 0 | 0 | agree |
| `log_returns positive` | table | 1000000 | 9.9e-16 | 9.9e-16 | agree |
| `rolling mean` | table | 1000000 | 4.5e-13 | 4.0e-13 | agree |
| `rolling sum` | table | 1000000 | 3.9e-12 | 3.5e-12 | agree |
| `rolling min` | table | 1000000 | 0 | 0 | agree |
| `rolling max` | table | 1000000 | 0 | 0 | agree |
| `expanding mean` | table | 1000000 | 0 | 0 | agree |
| `ewm mean` | table | 1000000 | 1.7e-13 | 1.6e-14 | agree |

**Table 19. Performance: time series: shifts, returns, rolling, expanding and exponential windows, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `lag one` | single column | 0.68 | 0.28 | 0.42 |
| `lag five` | single column | 0.69 | 0.27 | 0.40 |
| `lead one` | single column | 0.67 | 0.28 | 0.41 |
| `lead five` | single column | 0.67 | 0.29 | 0.44 |
| `diff three` | single column | 0.73 | 0.50 | 0.69 |
| `returns positive` | single column | 4.57 | 1.43 | 0.31 |
| `returns five` | single column | 4.69 | 1.43 | 0.30 |
| `log_returns positive` | single column | 4.61 | 4.30 | 0.93 |
| `rolling sum` | single column | 10.26 | 11.08 | 1.08 |
| `rolling min` | single column | 13.70 | 6.34 | 0.46 |
| `rolling max` | single column | 13.28 | 6.46 | 0.49 |
| `rolling std` | single column | 17.47 | 13.26 | 0.76 |
| `rolling var` | single column | 16.50 | 13.29 | 0.81 |
| `rolling mean_wide` | single column | 10.26 | 10.70 | 1.04 |
| `rolling sum_min_count` | single column | 10.33 | 10.77 | 1.04 |
| `expanding mean` | single column | 7.63 | 6.73 | 0.88 |
| `expanding sum` | single column | 7.55 | 6.45 | 0.85 |
| `expanding max` | single column | 11.14 | 6.44 | 0.58 |
| `ewm std` | single column | 9.39 | 3.26 | 0.35 |
| `ewm var` | single column | 7.92 | 2.94 | 0.37 |
| `ewm not_adjusted` | single column | 6.75 | 5.64 | 0.84 |
| `ewm ignore_nulls` | single column | 6.65 | 2.31 | 0.35 |
| `ewm alpha_large` | single column | 6.51 | 2.36 | 0.36 |
| `lag one` | table | 0.38 | 0.57 | 1.52 |
| `lead five` | table | 0.37 | 0.56 | 1.50 |
| `diff one` | table | 0.97 | 0.88 | 0.90 |
| `returns positive` | table | 9.74 | 2.76 | 0.28 |
| `log_returns positive` | table | 8.99 | 8.56 | 0.95 |
| `rolling mean` | table | 21.45 | 21.53 | 1.00 |
| `rolling sum` | table | 22.90 | 21.43 | 0.94 |
| `rolling min` | table | 28.78 | 13.46 | 0.47 |
| `rolling max` | table | 29.16 | 13.92 | 0.48 |
| `expanding mean` | table | 17.20 | 13.36 | 0.78 |
| `ewm mean` | table | 14.12 | 4.83 | 0.34 |

## Reshaping: pivot, pivot table, stack, lengthen, transpose and the contingency table

The reshape calls run on a table of 200,000 rows with `r` (1,000 values), `c` (10 values), `v` (no missing cell) and `w` (a missing cell in one
row of 31). Every pair of `r` and `c` holds 20 rows, so the pivot tables aggregate; `pivot` runs on the first 10,000 rows, where every pair occurs once
(it refuses a pair that repeats). The pivot results are compared cell by cell with the columns named by the values of `c`; the row names of PlussMic are
case labels, and the pandas row index is not compared. `stack` and `lengthen` are compared on the value column (`lengthen` also on `r` and `c`), and
`transpose` runs on a table of 2,000 rows and 50 columns. The contingency table counts the rows of every pair.

11 of the 11 calls in this family agree. Table 20 gives the accuracy of each call and Table 21 its time.

**Table 20. Accuracy: reshaping: pivot, pivot table, stack, lengthen, transpose and the contingency table, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `pivot_table sum` | table | 1000 | 4.5e-13 | 3.5e-16 | agree |
| `pivot_table mean` | table | 1000 | 2.8e-14 | 4.4e-16 | agree |
| `pivot_table count` | table | 1000 | 0 | 0 | agree |
| `pivot_table min` | table | 1000 | 0 | 0 | agree |
| `pivot_table max` | table | 1000 | 0 | 0 | agree |
| `pivot_table two_values` | table | 1000 | 9.1e-13 | 3.5e-16 | agree |
| `pivot plain` | table | 1000 | 0 | 0 | agree |
| `stack plain` | table | 400000 | 0 | 0 | agree |
| `lengthen plain` | table | 400000 | 0 | 0 | agree |
| `transpose plain` | table | 50 | 0 | 0 | agree |
| `contingency plain` | table | 1000 | 0 | 0 | agree |

**Table 21. Performance: reshaping: pivot, pivot table, stack, lengthen, transpose and the contingency table, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `pivot_table sum` | table | 9.25 | 10.67 | 1.15 |
| `pivot_table mean` | table | 8.58 | 10.67 | 1.24 |
| `pivot_table count` | table | 7.50 | 10.65 | 1.42 |
| `pivot_table min` | table | 9.87 | 10.77 | 1.09 |
| `pivot_table max` | table | 9.65 | 10.73 | 1.11 |
| `pivot_table two_values` | table | 9.39 | 11.23 | 1.20 |
| `pivot plain` | table | 1.62 | 2.92 | 1.80 |
| `stack plain` | table | 0.95 | 3.74 | 3.95 |
| `lengthen plain` | table | 8.42 | 2.77 | 0.33 |
| `transpose plain` | table | 117.32 | 2.94 | 0.03 |
| `contingency plain` | table | 63.91 | 13.06 | 0.20 |

## Combining tables: unify, extend, join and combine

The left table has 200,000 rows (`id`, a key `k`, a second key `j`, `v` with a missing cell in one row of 11, and `w`); the right tables are
smaller and share part of the keys. `unify` covers inner, left, right, outer, left-only, right-only and cross joins, two keys, keys of different names
and keys that repeat; `extend` covers the case rules `unite`, `common`, `keep_left`, `keep_right` and fresh cases; `join`, `combine` and `update` run on
two tables whose cases pair in order. Tables of a join are compared after sorting the rows on every column, because the libraries order the rows of a
join differently.

19 of the 19 calls in this family agree. Table 22 gives the accuracy of each call and Table 23 its time.

**Table 22. Accuracy: combining tables: unify, extend, join and combine, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `unify inner` | table | 160000 | 0 | 0 | agree |
| `unify left` | table | 200000 | 0 | 0 | agree |
| `unify right` | table | 165000 | 0 | 0 | agree |
| `unify outer` | table | 205000 | 0 | 0 | agree |
| `unify left_only` | table | 40000 | 0 | 0 | agree |
| `unify right_only` | table | 5000 | 0 | 0 | agree |
| `unify cross` | table | 90000 | 0 | 0 | agree |
| `unify two_keys` | table | 200000 | 0 | 0 | agree |
| `unify renamed_keys` | table | 200000 | 0 | 0 | agree |
| `unify repeated_keys` | table | 320000 | 0 | 0 | agree |
| `extend unite` | table | 200000 | 0 | 0 | agree |
| `extend common` | table | 200000 | 0 | 0 | agree |
| `extend keep_left` | table | 200000 | 0 | 0 | agree |
| `extend keep_right` | table | 200000 | 0 | 0 | agree |
| `extend fresh_cases` | table | 200000 | 0 | 0 | agree |
| `join plain` | table | 200000 | 0 | 0 | agree |
| `combine features` | table | 200000 | 0 | 0 | agree |
| `combine update` | table | 200000 | 0 | 0 | agree |
| `combine update_fill` | table | 200000 | 0 | 0 | agree |

**Table 23. Performance: combining tables: unify, extend, join and combine, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `unify inner` | table | 5.43 | 6.98 | 1.29 |
| `unify left` | table | 6.28 | 8.39 | 1.34 |
| `unify right` | table | 8.60 | 7.64 | 0.89 |
| `unify outer` | table | 10.77 | 8.84 | 0.82 |
| `unify left_only` | table | 10.31 | 2.85 | 0.28 |
| `unify right_only` | table | 14.27 | 1.48 | 0.10 |
| `unify cross` | table | 3.85 | 2.47 | 0.64 |
| `unify two_keys` | table | 10.07 | 11.80 | 1.17 |
| `unify renamed_keys` | table | 7.58 | 7.90 | 1.04 |
| `unify repeated_keys` | table | 9.84 | 11.28 | 1.15 |
| `extend unite` | table | 0.66 | 0.86 | 1.31 |
| `extend common` | table | 0.68 | 0.17 | 0.25 |
| `extend keep_left` | table | 1.80 | 0.52 | 0.29 |
| `extend keep_right` | table | 1.67 | 0.52 | 0.31 |
| `extend fresh_cases` | table | 0.88 | 1.33 | 1.51 |
| `join plain` | table | 0.55 | 1.19 | 2.15 |
| `combine features` | table | 0.49 | 1.18 | 2.40 |
| `combine update` | table | 0.88 | 1.82 | 2.07 |
| `combine update_fill` | table | 1.25 | 2.31 | 1.85 |

## Case labels: sets, find, has, duplicates, frequencies, sorting and aligning

The label calls run on 1,000,000 case labels (numbers that repeat, and a second level for the two-level sort). Each call is compared with the
pandas call on the index of the same column. `fillnull` on labels returns the whole column with its label cells filled, and the labels here have no missing cell, so its pandas side is a copy of
the column; it takes about 0.35 ms against 0.12 ms for the copy, the cost of rebuilding the labelled column. Label methods that have no pandas call to compare with (`levels`, `codes`,
`names`, `rename`, `swap`, `order`, `drop`, `map`) are not in this family and are listed as not yet compared.

46 of the 46 calls in this family agree. Table 24 gives the accuracy of each call and Table 25 its time.

**Table 24. Accuracy: case labels: sets, find, has, duplicates, frequencies, sorting and aligning, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `duplicated first` | single column | 200000 | 0 | 0 | agree |
| `duplicated first` | table | 200000 | 0 | 0 | agree |
| `duplicated last` | single column | 200000 | 0 | 0 | agree |
| `duplicated last` | table | 200000 | 0 | 0 | agree |
| `repeated plain` | single column | 200000 | 0 | 0 | agree |
| `repeated plain` | table | 200000 | 0 | 0 | agree |
| `distinct plain` | single column | 150000 | 0 | 0 | agree |
| `distinct plain` | table | 150000 | 0 | 0 | agree |
| `distinct keep_null` | single column | 146775 | 0 | 0 | agree |
| `isnull plain` | single column | 200000 | 0 | 0 | agree |
| `notnull plain` | single column | 200000 | 0 | 0 | agree |
| `fillnull plain` | single column | 200000 | 0 | 0 | agree |
| `has values` | single column | 200000 | 0 | 0 | agree |
| `has values` | table | 200000 | 0 | 0 | agree |
| `find targets` | single column | 3000 | 0 | 0 | agree |
| `find targets` | table | 3000 | 0 | 0 | agree |
| `intersect plain` | single column | 30000 | 0 | 0 | agree |
| `intersect plain` | table | 30000 | 0 | 0 | agree |
| `diff plain` | single column | 120000 | 0 | 0 | agree |
| `diff plain` | table | 120000 | 0 | 0 | agree |
| `symdiff plain` | single column | 150000 | 0 | 0 | agree |
| `symdiff plain` | table | 150000 | 0 | 0 | agree |
| `unite plain` | single column | 180000 | 0 | 0 | agree |
| `unite plain` | table | 180000 | 0 | 0 | agree |
| `take plain` | single column | 5000 | 0 | 0 | agree |
| `take plain` | table | 5000 | 0 | 0 | agree |
| `slice position` | single column | 150000 | 0 | 0 | agree |
| `slice position` | table | 150000 | 0 | 0 | agree |
| `values plain` | single column | 200000 | 0 | 0 | agree |
| `values plain` | table | 200000 | 0 | 0 | agree |
| `freq plain` | single column | 150000 | 0 | 0 | agree |
| `freq plain` | table | 150000 | 0 | 0 | agree |
| `sort ascending` | single column | 200000 | 0 | 0 | agree |
| `sort descending` | single column | 200000 | 0 | 0 | agree |
| `reset plain` | single column | 200000 | 0 | 0 | agree |
| `monotonic unsorted` | single column | 1 | 0 | 0 | agree |
| `monotonic sorted` | single column | 1 | 0 | 0 | agree |
| `align plain` | single column | 200000 | 0 | 0 | agree |
| `part level` | table | 200000 | 0 | 0 | agree |
| `sort ascending` | table | 200000 | 0 | 0 | agree |
| `sort descending` | table | 200000 | 0 | 0 | agree |
| `sort two_levels` | table | 200000 | 0 | 0 | agree |
| `set shelf` | table | 200000 | 0 | 0 | agree |
| `reset plain` | table | 200000 | 0 | 0 | agree |
| `align plain` | table | 200000 | 0 | 0 | agree |
| `monotonic unsorted` | table | 1 | 0 | 0 | agree |

**Table 25. Performance: case labels: sets, find, has, duplicates, frequencies, sorting and aligning, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `duplicated first` | single column | 0.99 | 0.96 | 0.97 |
| `duplicated first` | table | 0.82 | 0.99 | 1.20 |
| `duplicated last` | single column | 0.81 | 0.96 | 1.17 |
| `duplicated last` | table | 0.80 | 0.96 | 1.20 |
| `repeated plain` | single column | 0.90 | 0.84 | 0.94 |
| `repeated plain` | table | 0.86 | 0.83 | 0.97 |
| `distinct plain` | single column | 1.14 | 0.94 | 0.83 |
| `distinct plain` | table | 1.14 | 0.94 | 0.82 |
| `distinct keep_null` | single column | 3.13 | 4.58 | 1.46 |
| `isnull plain` | single column | 0.07 | 0.27 | 3.68 |
| `notnull plain` | single column | 0.08 | 0.00 | 0.01 |
| `fillnull plain` | single column | 0.12 | 0.37 | 2.94 |
| `has values` | single column | 2.56 | 1.30 | 0.51 |
| `has values` | table | 2.69 | 1.30 | 0.48 |
| `find targets` | single column | 1.93 | 0.90 | 0.47 |
| `find targets` | table | 1.92 | 0.94 | 0.49 |
| `intersect plain` | single column | 0.80 | 1.15 | 1.45 |
| `intersect plain` | table | 0.79 | 1.15 | 1.46 |
| `diff plain` | single column | 0.96 | 1.36 | 1.42 |
| `diff plain` | table | 0.88 | 1.36 | 1.55 |
| `symdiff plain` | single column | 1.68 | 1.54 | 0.92 |
| `symdiff plain` | table | 1.47 | 1.55 | 1.05 |
| `unite plain` | single column | 0.44 | 1.55 | 3.52 |
| `unite plain` | table | 0.51 | 1.60 | 3.17 |
| `take plain` | single column | 0.02 | 0.01 | 0.68 |
| `take plain` | table | 0.02 | 0.01 | 0.70 |
| `slice position` | single column | 0.05 | 0.00 | 0.01 |
| `slice position` | table | 0.05 | 0.00 | 0.01 |
| `values plain` | single column | 0.07 | 0.00 | 0.00 |
| `values plain` | table | 0.07 | 0.00 | n/a |
| `freq plain` | single column | 2.94 | 7.34 | 2.50 |
| `freq plain` | table | 2.31 | 7.38 | 3.20 |
| `sort ascending` | single column | 15.24 | 6.52 | 0.43 |
| `sort descending` | single column | 16.36 | 6.74 | 0.41 |
| `reset plain` | single column | 0.05 | 0.00 | 0.00 |
| `monotonic unsorted` | single column | 0.00 | 0.00 | 0.17 |
| `monotonic sorted` | single column | 0.24 | 0.58 | 2.37 |
| `align plain` | single column | 0.91 | 4.32 | 4.75 |
| `part level` | table | 0.28 | 0.00 | 0.00 |
| `sort ascending` | table | 16.00 | 7.28 | 0.46 |
| `sort descending` | table | 16.71 | 7.59 | 0.45 |
| `sort two_levels` | table | 3.54 | 7.98 | 2.25 |
| `set shelf` | table | 0.00 | 0.00 | 0.12 |
| `reset plain` | table | 0.09 | 0.09 | 0.94 |
| `align plain` | table | 1.08 | 4.65 | 4.31 |
| `monotonic unsorted` | table | 0.00 | 0.00 | 0.47 |

## SQL statements on a table: select, aggregate, group, join

Both sides run the same statements on SQLite. PlussMic loads the table into the engine, runs the statement and reads the result back in one call
(`sql().execute`); the pandas side writes the table into an in-memory SQLite database with `to_sql`, runs the statement with `read_sql_query` and closes the
connection, so the whole call is timed on both sides. The table has 200,000 rows (`id`, a key `k` with 25,000 values, `v` with a missing cell in one row of 11,
and `w`); the second source holds the keys 5,000 to 29,999 once each. Every statement orders its result, so the rows are compared as they come; a missing
cell reads NULL in the engine and NaN in pandas.

9 of the 9 calls in this family agree. Table 26 gives the accuracy of each call and Table 27 its time.

**Table 26. Accuracy: sql statements on a table: select, aggregate, group, join, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `select filter` | table | 0 | 0 | 0 | agree |
| `select expression` | table | 200000 | 0 | 0 | agree |
| `select order_limit` | table | 1000 | 0 | 0 | agree |
| `aggregate whole` | table | 1 | 0 | 0 | agree |
| `aggregate group` | table | 25000 | 0 | 0 | agree |
| `aggregate having` | table | 25000 | 0 | 0 | agree |
| `select distinct` | table | 25000 | 0 | 0 | agree |
| `join second_source` | table | 160000 | 0 | 0 | agree |
| `join left` | table | 200000 | 0 | 0 | agree |

**Table 27. Performance: sql statements on a table: select, aggregate, group, join, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `select filter` | table | 136.03 | 4.59 | 0.03 |
| `select expression` | table | 298.87 | 43.72 | 0.15 |
| `select order_limit` | table | 141.82 | 12.33 | 0.09 |
| `aggregate whole` | table | 145.73 | 15.98 | 0.11 |
| `aggregate group` | table | 194.08 | 44.79 | 0.23 |
| `aggregate having` | table | 188.73 | 43.83 | 0.23 |
| `select distinct` | table | 174.60 | 34.27 | 0.20 |
| `join second_source` | table | 285.37 | 53.79 | 0.19 |
| `join left` | table | 309.28 | 62.17 | 0.20 |

## Reading and writing CSV, tab-separated text and JSON files

These calls read and write a file of 200,000 rows (an id, a city, an amount with an empty cell in one row of 17, a quantity). The input files are written by pandas,
so each reader reads a file made by the other library; each writer saves the table that was read from the CSV file, and the pandas side reads the saved file
back and compares it with the values that were saved. The pandas time is the time of its own reader or writer on the same data. Excel and Parquet files are not
compared: pandas reads and writes them through the packages `openpyxl` and `pyarrow`, which are not installed on the test machine.

Defect found by this family and fixed: `load_txt` with a tab as its separator (`Config{{"sep", "	"}}`) read the separator as empty text, because the separator text was
trimmed of white space first, and fell back to splitting on runs of white space; an empty cell between two tabs vanished and the cells after it moved one column left
(the amount of the next column landed in the amount column). A single-character separator is now used as written (a test covers it).

By design, `save_json` writes indented records (an option turns the indentation off), so its file is several times larger than the compact file pandas writes, and
it takes longer. `load_txt` reads a delimited file through the same reader as `load_csv` and only falls back to the whitespace and fixed-width record path for a layout
that has no delimiter.


8 of the 8 calls in this family agree. Table 28 gives the accuracy of each call and Table 29 its time.

**Table 28. Accuracy: reading and writing csv, tab-separated text and json files, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `load_csv plain` | table | 200000 | 1.4e-14 | 1.6e-16 | agree |
| `load csv` | table | 200000 | 1.4e-14 | 1.6e-16 | agree |
| `load_txt tab` | table | 200000 | 1.4e-14 | 1.6e-16 | agree |
| `load_json records` | table | 200000 | 2.2e-16 | 1.2e-16 | agree |
| `save_csv plain` | table | 200000 | 4.3e-10 | 4.3e-12 | agree |
| `save_as csv` | table | 200000 | 4.3e-10 | 4.3e-12 | agree |
| `save_txt tab` | table | 200000 | 4.3e-10 | 4.3e-12 | agree |
| `save_json records` | table | 200000 | 8.9e-16 | 7.8e-16 | agree |

**Table 29. Performance: reading and writing csv, tab-separated text and json files, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `load_csv plain` | table | 29.48 | 49.94 | 1.69 |
| `load csv` | table | 28.47 | 49.73 | 1.75 |
| `load_txt tab` | table | 30.91 | 49.18 | 1.59 |
| `load_json records` | table | 190.19 | 151.29 | 0.80 |
| `save_csv plain` | table | 215.63 | 166.40 | 0.77 |
| `save_as csv` | table | 213.23 | 166.87 | 0.78 |
| `save_txt tab` | table | 214.40 | 166.70 | 0.78 |
| `save_json records` | table | 96.51 | 252.64 | 2.62 |

## Casts, per-cell callbacks and the table methods that rebuild, select or reshape columns

These calls run on 200,000 rows (the callbacks `map` and `transform` on 20,000, since each cell goes through a function). The casts turn text into
numbers, numbers into text codes, ISO text into instants and nanosecond counts into durations; the pandas side makes the same values with `to_numeric`,
`astype(str)`, `to_datetime` and `to_timedelta`. The table methods take the same frame of an id, a city (fifty values), an amount with a masked cell in one row
of 17, a quantity and a group of 1,000 values. `has` of a number is missing where the cell is missing (pandas answers false; compared as missing).

Defects found by this family and fixed: a `query` over a column with missing cells copied the whole validity mask for every row, so a text query of 200,000 rows took
81 seconds (now 10 milliseconds; a test covers the answer); `fillnull_` on a column filled the cells that had a value and kept the missing ones, the opposite of
`fillnull` (it now takes the same path; a test covers it); `encode` named each one-hot column with the internal key of the level, so the names held a control
character where the level text belongs (`city_` plus a hidden byte plus `c00`), and now carry the plain text of the level; casting text to instants matched each
text against a regular expression to find the zone suffix, and now reads the last characters of the text (the same suffixes, 14 times faster).
`equals` compared every cell as text; it now compares cells in place for numbers and text. `unstack` put the cells of a sorted pivot under the wrong columns whenever the
pivoted values were first met in a different order than their sorted order (with terms `mid` then `final`, the `final` column held the `mid` scores; the reference page
showed the swapped values); it now maps each first-seen value to its sorted place, and takes each output column with one gather instead of one take per cell (40,000 rows
of five terms went from 411 to 22 milliseconds; a test covers the order and a missing cell). Column selection with `prefix` and `suffix` adds the text to every name
(pandas `add_prefix`, `add_suffix`), not a filter. The pandas `select_dtypes("number")` also returns time-delta columns, because NumPy's time-delta type derives from its
integer type; the comparison selects integer and floating types explicitly.

The second half of this family runs on 200,000 rows with a frame of text, number, instant and duration columns: column selection by name and by type, case selection (a row,
a slice, a take, a mask, a label, a pick), contingency tables of city, channel and weekend, the labels of a column and of a table (a flat label, and two levels joined by `/`),
`unstack` of 40,000 students over five terms, sorting a column and a table within groups, and aligning a column to new labels. Level and label calls compare the features and the
composite label text; a pandas MultiIndex does not build that text, so the pandas side builds it after the timing, which favours pandas. A case slice in pandas returns a view
(no copy), so `case_slice` is slower here by the cost of copying 100,000 rows.

Defects found while making these calls faster: `equals` compared every cell as text (114 times pandas for two frames that differ in one cell, 13 times for equal ones); it
now compares cells in place, column by column and side by side, and stops at the first difference (1.6 and 0.9 times). `tally` and `update` counted groups through text keys (14 times);
`tally` now groups by cell codes and writes the key text once per distinct group (0.9 times), `update` aligns by label codes (1.8 times). Matching labels with `match`, `align` and `conform`
paired labels through text keys for every column; the pairing is now one binary search per label, shared by every column (`match` unite 0.5 times, `conform` 2.0, `align` 3.4). A
`query` comparison of a number column with a number evaluated each row through a callback; it now compares the column once. `bucketize` compared the column with every bin edge in turn
(4.8 times); it now searches the edges once per value (0.4 to 0.5 times), and `fill_gaps` with zero or a constant replaces the gaps in one pass (0.5 to 0.7 times). `weigh` built a window matrix and reduced it (5 to 6 times); it now reads each window once (0.2 to 0.4 times). The types gained views for this: `Note::narrow` of the first axis shares the text, and `Timeline::slice` and `Duration::slice` share the stored ticks.

Further changes to the types and the table layers: the case labels written by a two-level `stack` or `unstack` are built piece by piece in parallel, whole numbers and text are written straight into the new label column, and the names of the stacked features share one copy of their text and the blocks are joined in parallel (`stack` 15 to 4 times). A pivot table groups its rows and columns by the cells themselves instead of by a text key per row, and each output column reads only the rows of its own column group (`pivot` 4.8 to 2.1 times); because the groups are exact, two real numbers that differ beyond the twelfth digit are now two groups, where the old text key merged them. A contingency table of text keys groups by the text without the general row comparison (contingency slices 3.1 to 1.4 times). A grouped time window finds the latest time of each group in one pass over the columns, tests every row against its group's window and aggregates only the rows kept (3.5 to 0.7 times); the same result is reached with an explicit anchor, which keeps the general route, and a test compares the two. `resample` computed the bins of its axis four or five times for one call; the axis now keeps the bins of its last resampling, the mean reads sum and count in one pass, and building the ordered axis no longer branches per cell (`resample` mean 1.8 to 0.9, sum 1.0 to 0.6, first 2.4 to 1.2; the as-of `align_to` and `add` 4 to 1.0-1.5 times). Sorting or grouping by instants or durations read the whole column to compare two cells; `Shelf` now reads the cell in place. A frame whose case labels are instants compared a mask's labels with its own as text, row by row; it now compares the ticks.

Calls that stay above twice the pandas time, with the cause of each: `map`, `transform` and `labels_map`/`label_map` (5 to 15 times; the callback builds a one-cell value for each of the
20,000 cells, and the call to the user's function costs most of the time, so only the bookkeeping around the callback could shrink), `stack` (4 times; pandas builds its multi-level index lazily, this writes the case-label text of every cell, 400,000 labels, in parallel), `align` of case labels (4 to 5 times; every column is rebuilt) and the `last` and `asfreq` resamplers of a frame (3 to 4 times; one value is picked for every bucket and every column is rebuilt).


101 of the 101 calls in this family agree. Table 30 gives the accuracy of each call and Table 31 its time.

**Table 30. Accuracy: casts, per-cell callbacks and the table methods that rebuild, select or reshape columns, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `cast_series text` | single column | 200000 | 0 | 0 | agree |
| `cast_note integers` | single column | 200000 | 0 | 0 | agree |
| `cast_timeline iso` | single column | 200000 | 0 | 0 | agree |
| `cast_duration nanos` | single column | 200000 | 0 | 0 | agree |
| `cast_series text` | table | 200000 | 0 | 0 | agree |
| `cast_note integers` | table | 200000 | 0 | 0 | agree |
| `cast_timeline iso` | table | 200000 | 0 | 0 | agree |
| `cast_duration nanos` | table | 200000 | 0 | 0 | agree |
| `bucketize bins` | single column | 200000 | 0 | 0 | agree |
| `select conditions` | single column | 200000 | 0 | 0 | agree |
| `weigh trailing` | single column | 200000 | 5.7e-14 | 2.8e-16 | agree |
| `window sum` | single column | 200000 | 5.0e-09 | 3.5e-12 | agree |
| `window mean` | single column | 200000 | 5.0e-10 | 3.5e-12 | agree |
| `window min` | single column | 200000 | 0 | 0 | agree |
| `window max` | single column | 200000 | 0 | 0 | agree |
| `append plain` | single column | 400000 | 0 | 0 | agree |
| `astype float32` | single column | 200000 | 0 | 0 | agree |
| `astype float64` | single column | 200000 | 0 | 0 | agree |
| `framerize plain` | single column | 200000 | 0 | 0 | agree |
| `has value` | single column | 200000 | 0 | 0 | agree |
| `has values` | single column | 200000 | 0 | 0 | agree |
| `has text` | single column | 200000 | 0 | 0 | agree |
| `length text` | single column | 200000 | 0 | 0 | agree |
| `fillnull _zero` | single column | 200000 | 0 | 0 | agree |
| `transform column` | single column | 200000 | 0 | 0 | agree |
| `map cells` | single column | 20000 | 0 | 0 | agree |
| `transform cells` | single column | 20000 | 0 | 0 | agree |
| `map cells` | table | 20000 | 0 | 0 | agree |
| `aggregate three` | table | 1 | 0 | 0 | agree |
| `align labels` | table | 100000 | 0 | 0 | agree |
| `assign column` | table | 200000 | 0 | 0 | agree |
| `astype float32` | table | 200000 | 0 | 0 | agree |
| `bucketize bins` | table | 200000 | 0 | 0 | agree |
| `conform reference` | table | 200000 | 0 | 0 | agree |
| `copy plain` | table | 200000 | 0 | 0 | agree |
| `drop two` | table | 200000 | 0 | 0 | agree |
| `encode onehot` | table | 200000 | 0 | 0 | agree |
| `encode ordinal` | table | 200000 | 0 | 0 | agree |
| `equals same` | table | 1 | 0 | 0 | agree |
| `equals different` | table | 1 | 0 | 0 | agree |
| `factor city` | table | 200000 | 0 | 0 | agree |
| `fillnull _zero` | table | 200000 | 0 | 0 | agree |
| `get column` | single column | 200000 | 0 | 0 | agree |
| `has number` | table | 200000 | 0 | 0 | agree; missing cells stay missing |
| `has text` | table | 200000 | 0 | 0 | agree |
| `insert column` | table | 200000 | 0 | 0 | agree |
| `put _mask` | table | 200000 | 0 | 0 | agree |
| `query expression` | table | 46926 | 0 | 0 | agree |
| `rename one` | table | 200000 | 0 | 0 | agree |
| `rename _one` | table | 200000 | 0 | 0 | agree |
| `reorder names` | table | 200000 | 0 | 0 | agree |
| `set column` | table | 200000 | 0 | 0 | agree |
| `set _column` | table | 200000 | 0 | 0 | agree |
| `transform clip` | table | 200000 | 0 | 0 | agree |
| `where mask` | table | 100000 | 0 | 0 | agree |
| `zoom block` | table | 100000 | 0 | 0 | agree |
| `tally grp` | table | 1000 | 0 | 0 | agree |
| `window specs` | table | 200000 | 2.9e-09 | 1.1e-11 | agree |
| `update other` | table | 200000 | 0 | 0 | agree |
| `match unite` | table | 200000 | 0 | 0 | agree |
| `select conditions` | table | 200000 | 0 | 0 | agree |
| `matrix floats` | table | 400000 | 0 | 0 | agree |
| `feataxis_like text` | table | 200000 | 0 | 0 | agree |
| `feataxis_prefix text` | table | 200000 | 0 | 0 | agree |
| `feataxis_suffix text` | table | 200000 | 0 | 0 | agree |
| `feataxis_match text` | table | 200000 | 0 | 0 | agree |
| `feataxis_series text` | table | 200000 | 0 | 0 | agree |
| `feataxis_note text` | table | 200000 | 0 | 0 | agree |
| `feataxis_timeline text` | table | 200000 | 0 | 0 | agree |
| `feataxis_duration text` | table | 200000 | 0 | 0 | agree |
| `case_at row` | table | 1 | 0 | 0 | agree |
| `case_slice range` | table | 100000 | 0 | 0 | agree |
| `case_take rows` | table | 5000 | 0 | 0 | agree |
| `case_where mask` | table | 100000 | 0 | 0 | agree |
| `case_labels one` | table | 20000 | 0 | 0 | agree |
| `case_pick one` | table | 20000 | 0 | 0 | agree |
| `contingency_freq plain` | table | 50 | 0 | 0 | agree |
| `contingency_share plain` | table | 50 | 0 | 0 | agree |
| `contingency_to_frame rows` | table | 100 | 0 | 0 | agree |
| `contingency_marginalize one` | table | 50 | 0 | 0 | agree |
| `contingency_slice one` | table | 50 | 0 | 0 | agree |
| `contingency_to_array plain` | single column | 200 | 0 | 0 | agree |
| `label_set text` | single column | 200000 | 0 | 0 | agree |
| `label_pos one` | single column | 20000 | 0 | 0 | agree |
| `labels_isnull plain` | single column | 200000 | 0 | 0 | agree |
| `labels_notnull plain` | single column | 200000 | 0 | 0 | agree |
| `labels_fillnull text` | single column | 200000 | 0 | 0 | agree |
| `labels_pos one` | single column | 1 | 0 | 0 | agree |
| `labels_codes plain` | table | 200000 | 0 | 0 | agree |
| `labels_levels plain` | table | 10 | 0 | 0 | agree |
| `labels_drop level` | table | 200000 | 0 | 0 | agree |
| `labels_order levels` | table | 200000 | 0 | 0 | agree |
| `labels_swap levels` | table | 200000 | 0 | 0 | agree |
| `labels_rename level` | table | 200000 | 0 | 0 | agree |
| `label_map tag` | single column | 20000 | 0 | 0 | agree |
| `labels_map tag` | table | 20000 | 0 | 0 | agree |
| `unstack term` | table | 40000 | 0 | 0 | agree |
| `sort_asc plain` | single column | 200000 | 0 | 0 | agree |
| `sort_desc plain` | single column | 200000 | 0 | 0 | agree |
| `sort_within city` | table | 200000 | 0 | 0 | agree |
| `align labels` | single column | 200000 | 0 | 0 | agree |

**Table 31. Performance: casts, per-cell callbacks and the table methods that rebuild, select or reshape columns, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `cast_series text` | single column | 34.93 | 5.00 | 0.14 |
| `cast_note integers` | single column | 24.08 | 4.04 | 0.17 |
| `cast_timeline iso` | single column | 113.66 | 23.06 | 0.20 |
| `cast_duration nanos` | single column | 0.21 | 0.14 | 0.66 |
| `cast_series text` | table | 69.24 | 10.23 | 0.15 |
| `cast_note integers` | table | 44.17 | 7.67 | 0.17 |
| `cast_timeline iso` | table | 227.28 | 29.71 | 0.13 |
| `cast_duration nanos` | table | 0.13 | 0.28 | 2.18 |
| `bucketize bins` | single column | 1.60 | 0.79 | 0.49 |
| `select conditions` | single column | 0.82 | 1.05 | 1.28 |
| `weigh trailing` | single column | 0.55 | 0.19 | 0.34 |
| `window sum` | single column | 1.56 | 1.80 | 1.15 |
| `window mean` | single column | 1.49 | 1.79 | 1.20 |
| `window min` | single column | 2.25 | 2.21 | 0.98 |
| `window max` | single column | 2.32 | 2.23 | 0.96 |
| `append plain` | single column | 0.07 | 0.09 | 1.35 |
| `astype float32` | single column | 0.07 | 0.06 | 0.79 |
| `astype float64` | single column | 0.10 | 0.06 | 0.62 |
| `framerize plain` | single column | 0.04 | 0.08 | 1.83 |
| `has value` | single column | 0.55 | 0.36 | 0.65 |
| `has values` | single column | 0.71 | 1.97 | 2.79 |
| `has text` | single column | 1.99 | 1.67 | 0.84 |
| `length text` | single column | 28.67 | 0.98 | 0.03 |
| `fillnull _zero` | single column | 0.28 | 0.65 | 2.33 |
| `transform column` | single column | 0.15 | 0.05 | 0.36 |
| `map cells` | single column | 2.13 | 31.67 | 14.89 |
| `transform cells` | single column | 2.14 | 32.90 | 15.37 |
| `map cells` | table | 4.93 | 61.61 | 12.50 |
| `aggregate three` | table | 0.53 | 1.02 | 1.92 |
| `align labels` | table | 1.36 | 4.59 | 3.38 |
| `assign column` | table | 1.31 | 0.11 | 0.08 |
| `astype float32` | table | 0.80 | 0.15 | 0.19 |
| `bucketize bins` | table | 3.79 | 1.32 | 0.35 |
| `conform reference` | table | 4.16 | 6.16 | 1.48 |
| `copy plain` | table | 1.58 | 0.00 | 0.00 |
| `drop two` | table | 0.82 | 0.00 | 0.00 |
| `encode onehot` | table | 26.08 | 37.00 | 1.42 |
| `encode ordinal` | table | 4.24 | 7.55 | 1.78 |
| `equals same` | table | 2.77 | 2.28 | 0.82 |
| `equals different` | table | 0.29 | 0.42 | 1.47 |
| `factor city` | table | 3.62 | 7.60 | 2.10 |
| `fillnull _zero` | table | 0.95 | 0.71 | 0.75 |
| `get column` | single column | 0.01 | 0.00 | 0.10 |
| `has number` | table | 9.87 | 1.03 | 0.10 |
| `has text` | table | 2.10 | 1.60 | 0.76 |
| `insert column` | table | 2.09 | 0.05 | 0.03 |
| `put _mask` | table | 1.13 | 1.86 | 1.65 |
| `query expression` | table | 1.45 | 1.26 | 0.87 |
| `rename one` | table | 1.79 | 0.00 | 0.00 |
| `rename _one` | table | 1.71 | 0.00 | 0.00 |
| `reorder names` | table | 2.67 | 0.00 | 0.00 |
| `set column` | table | 2.50 | 0.07 | 0.03 |
| `set _column` | table | 2.52 | 0.11 | 0.04 |
| `transform clip` | table | 4.09 | 0.29 | 0.07 |
| `where mask` | table | 1.13 | 0.39 | 0.34 |
| `zoom block` | table | 1.73 | 0.15 | 0.09 |
| `tally grp` | table | 0.72 | 1.07 | 1.48 |
| `window specs` | table | 1.47 | 2.25 | 1.53 |
| `update other` | table | 6.01 | 12.34 | 2.05 |
| `match unite` | table | 22.32 | 10.62 | 0.48 |
| `select conditions` | table | 2.15 | 0.73 | 0.34 |
| `matrix floats` | table | 0.78 | 0.89 | 1.14 |
| `feataxis_like text` | table | 0.61 | 0.00 | 0.00 |
| `feataxis_prefix text` | table | 4.11 | 0.00 | 0.00 |
| `feataxis_suffix text` | table | 4.35 | 0.00 | 0.00 |
| `feataxis_match text` | table | 0.83 | 0.01 | 0.01 |
| `feataxis_series text` | table | 0.68 | 0.00 | 0.00 |
| `feataxis_note text` | table | 3.30 | 0.00 | 0.00 |
| `feataxis_timeline text` | table | 0.18 | 0.00 | 0.00 |
| `feataxis_duration text` | table | 0.10 | 0.00 | 0.00 |
| `case_at row` | table | 0.17 | 0.09 | 0.54 |
| `case_slice range` | table | 0.17 | 0.38 | 2.20 |
| `case_take rows` | table | 0.36 | 0.35 | 0.96 |
| `case_where mask` | table | 4.24 | 1.64 | 0.39 |
| `case_labels one` | table | 8.77 | 7.34 | 0.84 |
| `case_pick one` | table | 9.21 | 6.27 | 0.68 |
| `contingency_freq plain` | table | 18.60 | 9.43 | 0.51 |
| `contingency_share plain` | table | 17.48 | 9.38 | 0.54 |
| `contingency_to_frame rows` | table | 22.44 | 13.93 | 0.62 |
| `contingency_marginalize one` | table | 16.62 | 14.00 | 0.84 |
| `contingency_slice one` | table | 9.70 | 13.89 | 1.43 |
| `contingency_to_array plain` | single column | 15.64 | 18.62 | 1.19 |
| `label_set text` | single column | 0.03 | 0.00 | 0.00 |
| `label_pos one` | single column | 2.66 | 2.75 | 1.03 |
| `labels_isnull plain` | single column | 4.06 | 0.27 | 0.07 |
| `labels_notnull plain` | single column | 4.07 | 0.00 | 0.00 |
| `labels_fillnull text` | single column | 4.20 | 0.00 | 0.00 |
| `labels_pos one` | single column | 1.99 | 2.69 | 1.35 |
| `labels_codes plain` | table | 7.87 | 9.83 | 1.25 |
| `labels_levels plain` | table | 7.20 | 4.46 | 0.62 |
| `labels_drop level` | table | 9.97 | 5.31 | 0.53 |
| `labels_order levels` | table | 9.29 | 9.16 | 0.99 |
| `labels_swap levels` | table | 9.59 | 9.19 | 0.96 |
| `labels_rename level` | table | 8.49 | 0.00 | 0.00 |
| `label_map tag` | single column | 2.11 | 11.50 | 5.46 |
| `labels_map tag` | table | 0.97 | 12.11 | 12.53 |
| `unstack term` | table | 45.65 | 21.68 | 0.48 |
| `sort_asc plain` | single column | 4.04 | 2.03 | 0.50 |
| `sort_desc plain` | single column | 6.74 | 1.87 | 0.28 |
| `sort_within city` | table | 20.41 | 21.21 | 1.04 |
| `align labels` | single column | 2.13 | 4.23 | 1.99 |

## Time series on two axes: arithmetic and comparison, reindexing, gap filling, sorting by time, z-scores, weighted windows, resampling

These calls run on a column of 200,000 observations about a minute apart, never at an exact multiple of it, with a masked cell in one row of 13 and a
gap of fifty minutes after every thousand rows, so five-minute buckets include empty ones. The second axis holds every second instant of the first (exact
matches), or the same instants 25 seconds later (no exact match, for the as-of modes: backward, forward and nearest). Arithmetic and comparison across two
axes pair the cells by instant, as pandas does when it reindexes the right side onto the left; a comparison is missing where either side is missing or has no
instant to match, and pandas answers false there. Gap filling takes pandas's `ffill` and `bfill` of the same column. The z-score uses a window of 20 rows
with the sample deviation, as pandas's rolling `std`. A resampled sum or mean skips a missing cell, a bucket with no observation sums to 0 (pandas the
same) and has no mean. The grouped window calls take the trailing two hours of each of 2,000 groups; the pandas side finds each group's last instant and
aggregates what lies after two hours before it. The frame calls run on two columns.

Defects found by this family and fixed: a resampled `sum` or `mean` returned a missing bucket whenever one cell of the bucket was missing, where the other
aggregates and pandas skip it (a test and the reference page cover it); `zscore_rolling` did the same for every window that held a missing cell, and it now
skips the cell as `rolling` does; the Shelf reference page called its deviation a population deviation although the code, `rolling` and pandas all use the sample deviation.
The speed ratios of the first run (gap filling about 270 times, arithmetic across two axes 8 times, the z-score 13 times) came from a doubling scan that
reads the whole column 17 times, two hash tables of vectors built for every exact match, and a window statistic that costs 27 to 51 ms for 200,000 cells;
each now runs in one pass over the column. After the second pass the as-of alignments of a frame and the resampler's `ffill`, `bfill`, `asfreq` and `nearest` build the matching once and gather every column from it (the resampler's `ffill`
and `bfill` went from 11 times pandas to about 6, `asfreq` from 9 to 4.6, `nearest` from 4.3 to 2.3). The calls that stay above 2 times pandas are the as-of alignments of a single
column (4 times: the matching kernel validates that the axes are ordered), the grouped windows (4 times: the window mask and the group aggregation are two passes over the table),
`resample`/`resampler` of mean, first and last (2 to 5 times) and `fill_gaps` backward (2.1 times).

69 of the 69 calls in this family agree. Table 32 gives the accuracy of each call and Table 33 its time.

**Table 32. Accuracy: time series on two axes: arithmetic and comparison, reindexing, gap filling, sorting by time, z-scores, weighted windows, resampling, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `add exact` | single column | 100000 | 0 | 0 | agree |
| `add exact` | table | 200000 | 0 | 0 | agree |
| `sub exact` | single column | 100000 | 0 | 0 | agree |
| `sub exact` | table | 200000 | 0 | 0 | agree |
| `mul exact` | single column | 100000 | 0 | 0 | agree |
| `mul exact` | table | 200000 | 0 | 0 | agree |
| `div exact` | single column | 100000 | 0 | 0 | agree |
| `div exact` | table | 200000 | 0 | 0 | agree |
| `eq exact` | single column | 100000 | 0 | 0 | agree; missing cells stay missing |
| `eq exact` | table | 200000 | 0 | 0 | agree; missing cells stay missing |
| `ne exact` | single column | 100000 | 0 | 0 | agree; missing cells stay missing |
| `ne exact` | table | 200000 | 0 | 0 | agree; missing cells stay missing |
| `lt exact` | single column | 100000 | 0 | 0 | agree; missing cells stay missing |
| `lt exact` | table | 200000 | 0 | 0 | agree; missing cells stay missing |
| `le exact` | single column | 100000 | 0 | 0 | agree; missing cells stay missing |
| `le exact` | table | 200000 | 0 | 0 | agree; missing cells stay missing |
| `gt exact` | single column | 100000 | 0 | 0 | agree; missing cells stay missing |
| `gt exact` | table | 200000 | 0 | 0 | agree; missing cells stay missing |
| `ge exact` | single column | 100000 | 0 | 0 | agree; missing cells stay missing |
| `ge exact` | table | 200000 | 0 | 0 | agree; missing cells stay missing |
| `add backward` | single column | 100000 | 0 | 0 | agree |
| `add backward` | table | 200000 | 0 | 0 | agree |
| `align_to exact` | single column | 200000 | 0 | 0 | agree |
| `align_to backward` | single column | 200000 | 0 | 0 | agree |
| `align_to forward` | single column | 200000 | 0 | 0 | agree |
| `align_to nearest` | single column | 200000 | 0 | 0 | agree |
| `align_to exact` | table | 200000 | 0 | 0 | agree |
| `align_to backward` | table | 200000 | 0 | 0 | agree |
| `align_to forward` | table | 200000 | 0 | 0 | agree |
| `align_to nearest` | table | 200000 | 0 | 0 | agree |
| `fill_gaps forward` | single column | 200000 | 0 | 0 | agree |
| `fill_gaps backward` | single column | 200000 | 0 | 0 | agree |
| `fill_gaps zero` | single column | 200000 | 0 | 0 | agree |
| `fill_gaps constant` | single column | 200000 | 0 | 0 | agree |
| `fill_gaps forward` | table | 200000 | 0 | 0 | agree |
| `fill_gaps backward` | table | 200000 | 0 | 0 | agree |
| `fill_gaps zero` | table | 200000 | 0 | 0 | agree |
| `sort ascending` | single column | 200000 | 0 | 0 | agree |
| `sort descending` | single column | 200000 | 0 | 0 | agree |
| `sort ascending` | table | 200000 | 0 | 0 | agree |
| `sort descending` | table | 200000 | 0 | 0 | agree |
| `zscore_rolling plain` | single column | 200000 | 9.6e-13 | 6.4e-13 | agree |
| `zscore_rolling plain` | table | 200000 | 9.6e-13 | 6.4e-13 | agree |
| `weigh mean` | table | 200000 | 5.7e-14 | 3.1e-16 | agree |
| `resample sum` | single column | 41991 | 1.1e-13 | 3.4e-16 | agree |
| `resample mean` | single column | 41991 | 2.8e-14 | 4.2e-16 | agree |
| `resample count` | single column | 41991 | 0 | 0 | agree |
| `resample first` | single column | 41991 | 0 | 0 | agree |
| `resample max` | single column | 3500 | 0 | 0 | agree |
| `resample sum` | table | 41991 | 2.3e-13 | 3.4e-16 | agree |
| `resample mean` | table | 41991 | 5.7e-14 | 4.2e-16 | agree |
| `asfreq last` | table | 41991 | 0 | 0 | agree |
| `insert_gaps plain` | table | 41991 | 0 | 0 | agree |
| `window mean` | table | 2000 | 0 | 0 | agree |
| `window sum` | table | 2000 | 0 | 0 | agree |
| `window min` | table | 2000 | 0 | 0 | agree |
| `window max` | table | 2000 | 0 | 0 | agree |
| `window count` | table | 2000 | 0 | 0 | agree |
| `resampler sum` | table | 41991 | 2.3e-13 | 3.4e-16 | agree |
| `resampler mean` | table | 41991 | 5.7e-14 | 4.2e-16 | agree |
| `resampler min` | table | 41991 | 0 | 0 | agree |
| `resampler max` | table | 41991 | 0 | 0 | agree |
| `resampler first` | table | 41991 | 0 | 0 | agree |
| `resampler last` | table | 41991 | 0 | 0 | agree |
| `resampler count` | table | 41991 | 0 | 0 | agree |
| `resampler asfreq` | table | 41991 | 0 | 0 | agree |
| `resampler ffill` | table | 41991 | 0 | 0 | agree |
| `resampler bfill` | table | 41991 | 0 | 0 | agree |
| `resampler nearest` | table | 41991 | 0 | 0 | agree |

**Table 33. Performance: time series on two axes: arithmetic and comparison, reindexing, gap filling, sorting by time, z-scores, weighted windows, resampling, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `add exact` | single column | 1.39 | 2.09 | 1.50 |
| `add exact` | table | 4.14 | 6.38 | 1.54 |
| `sub exact` | single column | 1.47 | 1.96 | 1.34 |
| `sub exact` | table | 4.41 | 5.98 | 1.36 |
| `mul exact` | single column | 1.47 | 2.03 | 1.38 |
| `mul exact` | table | 3.81 | 5.77 | 1.52 |
| `div exact` | single column | 1.52 | 2.26 | 1.49 |
| `div exact` | table | 4.13 | 5.99 | 1.45 |
| `eq exact` | single column | 1.94 | 2.12 | 1.09 |
| `eq exact` | table | 5.86 | 5.86 | 1.00 |
| `ne exact` | single column | 2.14 | 2.02 | 0.94 |
| `ne exact` | table | 5.81 | 6.17 | 1.06 |
| `lt exact` | single column | 1.91 | 2.07 | 1.08 |
| `lt exact` | table | 4.65 | 5.91 | 1.27 |
| `le exact` | single column | 2.03 | 1.93 | 0.95 |
| `le exact` | table | 4.79 | 6.03 | 1.26 |
| `gt exact` | single column | 1.70 | 2.05 | 1.21 |
| `gt exact` | table | 5.66 | 6.15 | 1.09 |
| `ge exact` | single column | 1.77 | 2.05 | 1.16 |
| `ge exact` | table | 5.21 | 6.09 | 1.17 |
| `add backward` | single column | 0.47 | 0.75 | 1.60 |
| `add backward` | table | 1.57 | 2.53 | 1.61 |
| `align_to exact` | single column | 3.20 | 2.70 | 0.84 |
| `align_to backward` | single column | 0.69 | 1.13 | 1.65 |
| `align_to forward` | single column | 0.66 | 1.07 | 1.61 |
| `align_to nearest` | single column | 4.26 | 1.33 | 0.31 |
| `align_to exact` | table | 3.69 | 3.19 | 0.86 |
| `align_to backward` | table | 1.09 | 1.70 | 1.56 |
| `align_to forward` | table | 1.15 | 1.54 | 1.34 |
| `align_to nearest` | table | 4.53 | 1.91 | 0.42 |
| `fill_gaps forward` | single column | 0.17 | 0.34 | 1.96 |
| `fill_gaps backward` | single column | 0.18 | 0.35 | 1.96 |
| `fill_gaps zero` | single column | 0.18 | 0.12 | 0.68 |
| `fill_gaps constant` | single column | 0.18 | 0.13 | 0.72 |
| `fill_gaps forward` | table | 0.79 | 0.50 | 0.64 |
| `fill_gaps backward` | table | 0.95 | 0.53 | 0.56 |
| `fill_gaps zero` | table | 0.49 | 0.22 | 0.45 |
| `sort ascending` | single column | 14.43 | 7.46 | 0.52 |
| `sort descending` | single column | 14.44 | 8.21 | 0.57 |
| `sort ascending` | table | 14.74 | 7.36 | 0.50 |
| `sort descending` | table | 14.73 | 8.19 | 0.56 |
| `zscore_rolling plain` | single column | 5.63 | 5.15 | 0.91 |
| `zscore_rolling plain` | table | 6.30 | 5.18 | 0.82 |
| `weigh mean` | table | 1.35 | 0.23 | 0.17 |
| `resample sum` | single column | 3.81 | 2.20 | 0.58 |
| `resample mean` | single column | 3.36 | 2.90 | 0.86 |
| `resample count` | single column | 2.43 | 1.47 | 0.61 |
| `resample first` | single column | 1.94 | 3.06 | 1.58 |
| `resample max` | single column | 1.77 | 1.85 | 1.05 |
| `resample sum` | table | 3.45 | 3.27 | 0.95 |
| `resample mean` | table | 3.43 | 4.51 | 1.31 |
| `asfreq last` | table | 2.56 | 7.56 | 2.95 |
| `insert_gaps plain` | table | 2.05 | 3.93 | 1.92 |
| `window mean` | table | 2.83 | 2.02 | 0.71 |
| `window sum` | table | 2.70 | 1.97 | 0.73 |
| `window min` | table | 2.73 | 1.97 | 0.72 |
| `window max` | table | 2.71 | 2.01 | 0.74 |
| `window count` | table | 2.71 | 1.95 | 0.72 |
| `resampler sum` | table | 4.03 | 3.27 | 0.81 |
| `resampler mean` | table | 3.28 | 4.52 | 1.38 |
| `resampler min` | table | 2.96 | 2.53 | 0.85 |
| `resampler max` | table | 2.71 | 2.50 | 0.92 |
| `resampler first` | table | 2.46 | 4.61 | 1.87 |
| `resampler last` | table | 2.08 | 8.02 | 3.86 |
| `resampler count` | table | 3.03 | 1.99 | 0.66 |
| `resampler asfreq` | table | 1.13 | 3.95 | 3.48 |
| `resampler ffill` | table | 0.68 | 1.34 | 1.98 |
| `resampler bfill` | table | 0.65 | 1.34 | 2.06 |
| `resampler nearest` | table | 1.65 | 1.33 | 0.81 |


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
rows in this report are from the run after the fixes. Table 34 lists the ratio (PlussMic time over pandas time) before and after.

**Table 34. Performance: calls that were slower than pandas, before and after the fixes**
| Family | Group | Call | Ratio before | Ratio after | PlussMic ms before | PlussMic ms after |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| core | frame | `filter` | 127.1 | 0.46 | 848.00 | 2.46 |
| core | series | `shift` | 15.3 | 0.26 | 13.00 | 0.18 |
| core | frame | `shift` | 16.7 | 0.34 | 36.00 | 0.48 |
| core | series | `quantile` | 20.8 | 0.95 | 190.60 | 6.69 |
| core | frame | `sum` | 12.2 | 0.20 | 31.30 | 0.42 |
| core | frame | `drop_duplicates` | 14.1 | 1.03 | 68.60 | 4.15 |
| reductions | series | `any__mixed` | 814.8 | 0.19 | 2.20 | 0.00 |
| reductions | series | `all__mixed` | 758.6 | 0.19 | 2.20 | 0.00 |
| reductions | series | `any__false` | 141.9 | 1.61 | 2.20 | 0.02 |
| reductions | series | `all__true` | 119.6 | 1.38 | 2.20 | 0.02 |
| reductions | frame | `sum__keepnull` | 29.3 | 0.91 | 17.30 | 0.41 |
| reductions | frame | `mean__keepnull` | 33.3 | 0.94 | 17.30 | 0.42 |
| reductions | series | `percentiles__five` | 18.1 | 1.16 | 175.50 | 9.32 |
| reductions | frame | `percentiles__five` | 17.2 | 1.20 | 349.00 | 20.32 |
| missing | frame | `mask__plain` | 83.1 | 0.63 | 524.90 | 2.61 |
| missing | frame | `put__scalar` | 123.3 | 1.70 | 543.90 | 5.42 |
| missing | frame | `put__shelf` | 41.3 | 0.56 | 544.00 | 5.91 |
| missing | frame | `dropinvalid__any` | 71.2 | 1.36 | 566.40 | 7.59 |
| missing | frame | `slice__plain` | 588.5 | 0.88 | 15.30 | 0.02 |
| missing | series | `nnull__plain` | 10.6 | 0.18 | 5.40 | 0.06 |
| core | series | `diff` | 17.3 | 0.68 | 15.62 | 0.50 |
| reductions | series | `csmax__plain` | 18.7 | 1.71 | 16.21 | 1.38 |
| reductions | series | `csmin__plain` | 18.6 | 1.72 | 15.66 | 1.39 |
| core | series | `nunique` | 7.4 | 0.64 | 26.57 | 2.10 |
| core | series | `max` | 5.4 | 0.63 | 10.26 | 1.06 |
| core | series | `min` | 5.2 | 0.60 | 10.22 | 1.06 |
| core | series | `median` | 4.7 | 0.70 | 30.01 | 4.12 |
| missing | frame | `dropnull__all` | 12.8 | 0.58 | 18.26 | 0.84 |
| missing | series | `distinct__plain` | 5.7 | 0.37 | 30.84 | 1.96 |
| missing | series | `freq__plain` | 6.8 | 0.49 | 31.20 | 2.34 |
| text | series | `lower__plain` | 4.8 | 0.19 | 56.81 | 2.07 |
| text | series | `upper__plain` | 3.4 | 0.14 | 56.93 | 2.21 |
| text | series | `casefold__plain` | 4.8 | 0.20 | 57.49 | 2.21 |
| text | series | `chars__tail` | 4.8 | 0.13 | 87.61 | 2.19 |
| text | series | `chars__window` | 4.5 | 0.14 | 88.73 | 2.51 |
| text | series | `count__literal` | 5.1 | 0.71 | 203.68 | 27.27 |
| text | series | `matches__search` | 5.4 | 0.49 | 190.22 | 16.70 |
| missing | series | `top__plain` | 4.1 | 0.57 | 30.03 | 5.09 |
| missing | series | `bottom__plain` | 4.4 | 0.66 | 29.84 | 4.86 |
| missing | frame | `isnan__plain` | 5.3 | 0.33 | 6.78 | 0.61 |
| reductions | series | `corr__kendall` | 14.2 | 0.88 | 20.64 | 0.68 |
| group | frame | `sum__keepnull` | 7.2 | 0.57 | 103.28 | 8.22 |
| group | series | `transform__op` | 4.2 | 0.45 | 39.63 | 4.18 |
| group | frame | `transform__specs` | 4.0 | 0.33 | 75.44 | 6.47 |
| missing | series | `ffill__plain` | 3.2 | 0.86 | 4.02 | 1.06 |
| missing | series | `bfill__plain` | 4.6 | 0.87 | 3.90 | 1.07 |
| reductions | frame | `all__true` | 7.0 | 0.55 | 8.80 | 0.65 |
| reductions | frame | `any__mixed` | 6.3 | 0.02 | 7.46 | 0.02 |
| reductions | frame | `describe__plain` | 5.2 | 0.32 | 174.91 | 9.83 |
| reductions | series | `describe__plain` | 4.2 | 0.47 | 87.64 | 8.96 |
| elementwise | series | `pow__scalar` | 5.2 | 0.74 | 12.65 | 1.48 |
| elementwise | frame | `pow__scalar` | 6.8 | 0.77 | 22.57 | 2.44 |
| missing | frame | `top__plain` | 5.7 | 0.46 | 65.80 | 5.08 |
| missing | frame | `bottom__plain` | 6.1 | 0.47 | 66.31 | 4.87 |
| core | series | `dropna` | 3.3 | 0.58 | 8.90 | 1.39 |
| core | series | `ewm_mean` | 5.2 | 0.36 | 34.77 | 2.38 |
| core | frame | `corr` | 3.3 | 0.34 | 24.68 | 2.58 |
| core | frame | `merge` | 2.7 | 1.03 | 71.76 | 28.68 |
| calendar | series | `isnat__plain` | 2.5 | 2.36 | 0.66 | 0.57 |
| missing | series | `dropnan__plain` | 2.7 | 0.77 | 7.10 | 1.54 |
| missing | series | `dropinf__plain` | 2.6 | 0.81 | 7.02 | 1.53 |
| missing | series | `dropposinf__plain` | 2.9 | 1.32 | 8.58 | 2.66 |
| missing | series | `dropneginf__plain` | 3.0 | 1.19 | 8.26 | 2.68 |
| missing | frame | `take__plain` | 4.0 | 0.72 | 1.71 | 0.53 |
| reductions | series | `count__values` | 6.1 | 0.12 | 2.40 | 0.06 |
| reductions | frame | `count__cases` | 3.8 | 0.06 | 4.21 | 0.06 |
| reductions | frame | `csmax__cases` | 4.4 | 0.48 | 19.52 | 2.01 |
| reductions | frame | `csmin__cases` | 4.4 | 0.53 | 19.58 | 2.19 |
| reductions | frame | `corr_with__pearson` | 3.2 | 0.12 | 137.68 | 4.97 |
| reductions | frame | `covar__ddof1` | 4.9 | 0.29 | 39.66 | 2.31 |
| reductions | frame | `covar__complete` | 5.9 | 0.52 | 39.62 | 3.21 |
| core | series | `filter` | 1.5 | 0.70 | 2.93 | 1.30 |
| core | series | `rolling_mean` | 2.0 | 1.06 | 21.53 | 10.86 |
| reductions | series | `matmul__plain` | 7.5 | 0.84 | 1.32 | 0.12 |
| reductions | series | `mode__tied` | 3.2 | 1.24 | 13.63 | 4.13 |
| reductions | series | `mode__single` | 1.7 | 0.80 | 8.23 | 3.67 |
| reductions | series | `rank__lowest` | 1.6 | 0.70 | 182.08 | 77.16 |
| reductions | series | `rank__nulls_bottom` | 1.5 | 0.93 | 115.78 | 69.63 |
| reductions | frame | `mode__single` | 1.5 | 0.74 | 17.86 | 8.20 |
| reductions | frame | `rank__lowest` | 2.3 | 1.12 | 318.09 | 149.45 |
| reductions | frame | `rank__dense` | 2.0 | 1.12 | 277.12 | 149.52 |
| missing | series | `nposinf__plain` | 1.7 | 0.41 | 1.75 | 0.32 |
| missing | series | `nneginf__plain` | 1.8 | 0.42 | 1.68 | 0.32 |
| missing | series | `fillinvalid__plain` | 1.9 | 1.99 | 3.76 | 3.22 |
| missing | series | `dropinvalid__plain` | 1.7 | 0.88 | 8.31 | 3.48 |
| missing | frame | `fillposinf__plain` | 1.7 | 1.29 | 4.99 | 4.57 |
| missing | frame | `dropneginf__any` | 1.7 | 0.94 | 8.96 | 5.15 |
| group | series | `transform__specs` | 2.2 | 0.27 | 44.83 | 5.15 |
| text | series | `has__regex` | 2.1 | 0.68 | 98.54 | 31.23 |
| text | series | `extract__plain` | 1.9 | 0.67 | 229.00 | 78.35 |
| reshape | frame | `stack__plain` | 448.1 | 3.95 | 367.45 | 3.74 |
| reshape | frame | `pivot__plain` | 10.0 | 1.80 | 12.93 | 2.92 |
| reshape | frame | `pivot_table__sum` | 2.8 | 1.15 | 20.90 | 10.67 |
| merge | frame | `unify__left` | 3.0 | 1.34 | 19.30 | 8.39 |
| merge | frame | `unify__two_keys` | 4.5 | 1.17 | 48.00 | 11.80 |
| merge | frame | `join__plain` | 13.3 | 2.15 | 7.70 | 1.19 |
| merge | frame | `combine__update` | 27.6 | 2.07 | 31.70 | 1.82 |
| merge | frame | `combine__update_fill` | 21.8 | 1.85 | 32.00 | 2.31 |
| labels | series | `has__values` | 15,496.2 | 0.51 | 40,600.00 | 1.30 |
| labels | frame | `align__plain` | 98.0 | 4.31 | 146.00 | 4.65 |
| window | series | `lag__one` | 0.9 | 0.42 | 0.57 | 0.28 |
| window | series | `lag__five` | 2.2 | 0.40 | 1.45 | 0.27 |
| window | series | `lead__one` | 2.1 | 0.41 | 1.55 | 0.28 |
| window | series | `diff__three` | 1.6 | 0.69 | 1.09 | 0.50 |
| window | frame | `lag__one` | 5.1 | 1.52 | 1.88 | 0.57 |
| window | frame | `lead__five` | 5.1 | 1.50 | 1.90 | 0.56 |
| window | frame | `diff__one` | 1.2 | 0.90 | 1.13 | 0.88 |
| window | series | `lag__one` | 22.5 | 0.42 | 14.81 | 0.28 |
| window | series | `lag__five` | 21.9 | 0.40 | 14.69 | 0.27 |
| window | series | `lead__one` | 22.5 | 0.41 | 14.66 | 0.28 |
| window | series | `lead__five` | 22.5 | 0.44 | 14.65 | 0.29 |
| window | series | `diff__three` | 1.6 | 0.69 | 1.08 | 0.50 |
| window | series | `returns__positive` | 5.1 | 0.31 | 17.25 | 1.43 |
| window | series | `returns__five` | 5.1 | 0.30 | 17.28 | 1.43 |
| window | series | `log_returns__positive` | 5.2 | 0.93 | 19.27 | 4.30 |
| window | series | `rolling__min` | 2.2 | 0.46 | 27.08 | 6.34 |
| window | series | `rolling__max` | 2.4 | 0.49 | 27.03 | 6.46 |
| window | series | `rolling__std` | 2.7 | 0.76 | 43.37 | 13.26 |
| window | series | `rolling__var` | 2.9 | 0.81 | 42.92 | 13.29 |
| window | series | `expanding__max` | 2.5 | 0.58 | 28.01 | 6.44 |
| window | series | `ewm__std` | 4.6 | 0.35 | 42.31 | 3.26 |
| window | series | `ewm__var` | 5.3 | 0.37 | 41.87 | 2.94 |
| window | series | `ewm__not_adjusted` | 1.6 | 0.84 | 10.57 | 5.64 |
| window | frame | `lag__one` | 78.1 | 1.52 | 28.70 | 0.57 |
| window | frame | `lead__five` | 78.3 | 1.50 | 29.11 | 0.56 |
| window | frame | `diff__one` | 1.9 | 0.90 | 1.89 | 0.88 |
| window | frame | `returns__positive` | 3.7 | 0.28 | 34.44 | 2.76 |
| window | frame | `log_returns__positive` | 4.4 | 0.95 | 38.70 | 8.56 |
| window | frame | `rolling__min` | 1.9 | 0.47 | 53.67 | 13.46 |
| window | frame | `rolling__max` | 2.0 | 0.48 | 54.31 | 13.92 |
| ts | series | `fill_gaps__forward` | 267.4 | 1.96 | 72.21 | 0.34 |
| ts | series | `fill_gaps__backward` | 278.1 | 1.96 | 72.30 | 0.35 |
| ts | frame | `fill_gaps__forward` | 158.9 | 0.64 | 149.36 | 0.50 |
| ts | frame | `fill_gaps__backward` | 149.1 | 0.56 | 149.06 | 0.53 |
| ts | series | `zscore_rolling__plain` | 13.1 | 0.91 | 86.41 | 5.15 |
| ts | frame | `zscore_rolling__plain` | 12.1 | 0.82 | 85.45 | 5.18 |
| ts | series | `add__exact` | 8.1 | 1.50 | 12.99 | 2.09 |
| ts | series | `div__exact` | 8.6 | 1.49 | 13.00 | 2.26 |
| access | frame | `query__expression` | 57,820.7 | 0.87 | 81,527.20 | 1.26 |
| access | series | `cast_timeline__iso` | 5.7 | 0.20 | 639.96 | 23.06 |
| access | frame | `cast_timeline__iso` | 5.6 | 0.13 | 1,265.83 | 29.71 |
| access | frame | `equals__same` | 29.0 | 0.82 | 77.39 | 2.28 |
| access | frame | `equals__different` | 211.1 | 1.47 | 59.31 | 0.42 |
| access | frame | `unstack__term` | 9.8 | 0.48 | 411.58 | 21.68 |
| ts | frame | `add__exact` | 9.0 | 1.54 | 38.22 | 6.38 |
| ts | frame | `align_to__exact` | 9.9 | 0.86 | 40.23 | 3.19 |
| ts | frame | `asfreq__last` | 14.8 | 2.95 | 38.06 | 7.56 |
| ts | frame | `insert_gaps__plain` | 15.5 | 1.92 | 31.86 | 3.93 |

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

The window family (shifts, returns, rolling, expanding and exponential windows) came in with its own findings. A moving sum, mean, variance or deviation
was a difference of two prefix sums over the whole column, which loses digits when the values are large and sit close together: the sum and the
variance differed from pandas by up to 5e-8 (relative), above the tolerance of 1e-8. They are now one pass that adds the cell entering the window and
removes the cell leaving it, with a running compensation, and they agree. A moving or growing minimum and maximum keep a queue of the candidate cells
(a growing maximum had been a pass over every window, quadratic in the length). `lag`, `lead`, `returns` and `log_returns` are one pass over the cells
instead of building shifted copies, and an exponentially weighted mean without adjustment, which lost every cell after a NaN, now carries the mean past it
as pandas does. An adjusted exponential variance and deviation are one pass of four running sums. The library's own `movsum`, `movvar`, `movmin` and
`movmax` were tried first and take about 70 to 135 ms for a million cells, more than these passes and with no missing-cell handling, so the passes stay.
All 531 comparisons agree.

A sixth pass took the seven calls that were still more than twice as slow. The regex test `has` (case-insensitive) searched the cells one after another and
copied every cell into a new string first; it now searches each cell where it lies and runs runs of rows side by side, and the regex test of a Note
(`regex().search`) stops at the first accepted match and no longer copies the cell. `extract` matched the cells one after another and built its
columns by appending; each row now writes its own cells and runs of rows go side by side. The engine itself is the standard regular-expression engine,
and a plain loop of it on one thread takes about 190 ms for these 200,000 cells, so the calls that stay near pandas (`count`, `replace` and `split` with
a regex, 0.8 to 1.3 times) are bound by that engine, which a different engine would have to replace. The earlier suspects `isnat` and `sum` came out
as noise: in repeated runs they sit between 0.9 and 2.1 times, with the machine load changing the result more than the code.

A seventh pass took the shifts. A shifted column was slow for two reasons. The loop that copied the values and set the flags in one go ran four times
slower whenever the new column and the flags landed at addresses a page apart (the processor then treats a store and a later load as the same
address), which made the call take 0.5 ms or 2 ms depending on where the memory happened to be. It is now a block copy of the values followed by the
flags of each block, read while the block is still in the cache, and the difference of two cells is a subtraction loop followed by a flag loop in the
same way. The second reason was in the table calls: each column was made on another thread, and a column made on another thread is freed on the calling
thread, so the library never reused its buffer and every call paid for fresh memory. The columns of a table are now made one after another, and a table
costs the sum of its columns (a column of `lag` takes 0.3 ms, a table of two takes 0.56 ms). All 531 comparisons still agree.

No call of the families before reshape is more than twice as slow as pandas now. The calls that stay near pandas, and are bound by what they do, are:

- The regex calls `count`, `replace` and `split`, 0.8 to 1.3 times: they are bound by the standard regular-expression engine.
- `lag` and `lead` of a table, 1.5 times: pandas shifts the table as one block in 0.4 ms, and PlussMic makes each column and its flags.

The reshape family came in with three slow calls. `stack` took 367 ms: giving each long row its case and feature as a label read the cell of every level
through a lookup by name for each row and wrote each number through a text stream; the levels are now looked up once, the rows are written side by side,
and a number is written with one formatted print (the same text), which brought it to about 13 ms. The key of every pivot row and column was built with
the output engine, which sets up its options for each cell; it is now written directly, and the pivot table and the pivot of 10,000 rows lost about a
third of their time. `stack` still costs about 14 times pandas, because pandas concatenates the columns and builds no labels, while PlussMic writes a label
for each of the 400,000 long rows; the pivot calls are also slower than pandas (2 and 5 times) because their row and column keys are built as text.
`transpose` and `lengthen` and the contingency table are faster than pandas, and all 11 reshape comparisons agree.

The merge family came in with the slow joins: `unify` built a text key for every row of both tables and looked each up in a map of strings. It now gives every
key an id in one flat table (a number key is one 64-bit word, a negative zero and every NaN share a word), lists the rows of each id once, and writes the
result from those lists; text, time and missing keys keep the text path. `join`, `combine` and `update` took 8 to 30 times pandas because two tables with
equal case labels still built and matched the label text; they now see that the labels are equal and skip the matching, and `put` writes the chosen cells
in one pass and keeps the labels. After the changes the 19 merge calls are between 0.1 and 1.8 times pandas, and all agree.

The labels family found one defect and one quadratic call. Sorting by the levels of a structured case axis ordered the joined text, so the level value 10
came before 2; it now orders each level by its own type (a test covers it). `has` with a Shelf of values was or-ed once per value and took 40 s; the values
now go into one flat table and each label is looked up once (about 4 ms). `find`, the label sets (`unite`, `intersect`, `diff`, `symdiff`) and `align` use
the same ids instead of text, and `monotonic` scans the cells directly. The frame `align` finds the pairing of the new labels with the old once and applies it to every column, as pandas reindexes all its blocks with one indexer,
and `freq` orders pairs of two numbers before it writes the text of the labels it keeps. These calls stay between 1.5 and 3.5 times pandas and agree on every
comparison: the sets build the result Shelf with a take and an append; `freq` writes the text of every distinct label (a label is text in PlussMic, and a
number in the pandas index); the frame `align` rebuilds every column. `duplicated` and the groups of whole-number cells look each value up in an array indexed by the value when the values lie in a range not much wider than the number of rows (the order of the groups is still the order of first appearance), which brought `duplicated` to the speed of pandas. Sorting by several whole-number case levels sorts one combined key once instead of once per level, and taking cells of a text column copies the chosen texts once into the new column. The case-label calls that stay slower are listed with their ratios in the tables of that family and are not hidden.

The SQL family runs nine statements (select with a filter, an expression, an order and a limit; whole-table and grouped aggregates with `HAVING`; `DISTINCT`;
an inner and a left join with a second source) and all agree. PlussMic is 4 to 25 times faster than writing the table into SQLite from pandas, because most of
the pandas time is `to_sql`; the comparison says nothing about the SQLite engine itself, which both sides share.

## Reproduce

```bash
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family core --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family elementwise --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family reductions --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family text --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family calendar --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family missing --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family group --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family sort --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family window --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family reshape --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family merge --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family labels --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family sql --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family ts --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family access --rows 1000000 --repeats 5
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family io --rows 1000000 --repeats 5
python3 PlussMic/benchmarks/pandas_parity/report.py
```

`run.py` writes the inputs, builds and runs `bench.cpp` with `pluss`, times the pandas calls, compares the results and adds them to
`results.json`; each `--family` replaces only its own rows. `report.py` turns that file into this page and into `PANDAS_PARITY_COVERAGE.md`. The raw
numbers of the run in this report are in [`pandas_parity/results.json`](../../PlussMic/benchmarks/pandas_parity/results.json).
