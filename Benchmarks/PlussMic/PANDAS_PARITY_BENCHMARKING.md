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
PlussMic was faster in 644 calls, up to two times slower in 135, and more than two times slower in 68. The widest gap is
`equals different` on a table, at 114.5 times the pandas time, so it is the first call to examine.
The slowest ten calls are `equals different` (114.5 times), `case_slice range` (28.4 times), `map cells` (20.4 times), `map cells` (18.8 times), `transform cells` (17.0 times), `tally grp` (14.5 times), `update other` (14.4 times), `stack plain` (13.6 times), `equals same` (13.1 times), `labels_map tag` (12.1 times).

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
| `sum` | single column | 1.51 | 2.49 | 1.65 |
| `mean` | single column | 1.70 | 2.48 | 1.46 |
| `std` | single column | 4.77 | 3.09 | 0.65 |
| `var` | single column | 3.47 | 3.08 | 0.89 |
| `min` | single column | 1.63 | 1.08 | 0.67 |
| `max` | single column | 1.63 | 1.07 | 0.65 |
| `median` | single column | 5.67 | 4.09 | 0.72 |
| `nunique` | single column | 3.22 | 1.29 | 0.40 |
| `corr` | single column | 7.61 | 2.31 | 0.30 |
| `cumsum` | single column | 5.49 | 1.95 | 0.36 |
| `shift` | single column | 0.66 | 0.18 | 0.28 |
| `diff` | single column | 0.74 | 1.08 | 1.47 |
| `abs` | single column | 0.68 | 0.11 | 0.17 |
| `add` | single column | 0.74 | 0.30 | 0.40 |
| `mul_scalar` | single column | 0.69 | 0.09 | 0.13 |
| `clip` | single column | 4.65 | 0.76 | 0.16 |
| `fillna` | single column | 1.64 | 1.07 | 0.65 |
| `dropna` | single column | 2.38 | 1.38 | 0.58 |
| `filter` | single column | 1.81 | 1.33 | 0.74 |
| `sort` | single column | 77.63 | 33.45 | 0.43 |
| `rank` | single column | 75.42 | 67.10 | 0.89 |
| `quantile` | single column | 7.13 | 6.47 | 0.91 |
| `rolling_mean` | single column | 10.59 | 10.61 | 1.00 |
| `ewm_mean` | single column | 6.63 | 2.37 | 0.36 |
| `sum` | table | 2.23 | 0.42 | 0.19 |
| `mean` | table | 4.15 | 0.42 | 0.10 |
| `std` | table | 8.68 | 1.60 | 0.18 |
| `corr` | table | 7.34 | 2.57 | 0.35 |
| `group_sum` | table | 8.57 | 4.34 | 0.51 |
| `group_mean` | table | 8.51 | 4.29 | 0.50 |
| `group_count` | table | 8.38 | 6.19 | 0.74 |
| `sort` | table | 91.62 | 32.63 | 0.36 |
| `filter` | table | 4.86 | 2.39 | 0.49 |
| `merge` | table | 26.41 | 50.00 | 1.89 |
| `dropna` | table | 9.15 | 3.07 | 0.34 |
| `fillna` | table | 4.86 | 1.77 | 0.36 |
| `cumsum` | table | 11.54 | 3.90 | 0.34 |
| `shift` | table | 1.32 | 0.40 | 0.31 |
| `rank` | table | 167.57 | 139.84 | 0.83 |
| `drop_duplicates` | table | 4.13 | 3.26 | 0.79 |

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
| `add scalar` | single column | 0.78 | 0.12 | 0.16 |
| `add scalar` | table | 0.57 | 0.28 | 0.50 |
| `sub scalar` | single column | 0.76 | 0.10 | 0.13 |
| `sub scalar` | table | 0.59 | 0.25 | 0.42 |
| `mul scalar` | single column | 0.73 | 0.12 | 0.16 |
| `mul scalar` | table | 0.58 | 0.25 | 0.42 |
| `div scalar` | single column | 0.80 | 0.10 | 0.13 |
| `div scalar` | table | 0.56 | 0.32 | 0.57 |
| `truediv scalar` | single column | 0.72 | 0.11 | 0.15 |
| `truediv scalar` | table | 0.57 | 0.29 | 0.51 |
| `floordiv scalar` | single column | 11.16 | 0.72 | 0.06 |
| `floordiv scalar` | table | 20.80 | 1.42 | 0.07 |
| `mod scalar` | single column | 11.22 | 1.75 | 0.16 |
| `mod scalar` | table | 20.78 | 4.11 | 0.20 |
| `pow scalar` | single column | 1.93 | 1.22 | 0.63 |
| `pow scalar` | table | 3.19 | 2.44 | 0.77 |
| `radd scalar` | single column | 0.72 | 0.47 | 0.65 |
| `radd scalar` | table | 0.56 | 0.87 | 1.55 |
| `rsub scalar` | single column | 0.78 | 0.46 | 0.58 |
| `rsub scalar` | table | 0.60 | 0.86 | 1.44 |
| `rmul scalar` | single column | 0.74 | 0.44 | 0.59 |
| `rmul scalar` | table | 0.57 | 0.85 | 1.51 |
| `rdiv scalar` | single column | 0.75 | 0.45 | 0.59 |
| `rdiv scalar` | table | 0.56 | 0.86 | 1.55 |
| `rtruediv scalar` | single column | 0.76 | 0.46 | 0.60 |
| `rtruediv scalar` | table | 0.56 | 0.86 | 1.54 |
| `rfloordiv scalar` | single column | 8.16 | 0.84 | 0.10 |
| `rfloordiv scalar` | table | 14.99 | 1.68 | 0.11 |
| `rmod scalar` | single column | 4.09 | 0.73 | 0.18 |
| `rmod scalar` | table | 7.26 | 1.49 | 0.21 |
| `rpow scalar` | single column | 8.14 | 10.76 | 1.32 |
| `rpow scalar` | table | 15.66 | 21.86 | 1.40 |
| `add shelf` | single column | 0.77 | 0.37 | 0.48 |
| `sub shelf` | single column | 0.83 | 0.35 | 0.43 |
| `mul shelf` | single column | 0.80 | 0.32 | 0.41 |
| `div shelf` | single column | 0.83 | 0.33 | 0.40 |
| `truediv shelf` | single column | 0.78 | 0.34 | 0.44 |
| `floordiv shelf` | single column | 9.61 | 0.59 | 0.06 |
| `mod shelf` | single column | 9.92 | 1.43 | 0.14 |
| `pow shelf` | single column | 10.65 | 11.43 | 1.07 |
| `add frame` | table | 0.58 | 0.90 | 1.54 |
| `sub frame` | table | 0.59 | 0.90 | 1.51 |
| `mul frame` | table | 0.59 | 0.90 | 1.53 |
| `div frame` | table | 0.59 | 0.91 | 1.53 |
| `eq scalar` | single column | 1.17 | 0.39 | 0.33 |
| `eq scalar` | table | 2.03 | 0.77 | 0.38 |
| `ne scalar` | single column | 0.73 | 0.39 | 0.53 |
| `ne scalar` | table | 2.04 | 0.77 | 0.38 |
| `lt scalar` | single column | 1.09 | 0.38 | 0.35 |
| `lt scalar` | table | 2.61 | 0.78 | 0.30 |
| `le scalar` | single column | 1.14 | 0.41 | 0.36 |
| `le scalar` | table | 2.77 | 0.77 | 0.28 |
| `gt scalar` | single column | 1.21 | 0.40 | 0.33 |
| `gt scalar` | table | 2.58 | 0.76 | 0.30 |
| `ge scalar` | single column | 1.11 | 0.39 | 0.36 |
| `ge scalar` | table | 2.27 | 0.76 | 0.34 |
| `compare scalar` | single column | 0.72 | 0.39 | 0.55 |
| `compare scalar` | table | 2.80 | 0.80 | 0.28 |
| `lt nonstrict` | table | 2.75 | 0.80 | 0.29 |
| `gt nonstrict` | table | 2.73 | 0.78 | 0.29 |
| `lt shelf` | single column | 1.92 | 0.43 | 0.22 |
| `ge shelf` | single column | 1.91 | 0.44 | 0.23 |
| `eq shelf` | single column | 1.14 | 0.16 | 0.14 |
| `ne shelf` | single column | 1.10 | 0.17 | 0.15 |
| `le shelf` | single column | 1.09 | 0.17 | 0.15 |
| `gt shelf` | single column | 1.16 | 0.17 | 0.14 |
| `lt missing` | single column | 1.14 | 0.40 | 0.35 |
| `eq missing` | single column | 1.12 | 0.59 | 0.52 |
| `ne missing` | single column | 1.15 | 0.60 | 0.53 |
| `land shelf` | single column | 0.98 | 0.42 | 0.43 |
| `land frame` | table | 2.51 | 1.10 | 0.44 |
| `lor shelf` | single column | 1.03 | 0.40 | 0.39 |
| `lor frame` | table | 2.40 | 1.10 | 0.46 |
| `lxor shelf` | single column | 1.10 | 0.40 | 0.36 |
| `lxor frame` | table | 2.21 | 1.16 | 0.53 |
| `rand shelf` | single column | 0.91 | 0.41 | 0.46 |
| `rand frame` | table | 2.26 | 1.11 | 0.49 |
| `ror shelf` | single column | 1.07 | 0.39 | 0.36 |
| `ror frame` | table | 2.36 | 1.12 | 0.47 |
| `rxor shelf` | single column | 0.91 | 0.37 | 0.41 |
| `rxor frame` | table | 2.29 | 1.09 | 0.48 |
| `abs plain` | single column | 0.73 | 0.12 | 0.16 |
| `abs plain` | table | 1.51 | 0.28 | 0.18 |
| `exp plain` | single column | 3.08 | 1.47 | 0.48 |
| `exp plain` | table | 5.99 | 2.92 | 0.49 |
| `log plain` | single column | 3.28 | 1.51 | 0.46 |
| `log plain` | table | 6.14 | 2.90 | 0.47 |
| `clip plain` | single column | 4.48 | 0.86 | 0.19 |
| `clip plain` | table | 7.94 | 1.63 | 0.20 |
| `round zero` | single column | 0.75 | 0.18 | 0.24 |
| `round zero` | table | 1.55 | 0.50 | 0.32 |
| `round two` | single column | 1.12 | 0.53 | 0.47 |
| `round two` | table | 2.28 | 1.10 | 0.48 |
| `round negative` | single column | 1.06 | 0.57 | 0.53 |
| `between open` | single column | 1.84 | 1.18 | 0.64 |
| `between closed` | single column | 1.91 | 1.13 | 0.59 |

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
| `prod plain` | single column | 2.17 | 1.26 | 0.58 |
| `skew plain` | single column | 5.67 | 3.63 | 0.64 |
| `kurtosis plain` | single column | 5.55 | 3.34 | 0.60 |
| `se mean` | single column | 7.71 | 3.01 | 0.39 |
| `std population` | single column | 5.02 | 3.05 | 0.61 |
| `var population` | single column | 3.67 | 3.04 | 0.83 |
| `std ddof2` | single column | 4.97 | 3.16 | 0.64 |
| `var ddof2` | single column | 3.65 | 2.98 | 0.82 |
| `count values` | single column | 0.35 | 0.06 | 0.17 |
| `count bool` | single column | 0.21 | 0.16 | 0.76 |
| `ndistinct dropnull` | single column | 21.29 | 28.59 | 1.34 |
| `ndistinct keepnull` | single column | 19.71 | 28.44 | 1.44 |
| `csmax plain` | single column | 0.81 | 1.38 | 1.71 |
| `csmin plain` | single column | 0.81 | 1.38 | 1.71 |
| `all mixed` | single column | 0.00 | 0.00 | 0.32 |
| `all true` | single column | 0.02 | 0.02 | 1.36 |
| `any mixed` | single column | 0.00 | 0.00 | 0.35 |
| `any false` | single column | 0.02 | 0.02 | 1.57 |
| `corr spearman` | single column | 176.11 | 189.80 | 1.08 |
| `corr kendall` | single column | 1.02 | 0.68 | 0.66 |
| `corr_with pearson` | single column | 8.06 | 2.13 | 0.26 |
| `covar ddof1` | single column | 7.92 | 2.09 | 0.26 |
| `covar ddof0` | single column | 8.18 | 2.10 | 0.26 |
| `matmul plain` | single column | 0.13 | 0.11 | 0.79 |
| `mode tied` | single column | 3.87 | 4.20 | 1.09 |
| `mode single` | single column | 4.77 | 3.69 | 0.77 |
| `percentiles five` | single column | 8.24 | 9.27 | 1.12 |
| `describe plain` | single column | 19.25 | 8.88 | 0.46 |
| `cumprod plain` | single column | 4.92 | 2.17 | 0.44 |
| `cummax plain` | single column | 5.33 | 1.99 | 0.37 |
| `cummin plain` | single column | 5.44 | 2.05 | 0.38 |
| `cumsum keepnull` | single column | 3.92 | 3.88 | 0.99 |
| `cummax keepnull` | single column | 3.91 | 3.84 | 0.98 |
| `rank lowest` | single column | 124.62 | 76.86 | 0.62 |
| `rank highest` | single column | 124.21 | 76.73 | 0.62 |
| `rank first` | single column | 129.47 | 76.83 | 0.59 |
| `rank dense` | single column | 124.22 | 76.85 | 0.62 |
| `rank descending` | single column | 124.51 | 76.93 | 0.62 |
| `rank percentage` | single column | 125.36 | 76.95 | 0.61 |
| `rank nulls_top` | single column | 75.36 | 69.70 | 0.92 |
| `rank nulls_bottom` | single column | 75.97 | 69.86 | 0.92 |
| `sum cases` | table | 2.41 | 0.40 | 0.17 |
| `sum features` | table | 65.47 | 12.15 | 0.19 |
| `mean cases` | table | 3.91 | 0.40 | 0.10 |
| `mean features` | table | 66.86 | 13.13 | 0.20 |
| `std cases` | table | 8.33 | 1.58 | 0.19 |
| `std features` | table | 89.13 | 18.48 | 0.21 |
| `var cases` | table | 5.90 | 1.62 | 0.28 |
| `var features` | table | 81.90 | 16.70 | 0.20 |
| `min cases` | table | 3.48 | 1.25 | 0.36 |
| `min features` | table | 69.89 | 12.40 | 0.18 |
| `max cases` | table | 3.62 | 1.30 | 0.36 |
| `max features` | table | 69.75 | 12.91 | 0.19 |
| `median cases` | table | 10.40 | 3.87 | 0.37 |
| `median features` | table | 140.90 | 16.23 | 0.12 |
| `count cases` | table | 1.38 | 0.06 | 0.04 |
| `count features` | table | 51.43 | 4.57 | 0.09 |
| `prod cases` | table | 4.39 | 1.29 | 0.29 |
| `prod features` | table | 65.69 | 12.82 | 0.20 |
| `skew cases` | table | 11.03 | 7.14 | 0.65 |
| `kurtosis cases` | table | 11.11 | 6.46 | 0.58 |
| `se cases` | table | 14.27 | 5.79 | 0.41 |
| `se features` | table | 126.64 | 20.88 | 0.16 |
| `std ddof0` | table | 9.72 | 5.67 | 0.58 |
| `var ddof0` | table | 7.41 | 5.70 | 0.77 |
| `sum keepnull` | table | 0.46 | 0.42 | 0.91 |
| `mean keepnull` | table | 0.45 | 0.41 | 0.91 |
| `ndistinct cases` | table | 46.62 | 59.07 | 1.27 |
| `csmax cases` | table | 4.49 | 2.00 | 0.45 |
| `csmin cases` | table | 4.20 | 2.18 | 0.52 |
| `all true` | table | 1.20 | 0.67 | 0.55 |
| `any mixed` | table | 1.17 | 0.03 | 0.02 |
| `corr_with pearson` | table | 42.21 | 5.00 | 0.12 |
| `covar ddof1` | table | 7.88 | 2.31 | 0.29 |
| `covar complete` | table | 6.61 | 3.45 | 0.52 |
| `percentiles five` | table | 18.01 | 20.24 | 1.12 |
| `describe plain` | table | 33.27 | 9.79 | 0.29 |
| `mode single` | table | 11.50 | 8.13 | 0.71 |
| `matmul plain` | table | 17.62 | 21.43 | 1.22 |
| `cumprod plain` | table | 12.97 | 4.45 | 0.34 |
| `cummax plain` | table | 12.62 | 3.87 | 0.31 |
| `cummin plain` | table | 12.65 | 3.91 | 0.31 |
| `cumsum keepnull` | table | 8.04 | 7.15 | 0.89 |
| `rank lowest` | table | 136.91 | 149.34 | 1.09 |
| `rank dense` | table | 137.26 | 149.45 | 1.09 |
| `rank descending` | table | 176.61 | 139.58 | 0.79 |
| `rank percentage` | table | 174.61 | 138.36 | 0.79 |
| `rank nulls_top` | table | 167.46 | 141.62 | 0.85 |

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
| `strip plain` | single column | 18.79 | 1.82 | 0.10 |
| `strip chars` | single column | 22.50 | 4.37 | 0.19 |
| `lstrip plain` | single column | 18.44 | 1.68 | 0.09 |
| `lstrip chars` | single column | 20.90 | 3.93 | 0.19 |
| `rstrip plain` | single column | 18.67 | 1.72 | 0.09 |
| `rstrip chars` | single column | 19.80 | 4.16 | 0.21 |
| `lower plain` | single column | 12.08 | 2.29 | 0.19 |
| `upper plain` | single column | 16.74 | 2.26 | 0.13 |
| `casefold plain` | single column | 12.42 | 2.65 | 0.21 |
| `titlecase plain` | single column | 25.86 | 17.76 | 0.69 |
| `length plain` | single column | 18.17 | 2.17 | 0.12 |
| `starts plain` | single column | 28.65 | 1.72 | 0.06 |
| `ends plain` | single column | 29.16 | 1.73 | 0.06 |
| `has literal` | single column | 19.34 | 1.86 | 0.10 |
| `has ignorecase` | single column | 24.01 | 20.14 | 0.84 |
| `has regex` | single column | 52.22 | 29.45 | 0.56 |
| `count literal` | single column | 40.20 | 33.09 | 0.82 |
| `count regex` | single column | 109.27 | 94.13 | 0.86 |
| `matches search` | single column | 36.00 | 17.17 | 0.48 |
| `matches full` | single column | 38.27 | 11.05 | 0.29 |
| `fullmatch plain` | single column | 57.58 | 42.81 | 0.74 |
| `replace literal` | single column | 22.25 | 6.14 | 0.28 |
| `replace regex` | single column | 128.60 | 113.82 | 0.89 |
| `pad left` | single column | 21.48 | 15.22 | 0.71 |
| `pad right` | single column | 21.41 | 14.15 | 0.66 |
| `pad center` | single column | 22.03 | 16.39 | 0.74 |
| `chars window` | single column | 20.07 | 2.57 | 0.13 |
| `chars tail` | single column | 18.24 | 2.46 | 0.13 |
| `chars step` | single column | 20.80 | 3.90 | 0.19 |
| `normalize nfc` | single column | 33.96 | 9.63 | 0.28 |
| `normalize nfd` | single column | 29.67 | 8.97 | 0.30 |
| `normalize nfkc` | single column | 35.59 | 9.55 | 0.27 |
| `normalize nfkd` | single column | 30.81 | 8.56 | 0.28 |
| `encode base64` | single column | 56.16 | 9.40 | 0.17 |
| `split delimiter` | single column | 149.97 | 34.44 | 0.23 |
| `split limit` | single column | 170.44 | 34.45 | 0.20 |
| `split regex` | single column | 205.12 | 258.27 | 1.26 |
| `partition plain` | single column | 168.00 | 12.19 | 0.07 |
| `extract plain` | single column | 124.64 | 60.87 | 0.49 |
| `findall plain` | single column | 128.93 | 104.22 | 0.81 |
| `indicate plain` | single column | 354.83 | 27.98 | 0.08 |
| `split delimiter` | table | 140.74 | 34.01 | 0.24 |
| `split limit` | table | 162.38 | 34.19 | 0.21 |
| `split regex` | table | 204.95 | 255.81 | 1.25 |
| `partition plain` | table | 166.23 | 11.87 | 0.07 |
| `extract plain` | table | 126.61 | 60.27 | 0.48 |
| `findall plain` | table | 124.07 | 111.60 | 0.90 |
| `indicate plain` | table | 351.63 | 26.30 | 0.07 |
| `matches search` | table | 71.28 | 30.05 | 0.42 |
| `fullmatch plain` | table | 94.61 | 66.13 | 0.70 |
| `direct_strip plain` | single column | 17.65 | 1.74 | 0.10 |
| `direct_lstrip plain` | single column | 17.47 | 1.65 | 0.09 |
| `direct_rstrip plain` | single column | 17.55 | 1.65 | 0.09 |
| `direct_lower plain` | single column | 10.97 | 2.08 | 0.19 |
| `direct_upper plain` | single column | 15.68 | 2.12 | 0.14 |
| `direct_casefold plain` | single column | 10.82 | 2.35 | 0.22 |
| `direct_titlecase plain` | single column | 24.11 | 19.48 | 0.81 |
| `direct_starts plain` | single column | 27.65 | 1.67 | 0.06 |
| `direct_ends plain` | single column | 28.35 | 1.70 | 0.06 |
| `direct_matches search` | single column | 34.87 | 17.76 | 0.51 |
| `direct_fullmatch plain` | single column | 57.40 | 53.58 | 0.93 |
| `direct_pad left` | single column | 20.04 | 14.95 | 0.75 |
| `direct_chars window` | single column | 18.47 | 2.57 | 0.14 |
| `direct_normalize nfd` | single column | 29.23 | 9.71 | 0.33 |
| `direct_split delimiter` | single column | 147.98 | 34.26 | 0.23 |
| `direct_partition plain` | single column | 159.17 | 12.02 | 0.08 |
| `direct_extract plain` | single column | 119.58 | 60.42 | 0.51 |
| `direct_indicate plain` | single column | 351.07 | 26.49 | 0.08 |
| `strip plain` | table | 36.97 | 3.17 | 0.09 |
| `lstrip plain` | table | 35.55 | 3.16 | 0.09 |
| `rstrip plain` | table | 36.23 | 3.13 | 0.09 |
| `lower plain` | table | 33.00 | 11.44 | 0.35 |
| `upper plain` | table | 39.87 | 12.99 | 0.33 |
| `casefold plain` | table | 31.52 | 14.97 | 0.47 |
| `titlecase plain` | table | 44.79 | 29.67 | 0.66 |
| `length plain` | table | 48.84 | 3.67 | 0.08 |
| `starts plain` | table | 58.38 | 3.29 | 0.06 |
| `ends plain` | table | 59.37 | 3.41 | 0.06 |
| `has literal` | table | 39.10 | 4.63 | 0.12 |
| `count literal` | table | 92.01 | 57.45 | 0.62 |
| `replace literal` | table | 46.16 | 10.15 | 0.22 |
| `pad left` | table | 48.18 | 28.78 | 0.60 |
| `chars window` | table | 42.90 | 5.00 | 0.12 |
| `normalize nfd` | table | 52.99 | 20.58 | 0.39 |
| `encode base64` | table | 110.98 | 31.47 | 0.28 |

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
| `isnat plain` | single column | 0.48 | 0.59 | 1.22 |
| `valid plain` | single column | 0.59 | 0.40 | 0.67 |
| `year plain` | single column | 7.19 | 1.32 | 0.18 |
| `month plain` | single column | 7.20 | 1.32 | 0.18 |
| `day plain` | single column | 7.10 | 1.35 | 0.19 |
| `hour plain` | single column | 6.99 | 1.35 | 0.19 |
| `minute plain` | single column | 7.04 | 1.36 | 0.19 |
| `second plain` | single column | 7.33 | 1.33 | 0.18 |
| `weekday plain` | single column | 10.08 | 1.83 | 0.18 |
| `yearday plain` | single column | 7.51 | 1.67 | 0.22 |
| `quarter plain` | single column | 8.01 | 1.48 | 0.19 |
| `week plain` | single column | 17.18 | 3.22 | 0.19 |
| `weekend plain` | single column | 11.98 | 1.71 | 0.14 |
| `month_start plain` | single column | 8.14 | 1.63 | 0.20 |
| `month_end plain` | single column | 8.88 | 2.35 | 0.26 |
| `leap plain` | single column | 11.07 | 1.80 | 0.16 |
| `weekday_name plain` | single column | 59.85 | 36.66 | 0.61 |
| `month_name plain` | single column | 53.38 | 35.27 | 0.66 |
| `fmt plain` | single column | 426.26 | 72.69 | 0.17 |
| `iso plain` | single column | 1,373.39 | 189.46 | 0.14 |
| `epoch seconds` | single column | 2.64 | 1.39 | 0.52 |
| `epoch millis` | single column | 2.83 | 1.38 | 0.49 |
| `epoch days` | single column | 3.26 | 1.38 | 0.42 |
| `span days` | single column | 7.25 | 1.42 | 0.20 |
| `span seconds` | single column | 4.48 | 1.42 | 0.32 |
| `floor hour` | single column | 3.01 | 0.61 | 0.20 |
| `ceil hour` | single column | 3.29 | 0.62 | 0.19 |
| `round hour` | single column | 45.35 | 0.72 | 0.02 |
| `floor day` | single column | 4.42 | 0.62 | 0.14 |
| `ceil day` | single column | 4.00 | 0.62 | 0.15 |
| `round day` | single column | 44.39 | 0.73 | 0.02 |
| `date plain` | single column | 5.69 | 0.63 | 0.11 |
| `time plain` | single column | 21.23 | 0.70 | 0.03 |
| `shift days` | single column | 2.83 | 1.26 | 0.44 |
| `shift months` | single column | 19.88 | 2.95 | 0.15 |
| `shift years` | single column | 21.05 | 2.95 | 0.14 |
| `shift hours` | single column | 5.69 | 0.70 | 0.12 |
| `period month` | single column | 30.80 | 0.97 | 0.03 |
| `period year` | single column | 26.34 | 0.97 | 0.04 |
| `tz hour` | single column | 201.49 | 4.37 | 0.02 |
| `tz date` | single column | 2,166.68 | 2.72 | 0.00 |
| `utc hour` | single column | 8.56 | 1.57 | 0.18 |
| `year plain` | table | 13.64 | 2.71 | 0.20 |
| `month plain` | table | 13.41 | 2.70 | 0.20 |
| `weekday plain` | table | 19.10 | 3.68 | 0.19 |
| `floor hour` | table | 6.67 | 1.27 | 0.19 |
| `fmt plain` | table | 380.52 | 97.50 | 0.26 |
| `shift days` | table | 7.24 | 2.56 | 0.35 |
| `epoch seconds` | table | 5.55 | 2.81 | 0.51 |
| `localize new_york` | single column | 1,953.36 | 10.88 | 0.01 |
| `span days_reversed` | single column | 6.91 | 1.44 | 0.21 |
| `localize new_york` | table | 7,417.36 | 23.58 | 0.00 |
| `isnat plain` | table | 1.56 | 1.23 | 0.79 |
| `valid plain` | table | 1.70 | 0.83 | 0.49 |
| `day plain` | table | 29.12 | 2.71 | 0.09 |
| `hour plain` | table | 22.62 | 2.76 | 0.12 |
| `minute plain` | table | 20.25 | 2.69 | 0.13 |
| `second plain` | table | 23.49 | 2.76 | 0.12 |
| `yearday plain` | table | 27.38 | 3.37 | 0.12 |
| `quarter plain` | table | 31.64 | 2.86 | 0.09 |
| `week plain` | table | 42.67 | 6.43 | 0.15 |
| `weekend plain` | table | 40.72 | 3.42 | 0.08 |
| `month_start plain` | table | 27.64 | 3.34 | 0.12 |
| `month_end plain` | table | 25.77 | 4.69 | 0.18 |
| `leap plain` | table | 31.00 | 3.63 | 0.12 |
| `weekday_name plain` | table | 173.54 | 73.04 | 0.42 |
| `month_name plain` | table | 183.20 | 70.48 | 0.38 |
| `iso plain` | table | 4,208.86 | 377.50 | 0.09 |
| `span days` | table | 18.61 | 2.88 | 0.15 |
| `ceil hour` | table | 14.44 | 1.29 | 0.09 |
| `round hour` | table | 129.89 | 1.46 | 0.01 |
| `date plain` | table | 19.61 | 1.28 | 0.07 |
| `time plain` | table | 67.05 | 1.49 | 0.02 |
| `period month` | table | 93.78 | 2.69 | 0.03 |
| `tz hour` | table | 587.08 | 11.72 | 0.02 |
| `utc hour` | table | 28.12 | 3.59 | 0.13 |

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
| `isnull plain` | single column | 0.49 | 0.32 | 0.65 |
| `notnull plain` | single column | 0.65 | 0.00 | 0.00 |
| `isnan plain` | single column | 0.52 | 0.31 | 0.60 |
| `notnan plain` | single column | 1.23 | 0.61 | 0.50 |
| `isinf plain` | single column | 0.90 | 0.31 | 0.34 |
| `notinf plain` | single column | 0.66 | 0.63 | 0.95 |
| `isposinf plain` | single column | 1.31 | 1.37 | 1.05 |
| `isneginf plain` | single column | 1.22 | 1.38 | 1.13 |
| `isfinite plain` | single column | 0.50 | 0.39 | 0.78 |
| `invalid plain` | single column | 1.19 | 1.38 | 1.17 |
| `nnull plain` | single column | 0.33 | 0.06 | 0.18 |
| `nnan plain` | single column | 0.36 | 0.32 | 0.90 |
| `nposinf plain` | single column | 0.68 | 0.32 | 0.47 |
| `nneginf plain` | single column | 0.63 | 0.32 | 0.51 |
| `fillnan plain` | single column | 1.46 | 1.11 | 0.76 |
| `fillinf plain` | single column | 1.52 | 1.09 | 0.72 |
| `fillposinf plain` | single column | 1.72 | 2.37 | 1.38 |
| `fillneginf plain` | single column | 1.75 | 2.32 | 1.33 |
| `fillinvalid plain` | single column | 1.76 | 3.30 | 1.87 |
| `dropnan plain` | single column | 1.76 | 1.57 | 0.89 |
| `dropinf plain` | single column | 2.15 | 1.55 | 0.72 |
| `dropposinf plain` | single column | 2.23 | 2.66 | 1.19 |
| `dropneginf plain` | single column | 2.13 | 2.68 | 1.26 |
| `dropinvalid plain` | single column | 4.05 | 3.58 | 0.89 |
| `ffill plain` | single column | 0.82 | 1.17 | 1.42 |
| `ffill limit` | single column | 0.80 | 1.10 | 1.38 |
| `bfill plain` | single column | 0.75 | 1.10 | 1.45 |
| `bfill limit` | single column | 1.35 | 1.10 | 0.81 |
| `interp plain` | single column | 22.27 | 4.31 | 0.19 |
| `interp limit` | single column | 27.96 | 4.38 | 0.16 |
| `ffill run` | single column | 1.30 | 1.09 | 0.84 |
| `ffill run_limit` | single column | 1.31 | 1.04 | 0.79 |
| `bfill run` | single column | 1.39 | 1.11 | 0.80 |
| `bfill run_limit` | single column | 1.26 | 1.03 | 0.82 |
| `interp run` | single column | 21.58 | 4.58 | 0.21 |
| `interp run_limit` | single column | 34.19 | 3.73 | 0.11 |
| `replace number` | single column | 2.44 | 1.00 | 0.41 |
| `put shelf` | single column | 1.50 | 0.59 | 0.39 |
| `put scalar` | single column | 1.46 | 0.36 | 0.25 |
| `put null` | single column | 1.39 | 0.48 | 0.34 |
| `duplicated first` | single column | 5.85 | 2.71 | 0.46 |
| `duplicated last` | single column | 5.58 | 2.60 | 0.47 |
| `repeated plain` | single column | 5.24 | 2.10 | 0.40 |
| `distinct plain` | single column | 5.22 | 1.48 | 0.28 |
| `freq plain` | single column | 4.81 | 1.88 | 0.39 |
| `take plain` | single column | 0.27 | 0.13 | 0.48 |
| `head plain` | single column | 0.01 | 0.00 | 0.05 |
| `tail plain` | single column | 0.01 | 0.00 | 0.06 |
| `slice plain` | single column | 0.01 | 0.00 | 0.05 |
| `view plain` | single column | 0.01 | 0.00 | 0.04 |
| `top plain` | single column | 8.33 | 5.11 | 0.61 |
| `bottom plain` | single column | 7.64 | 4.92 | 0.64 |
| `isnull plain` | table | 2.14 | 0.67 | 0.31 |
| `notnull plain` | table | 2.06 | 0.01 | 0.01 |
| `isnan plain` | table | 1.50 | 0.61 | 0.41 |
| `notnan plain` | table | 2.54 | 1.27 | 0.50 |
| `isinf plain` | table | 2.13 | 0.63 | 0.30 |
| `notinf plain` | table | 2.05 | 1.30 | 0.63 |
| `isposinf plain` | table | 2.76 | 2.79 | 1.01 |
| `isneginf plain` | table | 2.95 | 2.77 | 0.94 |
| `invalid plain` | table | 3.03 | 2.86 | 0.95 |
| `fillnan plain` | table | 2.36 | 2.15 | 0.91 |
| `fillinf plain` | table | 2.71 | 2.34 | 0.86 |
| `fillposinf plain` | table | 3.70 | 4.75 | 1.28 |
| `fillneginf plain` | table | 3.81 | 4.64 | 1.22 |
| `fillinvalid plain` | table | 3.65 | 5.60 | 1.54 |
| `fillnull features` | table | 2.87 | 1.02 | 0.36 |
| `dropnan any` | table | 4.38 | 2.89 | 0.66 |
| `dropnan all` | table | 4.82 | 2.94 | 0.61 |
| `dropinf any` | table | 4.13 | 2.94 | 0.71 |
| `dropposinf any` | table | 5.50 | 5.07 | 0.92 |
| `dropneginf any` | table | 6.18 | 5.09 | 0.82 |
| `dropinvalid any` | table | 6.30 | 7.46 | 1.18 |
| `dropnull all` | table | 1.98 | 0.82 | 0.41 |
| `dropnull threshold` | table | 54.64 | 2.31 | 0.04 |
| `dropnull subset` | table | 5.52 | 2.34 | 0.42 |
| `ffill plain` | table | 3.88 | 1.46 | 0.38 |
| `ffill limit` | table | 3.86 | 1.50 | 0.39 |
| `bfill plain` | table | 3.85 | 1.48 | 0.39 |
| `bfill limit` | table | 3.81 | 1.51 | 0.40 |
| `interp plain` | table | 24.21 | 7.50 | 0.31 |
| `interp limit` | table | 29.46 | 7.44 | 0.25 |
| `replace number` | table | 2.51 | 0.97 | 0.39 |
| `mask plain` | table | 4.32 | 2.60 | 0.60 |
| `put shelf` | table | 10.53 | 5.90 | 0.56 |
| `put scalar` | table | 3.27 | 5.42 | 1.65 |
| `drop_duplicates first` | table | 4.11 | 3.23 | 0.79 |
| `drop_duplicates last` | table | 4.10 | 3.23 | 0.79 |
| `duplicated first` | table | 5.02 | 2.43 | 0.48 |
| `duplicated last` | table | 4.67 | 2.37 | 0.51 |
| `repeated plain` | table | 5.12 | 2.36 | 0.46 |
| `freq plain` | table | 8.76 | 3.26 | 0.37 |
| `take plain` | table | 0.75 | 0.50 | 0.67 |
| `head plain` | table | 0.02 | 0.00 | 0.11 |
| `tail plain` | table | 0.02 | 0.00 | 0.12 |
| `slice plain` | table | 0.02 | 0.00 | 0.09 |
| `view plain` | table | 0.02 | 0.01 | 0.24 |
| `top plain` | table | 11.63 | 5.17 | 0.44 |
| `bottom plain` | table | 10.86 | 4.97 | 0.46 |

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
| `count plain` | table | 10.48 | 6.13 | 0.58 |
| `ndistinct plain` | table | 104.60 | 103.46 | 0.99 |
| `sum plain` | table | 10.68 | 4.47 | 0.42 |
| `mean plain` | table | 10.01 | 4.52 | 0.45 |
| `median plain` | table | 30.59 | 28.76 | 0.94 |
| `min plain` | table | 11.06 | 4.93 | 0.45 |
| `max plain` | table | 11.12 | 5.36 | 0.48 |
| `std plain` | table | 10.54 | 5.67 | 0.54 |
| `var plain` | table | 10.99 | 5.93 | 0.54 |
| `mode plain` | table | 52.25 | 22.77 | 0.44 |
| `mode_ties plain` | table | 27.02 | 8.64 | 0.32 |
| `sum two_keys` | table | 28.00 | 18.89 | 0.67 |
| `mean sorted` | table | 10.01 | 4.86 | 0.49 |
| `sum keepnull` | table | 15.99 | 8.30 | 0.52 |
| `sum dropnull` | table | 11.20 | 10.02 | 0.89 |
| `agg specs` | table | 13.95 | 5.83 | 0.42 |
| `transform specs` | table | 21.69 | 6.77 | 0.31 |
| `filter groups` | table | 26.26 | 7.29 | 0.28 |
| `count plain` | single column | 8.09 | 6.22 | 0.77 |
| `ndistinct plain` | single column | 56.52 | 92.01 | 1.63 |
| `sum plain` | single column | 8.59 | 3.34 | 0.39 |
| `mean plain` | single column | 8.61 | 3.35 | 0.39 |
| `median plain` | single column | 19.85 | 25.47 | 1.28 |
| `min plain` | single column | 8.68 | 3.69 | 0.43 |
| `max plain` | single column | 8.74 | 3.59 | 0.41 |
| `std plain` | single column | 8.79 | 3.74 | 0.43 |
| `var plain` | single column | 9.09 | 3.85 | 0.42 |
| `mode plain` | single column | 53.27 | 23.02 | 0.43 |
| `agg specs` | single column | 10.63 | 3.86 | 0.36 |
| `transform op` | single column | 10.70 | 4.19 | 0.39 |
| `transform specs` | single column | 21.01 | 5.40 | 0.26 |
| `filter groups` | single column | 13.27 | 6.50 | 0.49 |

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
| `arrange plain` | single column | 94.72 | 25.81 | 0.27 |
| `arrange descending` | single column | 96.53 | 25.88 | 0.27 |
| `arrange ties` | single column | 186.87 | 74.60 | 0.40 |
| `arrange ties_descending` | single column | 195.23 | 60.25 | 0.31 |
| `arrange nulls_last` | single column | 80.90 | 35.02 | 0.43 |
| `arrange nulls_first` | single column | 79.72 | 35.69 | 0.45 |
| `arrange descending_nulls_last` | single column | 82.90 | 38.03 | 0.46 |
| `arrange descending_nulls_first` | single column | 81.48 | 38.39 | 0.47 |
| `arrange text` | single column | 123.71 | 60.09 | 0.49 |
| `arrange text_descending` | single column | 120.96 | 65.55 | 0.54 |
| `order plain` | single column | 102.78 | 31.19 | 0.30 |
| `order ties` | single column | 193.61 | 65.35 | 0.34 |
| `order nulls_first` | single column | 83.17 | 40.55 | 0.49 |
| `order two_keys` | single column | 299.14 | 86.99 | 0.29 |
| `sort plain` | table | 97.41 | 35.15 | 0.36 |
| `sort descending` | table | 98.17 | 33.91 | 0.35 |
| `sort ties` | table | 134.80 | 70.73 | 0.52 |
| `sort ties_descending` | table | 128.83 | 70.64 | 0.55 |
| `sort nulls_last` | table | 81.22 | 43.56 | 0.54 |
| `sort ascending` | table | 100.36 | 33.86 | 0.34 |
| `sort nulls_first` | table | 82.99 | 42.21 | 0.51 |
| `sort descending_nulls_first` | table | 84.28 | 44.80 | 0.53 |
| `sort two_keys` | table | 299.97 | 80.48 | 0.27 |
| `sort two_keys_descending` | table | 297.58 | 85.30 | 0.29 |
| `sort then` | table | 285.93 | 82.49 | 0.29 |
| `sort then_descending` | table | 292.20 | 86.05 | 0.29 |
| `sort head` | table | 94.82 | 17.61 | 0.19 |
| `sort tail` | table | 94.86 | 17.94 | 0.19 |
| `sort two_keys_head` | table | 282.42 | 19.32 | 0.07 |
| `arrange frame` | table | 95.30 | 31.75 | 0.33 |
| `arrange frame_two` | table | 283.74 | 85.85 | 0.30 |
| `arrange frame_specs` | table | 287.57 | 83.28 | 0.29 |
| `arrange frame_nulls_first` | table | 75.64 | 41.63 | 0.55 |
| `sort text` | table | 98.92 | 62.73 | 0.63 |
| `sort text_descending` | table | 97.81 | 73.62 | 0.75 |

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
| `lag one` | single column | 0.76 | 0.32 | 0.42 |
| `lag five` | single column | 0.66 | 0.30 | 0.46 |
| `lead one` | single column | 0.68 | 0.29 | 0.42 |
| `lead five` | single column | 0.71 | 0.30 | 0.42 |
| `diff three` | single column | 0.71 | 0.49 | 0.69 |
| `returns positive` | single column | 4.27 | 1.36 | 0.32 |
| `returns five` | single column | 4.09 | 1.35 | 0.33 |
| `log_returns positive` | single column | 4.30 | 4.21 | 0.98 |
| `rolling sum` | single column | 10.19 | 10.65 | 1.05 |
| `rolling min` | single column | 13.29 | 6.06 | 0.46 |
| `rolling max` | single column | 12.90 | 6.35 | 0.49 |
| `rolling std` | single column | 17.31 | 13.10 | 0.76 |
| `rolling var` | single column | 16.25 | 13.08 | 0.81 |
| `rolling mean_wide` | single column | 10.24 | 10.68 | 1.04 |
| `rolling sum_min_count` | single column | 10.15 | 10.70 | 1.05 |
| `expanding mean` | single column | 7.54 | 6.50 | 0.86 |
| `expanding sum` | single column | 7.50 | 6.48 | 0.86 |
| `expanding max` | single column | 10.97 | 6.13 | 0.56 |
| `ewm std` | single column | 9.15 | 3.23 | 0.35 |
| `ewm var` | single column | 7.95 | 2.98 | 0.37 |
| `ewm not_adjusted` | single column | 6.52 | 5.51 | 0.84 |
| `ewm ignore_nulls` | single column | 6.40 | 2.32 | 0.36 |
| `ewm alpha_large` | single column | 6.35 | 2.37 | 0.37 |
| `lag one` | table | 0.37 | 0.56 | 1.50 |
| `lead five` | table | 0.38 | 0.58 | 1.54 |
| `diff one` | table | 0.96 | 0.80 | 0.83 |
| `returns positive` | table | 9.22 | 2.70 | 0.29 |
| `log_returns positive` | table | 8.77 | 8.37 | 0.95 |
| `rolling mean` | table | 21.96 | 21.48 | 0.98 |
| `rolling sum` | table | 22.00 | 21.49 | 0.98 |
| `rolling min` | table | 28.64 | 12.50 | 0.44 |
| `rolling max` | table | 27.73 | 13.10 | 0.47 |
| `expanding mean` | table | 17.04 | 13.11 | 0.77 |
| `ewm mean` | table | 14.87 | 4.74 | 0.32 |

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
| `pivot_table sum` | table | 8.37 | 13.92 | 1.66 |
| `pivot_table mean` | table | 8.30 | 13.91 | 1.68 |
| `pivot_table count` | table | 7.43 | 14.07 | 1.89 |
| `pivot_table min` | table | 7.90 | 14.07 | 1.78 |
| `pivot_table max` | table | 8.08 | 14.05 | 1.74 |
| `pivot_table two_values` | table | 7.87 | 14.74 | 1.87 |
| `pivot plain` | table | 1.22 | 5.64 | 4.63 |
| `stack plain` | table | 0.72 | 9.78 | 13.60 |
| `lengthen plain` | table | 8.55 | 5.06 | 0.59 |
| `transpose plain` | table | 113.59 | 2.88 | 0.03 |
| `contingency plain` | table | 63.08 | 12.85 | 0.20 |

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
| `unify inner` | table | 6.88 | 7.10 | 1.03 |
| `unify left` | table | 6.24 | 8.55 | 1.37 |
| `unify right` | table | 9.26 | 7.86 | 0.85 |
| `unify outer` | table | 13.09 | 9.10 | 0.70 |
| `unify left_only` | table | 11.33 | 2.95 | 0.26 |
| `unify right_only` | table | 15.86 | 1.48 | 0.09 |
| `unify cross` | table | 4.85 | 2.45 | 0.50 |
| `unify two_keys` | table | 11.47 | 11.70 | 1.02 |
| `unify renamed_keys` | table | 8.11 | 7.57 | 0.93 |
| `unify repeated_keys` | table | 12.93 | 11.62 | 0.90 |
| `extend unite` | table | 1.22 | 0.88 | 0.72 |
| `extend common` | table | 0.42 | 0.18 | 0.43 |
| `extend keep_left` | table | 1.49 | 0.54 | 0.36 |
| `extend keep_right` | table | 1.46 | 0.54 | 0.37 |
| `extend fresh_cases` | table | 0.70 | 1.34 | 1.92 |
| `join plain` | table | 0.98 | 1.24 | 1.27 |
| `combine features` | table | 0.92 | 1.21 | 1.31 |
| `combine update` | table | 1.83 | 1.87 | 1.02 |
| `combine update_fill` | table | 1.94 | 2.35 | 1.21 |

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
| `duplicated first` | single column | 1.00 | 0.99 | 0.99 |
| `duplicated first` | table | 0.99 | 1.01 | 1.01 |
| `duplicated last` | single column | 1.11 | 0.96 | 0.87 |
| `duplicated last` | table | 0.99 | 0.96 | 0.97 |
| `repeated plain` | single column | 1.20 | 0.85 | 0.71 |
| `repeated plain` | table | 1.16 | 0.84 | 0.72 |
| `distinct plain` | single column | 1.50 | 0.98 | 0.65 |
| `distinct plain` | table | 1.29 | 0.96 | 0.75 |
| `distinct keep_null` | single column | 3.41 | 4.92 | 1.44 |
| `isnull plain` | single column | 0.07 | 0.26 | 3.51 |
| `notnull plain` | single column | 0.08 | 0.00 | 0.01 |
| `fillnull plain` | single column | 0.03 | 0.37 | 10.78 |
| `has values` | single column | 2.79 | 1.57 | 0.56 |
| `has values` | table | 2.49 | 1.30 | 0.52 |
| `find targets` | single column | 2.44 | 1.06 | 0.44 |
| `find targets` | table | 2.45 | 0.87 | 0.36 |
| `intersect plain` | single column | 0.81 | 1.35 | 1.67 |
| `intersect plain` | table | 0.76 | 1.20 | 1.57 |
| `diff plain` | single column | 1.07 | 1.49 | 1.40 |
| `diff plain` | table | 1.26 | 1.44 | 1.14 |
| `symdiff plain` | single column | 1.38 | 1.95 | 1.41 |
| `symdiff plain` | table | 1.41 | 1.62 | 1.15 |
| `unite plain` | single column | 0.59 | 1.70 | 2.90 |
| `unite plain` | table | 0.66 | 1.63 | 2.47 |
| `take plain` | single column | 0.02 | 0.01 | 0.65 |
| `take plain` | table | 0.02 | 0.01 | 0.66 |
| `slice position` | single column | 0.05 | 0.00 | 0.01 |
| `slice position` | table | 0.05 | 0.00 | 0.01 |
| `values plain` | single column | 0.15 | 0.00 | 0.00 |
| `values plain` | table | 0.14 | 0.00 | 0.00 |
| `freq plain` | single column | 3.06 | 7.42 | 2.42 |
| `freq plain` | table | 3.21 | 7.35 | 2.29 |
| `sort ascending` | single column | 17.80 | 7.08 | 0.40 |
| `sort descending` | single column | 18.12 | 7.72 | 0.43 |
| `reset plain` | single column | 0.05 | 0.00 | 0.00 |
| `monotonic unsorted` | single column | 0.00 | 0.00 | 0.13 |
| `monotonic sorted` | single column | 0.25 | 0.57 | 2.31 |
| `align plain` | single column | 1.35 | 4.72 | 3.49 |
| `part level` | table | 0.54 | 0.00 | n/a |
| `sort ascending` | table | 21.13 | 8.23 | 0.39 |
| `sort descending` | table | 18.92 | 8.16 | 0.43 |
| `sort two_levels` | table | 5.39 | 8.36 | 1.55 |
| `set shelf` | table | 0.00 | 0.00 | 0.10 |
| `reset plain` | table | 0.40 | 0.08 | 0.20 |
| `align plain` | table | 1.88 | 5.99 | 3.19 |
| `monotonic unsorted` | table | 0.00 | 0.00 | 0.38 |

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
| `select filter` | table | 144.01 | 5.26 | 0.04 |
| `select expression` | table | 315.60 | 44.05 | 0.14 |
| `select order_limit` | table | 153.29 | 12.44 | 0.08 |
| `aggregate whole` | table | 154.63 | 16.31 | 0.11 |
| `aggregate group` | table | 200.52 | 46.80 | 0.23 |
| `aggregate having` | table | 196.80 | 43.73 | 0.22 |
| `select distinct` | table | 182.75 | 34.20 | 0.19 |
| `join second_source` | table | 303.84 | 56.96 | 0.19 |
| `join left` | table | 324.39 | 63.95 | 0.20 |

## Reading and writing CSV, tab-separated text and JSON files

These calls read and write a file of 200,000 rows (an id, a city, an amount with an empty cell in one row of 17, a quantity). The input files are written by pandas,
so each reader reads a file made by the other library; each writer saves the table that was read from the CSV file, and the pandas side reads the saved file
back and compares it with the values that were saved. The pandas time is the time of its own reader or writer on the same data. Excel and Parquet files are not
compared: pandas reads and writes them through the packages `openpyxl` and `pyarrow`, which are not installed on the test machine.

Defect found by this family and fixed: `load_txt` with a tab as its separator (`Config{{"sep", "	"}}`) read the separator as empty text, because the separator text was
trimmed of white space first, and fell back to splitting on runs of white space; an empty cell between two tabs vanished and the cells after it moved one column left
(the amount of the next column landed in the amount column). A single-character separator is now used as written (a test covers it).

By design, `save_json` writes indented records (an option turns the indentation off), so its file is several times larger than the compact file pandas writes, and
it takes longer. `load_txt` still reads through the raw text records that every other reader of that layout shares, which is slower than the direct reader behind `load_csv`.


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
| `load_csv plain` | table | 30.33 | 48.84 | 1.61 |
| `load csv` | table | 30.92 | 48.51 | 1.57 |
| `load_txt tab` | table | 30.29 | 111.80 | 3.69 |
| `load_json records` | table | 189.29 | 151.57 | 0.80 |
| `save_csv plain` | table | 214.71 | 165.72 | 0.77 |
| `save_as csv` | table | 214.79 | 165.42 | 0.77 |
| `save_txt tab` | table | 214.47 | 165.39 | 0.77 |
| `save_json records` | table | 95.47 | 250.21 | 2.62 |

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

Calls still above twice the pandas time (the label calls `align` and `map`, `case_slice` and `contingency` slices excepted from the list above, are explained in the paragraph before): the callbacks `map` and `transform` (each cell builds a one-cell value for the function), `tally` (the groups are counted
through text keys), `update` and `match` (alignment by label for each column), `align` and `conform` of labels, `select` of conditions and `bucketize` (a pass per
bound), and `equals`.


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
| `weigh trailing` | single column | 200000 | 5.7e-14 | 3.0e-16 | agree |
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
| `cast_series text` | single column | 38.45 | 4.94 | 0.13 |
| `cast_note integers` | single column | 25.72 | 3.97 | 0.15 |
| `cast_timeline iso` | single column | 117.16 | 14.52 | 0.12 |
| `cast_duration nanos` | single column | 0.19 | 0.13 | 0.68 |
| `cast_series text` | table | 75.75 | 9.95 | 0.13 |
| `cast_note integers` | table | 47.29 | 7.59 | 0.16 |
| `cast_timeline iso` | table | 233.82 | 29.21 | 0.12 |
| `cast_duration nanos` | table | 0.13 | 0.23 | 1.76 |
| `bucketize bins` | single column | 1.51 | 7.06 | 4.66 |
| `select conditions` | single column | 0.88 | 1.14 | 1.30 |
| `weigh trailing` | single column | 0.58 | 2.71 | 4.66 |
| `window sum` | single column | 1.51 | 1.76 | 1.17 |
| `window mean` | single column | 1.44 | 1.74 | 1.21 |
| `window min` | single column | 2.25 | 2.19 | 0.97 |
| `window max` | single column | 2.29 | 2.17 | 0.95 |
| `append plain` | single column | 0.07 | 0.08 | 1.14 |
| `astype float32` | single column | 0.07 | 0.05 | 0.71 |
| `astype float64` | single column | 0.09 | 0.04 | 0.47 |
| `framerize plain` | single column | 0.04 | 0.08 | 2.00 |
| `has value` | single column | 0.53 | 0.36 | 0.66 |
| `has values` | single column | 0.70 | 2.09 | 3.00 |
| `has text` | single column | 1.98 | 1.60 | 0.81 |
| `length text` | single column | 28.92 | 0.96 | 0.03 |
| `fillnull _zero` | single column | 0.26 | 0.67 | 2.60 |
| `transform column` | single column | 0.06 | 0.04 | 0.74 |
| `map cells` | single column | 2.23 | 45.41 | 20.39 |
| `transform cells` | single column | 2.23 | 37.95 | 17.04 |
| `map cells` | table | 4.92 | 92.65 | 18.82 |
| `aggregate three` | table | 0.41 | 1.03 | 2.51 |
| `align labels` | table | 1.07 | 7.02 | 6.56 |
| `assign column` | table | 0.65 | 0.09 | 0.14 |
| `astype float32` | table | 0.32 | 0.13 | 0.42 |
| `bucketize bins` | table | 3.16 | 14.27 | 4.52 |
| `conform reference` | table | 2.75 | 11.84 | 4.30 |
| `copy plain` | table | 1.08 | 0.00 | 0.00 |
| `drop two` | table | 0.89 | 0.00 | 0.00 |
| `encode onehot` | table | 21.21 | 36.43 | 1.72 |
| `encode ordinal` | table | 3.73 | 7.41 | 1.99 |
| `equals same` | table | 2.66 | 34.83 | 13.10 |
| `equals different` | table | 0.26 | 29.75 | 114.53 |
| `factor city` | table | 3.47 | 7.58 | 2.19 |
| `fillnull _zero` | table | 0.44 | 0.74 | 1.67 |
| `get column` | single column | 0.01 | 0.00 | 0.10 |
| `has number` | table | 8.90 | 1.02 | 0.11 |
| `has text` | table | 2.08 | 1.67 | 0.80 |
| `insert column` | table | 1.90 | 0.05 | 0.03 |
| `put _mask` | table | 0.75 | 1.90 | 2.53 |
| `query expression` | table | 1.16 | 10.34 | 8.88 |
| `rename one` | table | 1.52 | 0.00 | 0.00 |
| `rename _one` | table | 1.61 | 0.00 | 0.00 |
| `reorder names` | table | 1.96 | 0.00 | 0.00 |
| `set column` | table | 1.79 | 0.07 | 0.04 |
| `set _column` | table | 1.25 | 0.13 | 0.10 |
| `transform clip` | table | 3.10 | 0.29 | 0.09 |
| `where mask` | table | 0.76 | 0.39 | 0.52 |
| `zoom block` | table | 1.40 | 1.46 | 1.04 |
| `tally grp` | table | 0.77 | 11.10 | 14.50 |
| `window specs` | table | 1.54 | 2.19 | 1.42 |
| `update other` | table | 5.33 | 76.67 | 14.38 |
| `match unite` | table | 20.57 | 101.74 | 4.95 |
| `select conditions` | table | 1.85 | 14.82 | 8.00 |
| `matrix floats` | table | 0.65 | 0.87 | 1.35 |
| `feataxis_like text` | table | 0.43 | 0.00 | 0.00 |
| `feataxis_prefix text` | table | 3.11 | 0.00 | 0.00 |
| `feataxis_suffix text` | table | 3.79 | 0.00 | 0.00 |
| `feataxis_match text` | table | 0.73 | 0.01 | 0.01 |
| `feataxis_series text` | table | 0.47 | 0.00 | 0.00 |
| `feataxis_note text` | table | 2.77 | 0.00 | 0.00 |
| `feataxis_timeline text` | table | 0.09 | 0.00 | 0.00 |
| `feataxis_duration text` | table | 0.09 | 0.00 | 0.00 |
| `case_at row` | table | 0.18 | 0.23 | 1.32 |
| `case_slice range` | table | 0.15 | 4.32 | 28.37 |
| `case_take rows` | table | 0.36 | 0.55 | 1.53 |
| `case_where mask` | table | 3.57 | 1.70 | 0.48 |
| `case_labels one` | table | 7.86 | 7.35 | 0.93 |
| `case_pick one` | table | 7.87 | 5.97 | 0.76 |
| `contingency_freq plain` | table | 14.63 | 17.51 | 1.20 |
| `contingency_share plain` | table | 14.38 | 17.51 | 1.22 |
| `contingency_to_frame rows` | table | 20.14 | 25.59 | 1.27 |
| `contingency_marginalize one` | table | 14.12 | 25.70 | 1.82 |
| `contingency_slice one` | table | 8.61 | 25.63 | 2.98 |
| `contingency_to_array plain` | single column | 14.34 | 35.26 | 2.46 |
| `label_set text` | single column | 0.04 | 0.00 | 0.01 |
| `label_pos one` | single column | 2.78 | 2.63 | 0.95 |
| `labels_isnull plain` | single column | 4.33 | 0.26 | 0.06 |
| `labels_notnull plain` | single column | 4.06 | 0.00 | 0.00 |
| `labels_fillnull text` | single column | 3.79 | 0.00 | 0.00 |
| `labels_pos one` | single column | 1.84 | 2.64 | 1.43 |
| `labels_codes plain` | table | 7.14 | 9.71 | 1.36 |
| `labels_levels plain` | table | 7.35 | 4.38 | 0.60 |
| `labels_drop level` | table | 11.68 | 5.16 | 0.44 |
| `labels_order levels` | table | 7.67 | 9.08 | 1.18 |
| `labels_swap levels` | table | 7.83 | 9.00 | 1.15 |
| `labels_rename level` | table | 7.52 | 0.00 | 0.00 |
| `label_map tag` | single column | 2.14 | 11.17 | 5.21 |
| `labels_map tag` | table | 0.91 | 11.06 | 12.15 |
| `unstack term` | table | 39.68 | 21.11 | 0.53 |
| `sort_asc plain` | single column | 3.89 | 2.02 | 0.52 |
| `sort_desc plain` | single column | 5.81 | 1.82 | 0.31 |
| `sort_within city` | table | 17.71 | 24.41 | 1.38 |
| `align labels` | single column | 1.90 | 4.08 | 2.15 |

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
each now runs in one pass over the column. The calls that stay above 2 times pandas are the as-of alignments (3 to 6 times: the matching kernel validates that the axes are ordered
and the gather runs per column) and the resampler's `ffill`, `bfill` and `asfreq` (9 to 11 times, which repeat that matching for every column).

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
| `add exact` | single column | 1.41 | 2.38 | 1.69 |
| `add exact` | table | 3.71 | 6.49 | 1.75 |
| `sub exact` | single column | 1.38 | 2.04 | 1.48 |
| `sub exact` | table | 3.65 | 6.38 | 1.75 |
| `mul exact` | single column | 1.41 | 2.03 | 1.44 |
| `mul exact` | table | 3.67 | 6.55 | 1.79 |
| `div exact` | single column | 1.37 | 1.99 | 1.45 |
| `div exact` | table | 3.71 | 6.40 | 1.73 |
| `eq exact` | single column | 1.86 | 1.97 | 1.06 |
| `eq exact` | table | 4.64 | 6.32 | 1.36 |
| `ne exact` | single column | 1.72 | 1.96 | 1.14 |
| `ne exact` | table | 5.27 | 6.49 | 1.23 |
| `lt exact` | single column | 1.78 | 1.98 | 1.11 |
| `lt exact` | table | 4.48 | 6.71 | 1.50 |
| `le exact` | single column | 1.67 | 2.00 | 1.19 |
| `le exact` | table | 4.59 | 6.36 | 1.39 |
| `gt exact` | single column | 1.72 | 1.92 | 1.12 |
| `gt exact` | table | 4.57 | 6.54 | 1.43 |
| `ge exact` | single column | 1.67 | 1.97 | 1.18 |
| `ge exact` | table | 5.11 | 6.55 | 1.28 |
| `add backward` | single column | 0.53 | 1.79 | 3.36 |
| `add backward` | table | 1.12 | 4.07 | 3.64 |
| `align_to exact` | single column | 3.14 | 2.51 | 0.80 |
| `align_to backward` | single column | 0.67 | 2.64 | 3.96 |
| `align_to forward` | single column | 0.68 | 2.47 | 3.66 |
| `align_to nearest` | single column | 4.37 | 2.91 | 0.66 |
| `align_to exact` | table | 3.62 | 5.38 | 1.49 |
| `align_to backward` | table | 0.89 | 5.25 | 5.88 |
| `align_to forward` | table | 0.92 | 5.01 | 5.41 |
| `align_to nearest` | table | 4.66 | 5.62 | 1.21 |
| `fill_gaps forward` | single column | 0.17 | 0.14 | 0.85 |
| `fill_gaps backward` | single column | 0.17 | 0.35 | 2.14 |
| `fill_gaps zero` | single column | 0.23 | 0.92 | 3.92 |
| `fill_gaps constant` | single column | 0.19 | 0.93 | 4.82 |
| `fill_gaps forward` | table | 0.88 | 0.71 | 0.80 |
| `fill_gaps backward` | table | 0.89 | 0.27 | 0.30 |
| `fill_gaps zero` | table | 0.50 | 1.56 | 3.09 |
| `sort ascending` | single column | 14.35 | 7.55 | 0.53 |
| `sort descending` | single column | 14.00 | 8.34 | 0.60 |
| `sort ascending` | table | 14.95 | 7.60 | 0.51 |
| `sort descending` | table | 14.05 | 8.35 | 0.59 |
| `zscore_rolling plain` | single column | 5.36 | 5.12 | 0.96 |
| `zscore_rolling plain` | table | 5.26 | 5.17 | 0.98 |
| `weigh mean` | table | 0.77 | 3.18 | 4.14 |
| `resample sum` | single column | 3.74 | 3.92 | 1.05 |
| `resample mean` | single column | 3.33 | 5.28 | 1.58 |
| `resample count` | single column | 2.59 | 3.17 | 1.22 |
| `resample first` | single column | 2.23 | 4.66 | 2.09 |
| `resample max` | single column | 1.84 | 3.45 | 1.88 |
| `resample sum` | table | 3.56 | 6.41 | 1.80 |
| `resample mean` | table | 3.05 | 9.20 | 3.01 |
| `asfreq last` | table | 2.35 | 10.71 | 4.55 |
| `insert_gaps plain` | table | 1.93 | 9.57 | 4.96 |
| `window mean` | table | 3.05 | 10.59 | 3.48 |
| `window sum` | table | 2.94 | 10.68 | 3.63 |
| `window min` | table | 2.95 | 10.64 | 3.61 |
| `window max` | table | 2.86 | 10.68 | 3.73 |
| `window count` | table | 2.96 | 10.59 | 3.58 |
| `resampler sum` | table | 3.61 | 6.46 | 1.79 |
| `resampler mean` | table | 3.06 | 9.21 | 3.01 |
| `resampler min` | table | 2.63 | 5.67 | 2.15 |
| `resampler max` | table | 2.69 | 5.66 | 2.11 |
| `resampler first` | table | 2.50 | 7.70 | 3.07 |
| `resampler last` | table | 2.14 | 10.58 | 4.94 |
| `resampler count` | table | 2.96 | 5.19 | 1.76 |
| `resampler asfreq` | table | 1.08 | 9.56 | 8.87 |
| `resampler ffill` | table | 0.61 | 6.94 | 11.36 |
| `resampler bfill` | table | 0.61 | 6.85 | 11.31 |
| `resampler nearest` | table | 1.64 | 7.01 | 4.28 |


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
| core | frame | `filter` | 127.1 | 0.49 | 848.00 | 2.39 |
| core | series | `shift` | 15.3 | 0.28 | 13.00 | 0.18 |
| core | frame | `shift` | 16.7 | 0.31 | 36.00 | 0.40 |
| core | series | `quantile` | 20.8 | 0.91 | 190.60 | 6.47 |
| core | frame | `sum` | 12.2 | 0.19 | 31.30 | 0.42 |
| core | frame | `drop_duplicates` | 14.1 | 0.79 | 68.60 | 3.26 |
| reductions | series | `any__mixed` | 814.8 | 0.35 | 2.20 | 0.00 |
| reductions | series | `all__mixed` | 758.6 | 0.32 | 2.20 | 0.00 |
| reductions | series | `any__false` | 141.9 | 1.57 | 2.20 | 0.02 |
| reductions | series | `all__true` | 119.6 | 1.36 | 2.20 | 0.02 |
| reductions | frame | `sum__keepnull` | 29.3 | 0.91 | 17.30 | 0.42 |
| reductions | frame | `mean__keepnull` | 33.3 | 0.91 | 17.30 | 0.41 |
| reductions | series | `percentiles__five` | 18.1 | 1.12 | 175.50 | 9.27 |
| reductions | frame | `percentiles__five` | 17.2 | 1.12 | 349.00 | 20.24 |
| missing | frame | `mask__plain` | 83.1 | 0.60 | 524.90 | 2.60 |
| missing | frame | `put__scalar` | 123.3 | 1.65 | 543.90 | 5.42 |
| missing | frame | `put__shelf` | 41.3 | 0.56 | 544.00 | 5.90 |
| missing | frame | `dropinvalid__any` | 71.2 | 1.18 | 566.40 | 7.46 |
| missing | frame | `slice__plain` | 588.5 | 0.09 | 15.30 | 0.00 |
| missing | series | `nnull__plain` | 10.6 | 0.18 | 5.40 | 0.06 |
| core | series | `diff` | 17.3 | 1.47 | 15.62 | 1.08 |
| reductions | series | `csmax__plain` | 18.7 | 1.71 | 16.21 | 1.38 |
| reductions | series | `csmin__plain` | 18.6 | 1.71 | 15.66 | 1.38 |
| core | series | `nunique` | 7.4 | 0.40 | 26.57 | 1.29 |
| core | series | `max` | 5.4 | 0.65 | 10.26 | 1.07 |
| core | series | `min` | 5.2 | 0.67 | 10.22 | 1.08 |
| core | series | `median` | 4.7 | 0.72 | 30.01 | 4.09 |
| missing | frame | `dropnull__all` | 12.8 | 0.41 | 18.26 | 0.82 |
| missing | series | `distinct__plain` | 5.7 | 0.28 | 30.84 | 1.48 |
| missing | series | `freq__plain` | 6.8 | 0.39 | 31.20 | 1.88 |
| text | series | `lower__plain` | 4.8 | 0.19 | 56.81 | 2.29 |
| text | series | `upper__plain` | 3.4 | 0.13 | 56.93 | 2.26 |
| text | series | `casefold__plain` | 4.8 | 0.21 | 57.49 | 2.65 |
| text | series | `chars__tail` | 4.8 | 0.13 | 87.61 | 2.46 |
| text | series | `chars__window` | 4.5 | 0.13 | 88.73 | 2.57 |
| text | series | `count__literal` | 5.1 | 0.82 | 203.68 | 33.09 |
| text | series | `matches__search` | 5.4 | 0.48 | 190.22 | 17.17 |
| missing | series | `top__plain` | 4.1 | 0.61 | 30.03 | 5.11 |
| missing | series | `bottom__plain` | 4.4 | 0.64 | 29.84 | 4.92 |
| missing | frame | `isnan__plain` | 5.3 | 0.41 | 6.78 | 0.61 |
| reductions | series | `corr__kendall` | 14.2 | 0.66 | 20.64 | 0.68 |
| group | frame | `sum__keepnull` | 7.2 | 0.52 | 103.28 | 8.30 |
| group | series | `transform__op` | 4.2 | 0.39 | 39.63 | 4.19 |
| group | frame | `transform__specs` | 4.0 | 0.31 | 75.44 | 6.77 |
| missing | series | `ffill__plain` | 3.2 | 1.42 | 4.02 | 1.17 |
| missing | series | `bfill__plain` | 4.6 | 1.45 | 3.90 | 1.10 |
| reductions | frame | `all__true` | 7.0 | 0.55 | 8.80 | 0.67 |
| reductions | frame | `any__mixed` | 6.3 | 0.02 | 7.46 | 0.03 |
| reductions | frame | `describe__plain` | 5.2 | 0.29 | 174.91 | 9.79 |
| reductions | series | `describe__plain` | 4.2 | 0.46 | 87.64 | 8.88 |
| elementwise | series | `pow__scalar` | 5.2 | 0.63 | 12.65 | 1.22 |
| elementwise | frame | `pow__scalar` | 6.8 | 0.77 | 22.57 | 2.44 |
| missing | frame | `top__plain` | 5.7 | 0.44 | 65.80 | 5.17 |
| missing | frame | `bottom__plain` | 6.1 | 0.46 | 66.31 | 4.97 |
| core | series | `dropna` | 3.3 | 0.58 | 8.90 | 1.38 |
| core | series | `ewm_mean` | 5.2 | 0.36 | 34.77 | 2.37 |
| core | frame | `corr` | 3.3 | 0.35 | 24.68 | 2.57 |
| core | frame | `merge` | 2.7 | 1.89 | 71.76 | 50.00 |
| calendar | series | `isnat__plain` | 2.5 | 1.22 | 0.66 | 0.59 |
| missing | series | `dropnan__plain` | 2.7 | 0.89 | 7.10 | 1.57 |
| missing | series | `dropinf__plain` | 2.6 | 0.72 | 7.02 | 1.55 |
| missing | series | `dropposinf__plain` | 2.9 | 1.19 | 8.58 | 2.66 |
| missing | series | `dropneginf__plain` | 3.0 | 1.26 | 8.26 | 2.68 |
| missing | frame | `take__plain` | 4.0 | 0.67 | 1.71 | 0.50 |
| reductions | series | `count__values` | 6.1 | 0.17 | 2.40 | 0.06 |
| reductions | frame | `count__cases` | 3.8 | 0.04 | 4.21 | 0.06 |
| reductions | frame | `csmax__cases` | 4.4 | 0.45 | 19.52 | 2.00 |
| reductions | frame | `csmin__cases` | 4.4 | 0.52 | 19.58 | 2.18 |
| reductions | frame | `corr_with__pearson` | 3.2 | 0.12 | 137.68 | 5.00 |
| reductions | frame | `covar__ddof1` | 4.9 | 0.29 | 39.66 | 2.31 |
| reductions | frame | `covar__complete` | 5.9 | 0.52 | 39.62 | 3.45 |
| core | series | `filter` | 1.5 | 0.74 | 2.93 | 1.33 |
| core | series | `rolling_mean` | 2.0 | 1.00 | 21.53 | 10.61 |
| reductions | series | `matmul__plain` | 7.5 | 0.79 | 1.32 | 0.11 |
| reductions | series | `mode__tied` | 3.2 | 1.09 | 13.63 | 4.20 |
| reductions | series | `mode__single` | 1.7 | 0.77 | 8.23 | 3.69 |
| reductions | series | `rank__lowest` | 1.6 | 0.62 | 182.08 | 76.86 |
| reductions | series | `rank__nulls_bottom` | 1.5 | 0.92 | 115.78 | 69.86 |
| reductions | frame | `mode__single` | 1.5 | 0.71 | 17.86 | 8.13 |
| reductions | frame | `rank__lowest` | 2.3 | 1.09 | 318.09 | 149.34 |
| reductions | frame | `rank__dense` | 2.0 | 1.09 | 277.12 | 149.45 |
| missing | series | `nposinf__plain` | 1.7 | 0.47 | 1.75 | 0.32 |
| missing | series | `nneginf__plain` | 1.8 | 0.51 | 1.68 | 0.32 |
| missing | series | `fillinvalid__plain` | 1.9 | 1.87 | 3.76 | 3.30 |
| missing | series | `dropinvalid__plain` | 1.7 | 0.89 | 8.31 | 3.58 |
| missing | frame | `fillposinf__plain` | 1.7 | 1.28 | 4.99 | 4.75 |
| missing | frame | `dropneginf__any` | 1.7 | 0.82 | 8.96 | 5.09 |
| group | series | `transform__specs` | 2.2 | 0.26 | 44.83 | 5.40 |
| text | series | `has__regex` | 2.1 | 0.56 | 98.54 | 29.45 |
| text | series | `extract__plain` | 1.9 | 0.49 | 229.00 | 60.87 |
| reshape | frame | `stack__plain` | 448.1 | 13.60 | 367.45 | 9.78 |
| reshape | frame | `pivot__plain` | 10.0 | 4.63 | 12.93 | 5.64 |
| reshape | frame | `pivot_table__sum` | 2.8 | 1.66 | 20.90 | 13.92 |
| merge | frame | `unify__left` | 3.0 | 1.37 | 19.30 | 8.55 |
| merge | frame | `unify__two_keys` | 4.5 | 1.02 | 48.00 | 11.70 |
| merge | frame | `join__plain` | 13.3 | 1.27 | 7.70 | 1.24 |
| merge | frame | `combine__update` | 27.6 | 1.02 | 31.70 | 1.87 |
| merge | frame | `combine__update_fill` | 21.8 | 1.21 | 32.00 | 2.35 |
| labels | series | `has__values` | 15,496.2 | 0.56 | 40,600.00 | 1.57 |
| labels | frame | `align__plain` | 98.0 | 3.19 | 146.00 | 5.99 |
| window | series | `lag__one` | 0.9 | 0.42 | 0.57 | 0.32 |
| window | series | `lag__five` | 2.2 | 0.46 | 1.45 | 0.30 |
| window | series | `lead__one` | 2.1 | 0.42 | 1.55 | 0.29 |
| window | series | `diff__three` | 1.6 | 0.69 | 1.09 | 0.49 |
| window | frame | `lag__one` | 5.1 | 1.50 | 1.88 | 0.56 |
| window | frame | `lead__five` | 5.1 | 1.54 | 1.90 | 0.58 |
| window | frame | `diff__one` | 1.2 | 0.83 | 1.13 | 0.80 |
| window | series | `lag__one` | 22.5 | 0.42 | 14.81 | 0.32 |
| window | series | `lag__five` | 21.9 | 0.46 | 14.69 | 0.30 |
| window | series | `lead__one` | 22.5 | 0.42 | 14.66 | 0.29 |
| window | series | `lead__five` | 22.5 | 0.42 | 14.65 | 0.30 |
| window | series | `diff__three` | 1.6 | 0.69 | 1.08 | 0.49 |
| window | series | `returns__positive` | 5.1 | 0.32 | 17.25 | 1.36 |
| window | series | `returns__five` | 5.1 | 0.33 | 17.28 | 1.35 |
| window | series | `log_returns__positive` | 5.2 | 0.98 | 19.27 | 4.21 |
| window | series | `rolling__min` | 2.2 | 0.46 | 27.08 | 6.06 |
| window | series | `rolling__max` | 2.4 | 0.49 | 27.03 | 6.35 |
| window | series | `rolling__std` | 2.7 | 0.76 | 43.37 | 13.10 |
| window | series | `rolling__var` | 2.9 | 0.81 | 42.92 | 13.08 |
| window | series | `expanding__max` | 2.5 | 0.56 | 28.01 | 6.13 |
| window | series | `ewm__std` | 4.6 | 0.35 | 42.31 | 3.23 |
| window | series | `ewm__var` | 5.3 | 0.37 | 41.87 | 2.98 |
| window | series | `ewm__not_adjusted` | 1.6 | 0.84 | 10.57 | 5.51 |
| window | frame | `lag__one` | 78.1 | 1.50 | 28.70 | 0.56 |
| window | frame | `lead__five` | 78.3 | 1.54 | 29.11 | 0.58 |
| window | frame | `diff__one` | 1.9 | 0.83 | 1.89 | 0.80 |
| window | frame | `returns__positive` | 3.7 | 0.29 | 34.44 | 2.70 |
| window | frame | `log_returns__positive` | 4.4 | 0.95 | 38.70 | 8.37 |
| window | frame | `rolling__min` | 1.9 | 0.44 | 53.67 | 12.50 |
| window | frame | `rolling__max` | 2.0 | 0.47 | 54.31 | 13.10 |
| ts | series | `fill_gaps__forward` | 267.4 | 0.85 | 72.21 | 0.14 |
| ts | series | `fill_gaps__backward` | 278.1 | 2.14 | 72.30 | 0.35 |
| ts | frame | `fill_gaps__forward` | 158.9 | 0.80 | 149.36 | 0.71 |
| ts | frame | `fill_gaps__backward` | 149.1 | 0.30 | 149.06 | 0.27 |
| ts | series | `zscore_rolling__plain` | 13.1 | 0.96 | 86.41 | 5.12 |
| ts | frame | `zscore_rolling__plain` | 12.1 | 0.98 | 85.45 | 5.17 |
| ts | series | `add__exact` | 8.1 | 1.69 | 12.99 | 2.38 |
| ts | series | `div__exact` | 8.6 | 1.45 | 13.00 | 1.99 |
| access | frame | `query__expression` | 57,820.7 | 8.88 | 81,527.20 | 10.34 |
| access | series | `cast_timeline__iso` | 5.7 | 0.12 | 639.96 | 14.52 |
| access | frame | `cast_timeline__iso` | 5.6 | 0.12 | 1,265.83 | 29.21 |
| access | frame | `equals__same` | 29.0 | 13.10 | 77.39 | 34.83 |
| access | frame | `equals__different` | 211.1 | 114.53 | 59.31 | 29.75 |
| access | frame | `unstack__term` | 9.8 | 0.53 | 411.58 | 21.11 |
| ts | frame | `add__exact` | 9.0 | 1.75 | 38.22 | 6.49 |
| ts | frame | `align_to__exact` | 9.9 | 1.49 | 40.23 | 5.38 |
| ts | frame | `asfreq__last` | 14.8 | 4.55 | 38.06 | 10.71 |
| ts | frame | `insert_gaps__plain` | 15.5 | 4.96 | 31.86 | 9.57 |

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
