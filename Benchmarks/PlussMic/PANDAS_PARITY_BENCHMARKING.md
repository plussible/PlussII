# PlussMic and pandas: accuracy and speed

This report compares PlussMic's `Shelf` (one column of values) and `DataFrame` with the equivalent pandas `Series` and `DataFrame`
calls on the same data. It asks two questions of each call: does it return the same numbers, and how long does it take.

## What was measured

Both libraries read the same 1,000,000 values from binary files written once by a script, so nothing differs in the input.
`a` is a column of doubles in which one value in 31 is missing, `b` is a column of doubles without missing values, and `k` is an
integer key with 1,000 distinct values. The table calls work on the columns together, or on `a` and `b` where the table says so.

Each call ran once to warm up and its result was kept for the comparison. It then ran 5 more times, and the table shows
the median of those times. Only the call itself is timed: turning a result into host numbers for the comparison happens after
the clock stops, and the pandas calls are timed the same way. Everything ran on an exclusive node of the ARC cluster (partition cpu2023), no other job running on it: Intel Xeon Gold 6338 (2 sockets, 32 cores each, 2.00 GHz), 64 cores,
503 GB of memory, Linux x86_64, built with GCC 13.3.0, Python 3.12.9, pandas 2.2.3, numpy 2.2.2.
Nothing else ran on the node, so a time is the time of the call and not of a shared machine. PlussMic spreads a call over the 64 cores where the
call can use them, and most pandas calls run on one core, so the ratios depend on the core count: a node with fewer cores gives larger ratios for the calls
that PlussMic runs side by side. The numbers describe this machine and these inputs, and a different machine will give different times.

The last column of each speed table, "PlussMic divided by pandas", is the PlussMic median time over the pandas median time for the same call. A value
above 1 means PlussMic took longer than pandas (slower), and a value below 1 means it took less time (faster): 2.00 is twice as slow and 0.50 is twice
as fast. The summary groups the calls as faster than pandas (below 1), within twice (1 to 2) and more than twice as slow (above 2). The "Ratio before"
and "Ratio after" columns of the speed-fix table read the same way.

A pair of results counts as agreeing when every value has a relative difference of at most 1e-8 against the pandas value
(the difference divided by the larger of 1 and the pandas value's size), infinite values are infinite with the same sign, and the missing
values sit in the same places. Group and join results are lined up by key before they are compared, because the two libraries may list the keys in a different order.

## Coverage

Table 1 counts the public methods of `Shelf`, `DataFrame` and their accessors that this comparison covers. 584 of the
720 methods are compared and agree, 8 are compared and differ, 4 have a pandas counterpart and are
not compared yet, 19 only return a value the object already holds (a count, a name or a type; listed and not timed, because timing a read of a stored number measures the clock), and 105 have no pandas counterpart (the full list, with the pandas call or the reason for each method, is in
[`PANDAS_PARITY_COVERAGE.md`](PANDAS_PARITY_COVERAGE.md)).

**Table 1. Accuracy: how many methods of each family are compared with pandas**

| Family | Methods | Compared, agree | Compared, differ | Not yet compared | Stored value, not timed | No pandas equivalent |
| --- | --- | --- | --- | --- | --- | --- |
| Shelf | 193 | 139 | 1 | 0 | 6 | 47 |
| DataFrame | 201 | 154 | 0 | 4 | 8 | 35 |
| Shelf text | 24 | 22 | 1 | 0 | 0 | 1 |
| DataFrame text | 24 | 18 | 5 | 0 | 0 | 1 |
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
| **All** | **720** | **584** | **8** | **4** | **19** | **105** |

## Summary

Across 848 calls, 837 agree and 11 do not. The largest relative difference among calls that have values to compare is 5.0e-01 (`span days_reversed`).
PlussMic was faster in 542 calls, up to two times slower in 184, and more than two times slower in 112. The widest gap is
`map cells` on a single column, at 21.6 times the pandas time, so it is the first call to examine.
The slowest ten calls are `map cells` (21.6 times), `transform cells` (21.5 times), `map cells` (19.5 times), `labels_map tag` (12.1 times), `pow shelf` (9.0 times), `all true` (8.4 times), `any false` (8.3 times), `exp plain` (8.1 times), `csmin plain` (7.7 times), `csmax plain` (7.6 times).

## Where the two libraries differ by design

31 calls are counted as agreeing with a stated difference. A comparison, a logical operation or a similar call on a cell that is
missing returns a missing cell in PlussMic, and returns false in pandas (true for not-equal). The comparison pages of the
reference describe this: a missing value is never equal or unequal to anything, including another missing value. For these calls
the cells that are not missing are compared with the 1e-8 rule, and the missing cells of the result must be exactly the missing cells
of the input. The calls are: `eq scalar` (table), `ne scalar` (table), `lt scalar` (table), `le scalar` (table), `gt scalar` (table), `ge scalar` (table), `compare scalar` (table), `lt nonstrict` (table), `gt nonstrict` (table), `lt missing` (single column), `eq missing` (single column), `ne missing` (single column), `land frame` (table), `lor frame` (table), `lxor frame` (table), `rand frame` (table), `ror frame` (table), `rxor frame` (table), `has number` (table), `eq exact` (single column), `eq exact` (table), `ne exact` (single column), `ne exact` (table), `lt exact` (single column), `lt exact` (table), `le exact` (single column), `le exact` (table), `gt exact` (single column), `gt exact` (table), `ge exact` (single column), `ge exact` (table).

Two pandas behaviours are not reproduced by PlussMic and are not counted as differences. `DataFrame.cov(ddof=0)` in pandas uses
`ddof=1` whenever the frame holds a missing value, as its documentation says, while PlussMic's `DataFrame::covar` applies `ddof` always, so
the table covariance with `ddof=0` is compared on two columns without missing values. `DataFrame::matmul` raises an error when the frame holds a
missing value, so that call is compared on the rows that have none.

## Everyday calls



40 of the 40 calls in this family agree. Table 2 gives the accuracy of each call and Table 3 its time.

**Table 2. Accuracy: everyday calls, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `sum` | single column | 1 | 5.2e-07 | 1.1e-14 | agree |
| `mean` | single column | 1 | 5.4e-13 | 1.1e-14 | agree |
| `std` | single column | 1 | 1.6e-13 | 2.1e-15 | agree |
| `var` | single column | 1 | 2.4e-11 | 4.1e-15 | agree |
| `min` | single column | 1 | 0 | 0 | agree |
| `max` | single column | 1 | 0 | 0 | agree |
| `median` | single column | 1 | 0 | 0 | agree |
| `nunique` | single column | 1 | 0 | 0 | agree |
| `corr` | single column | 1 | 2.0e-17 | 2.0e-17 | agree |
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
| `rolling_mean` | single column | 1000000 | 2.8e-13 | 2.3e-13 | agree |
| `ewm_mean` | single column | 1000000 | 1.7e-13 | 1.6e-14 | agree |
| `sum` | table | 1 | 2.2e-08 | 1.4e-15 | agree |
| `mean` | table | 1 | 2.1e-14 | 1.3e-15 | agree |
| `std` | table | 1 | 4.3e-14 | 5.6e-16 | agree |
| `corr` | table | 2 | 2.0e-17 | 2.0e-17 | agree |
| `group_sum` | table | 1000 | 3.6e-11 | 7.9e-16 | agree |
| `group_mean` | table | 1000 | 3.6e-14 | 7.4e-16 | agree |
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
| `sum` | single column | 2.05 | 4.77 | 2.32 |
| `mean` | single column | 2.62 | 4.77 | 1.82 |
| `std` | single column | 7.87 | 6.30 | 0.80 |
| `var` | single column | 6.10 | 6.12 | 1.00 |
| `min` | single column | 2.53 | 1.91 | 0.75 |
| `max` | single column | 2.53 | 3.38 | 1.34 |
| `median` | single column | 10.43 | 7.29 | 0.70 |
| `nunique` | single column | 6.19 | 3.29 | 0.53 |
| `corr` | single column | 16.26 | 4.20 | 0.26 |
| `cumsum` | single column | 5.38 | 3.13 | 0.58 |
| `shift` | single column | 0.65 | 0.71 | 1.09 |
| `diff` | single column | 0.90 | 1.89 | 2.09 |
| `abs` | single column | 0.59 | 0.16 | 0.26 |
| `add` | single column | 1.20 | 0.98 | 0.82 |
| `mul_scalar` | single column | 0.65 | 0.12 | 0.19 |
| `clip` | single column | 5.78 | 1.33 | 0.23 |
| `fillna` | single column | 2.02 | 1.66 | 0.82 |
| `dropna` | single column | 2.96 | 2.90 | 0.98 |
| `filter` | single column | 2.29 | 2.55 | 1.12 |
| `sort` | single column | 45.95 | 55.80 | 1.21 |
| `rank` | single column | 109.80 | 122.96 | 1.12 |
| `quantile` | single column | 11.49 | 11.72 | 1.02 |
| `rolling_mean` | single column | 15.16 | 21.18 | 1.40 |
| `ewm_mean` | single column | 9.70 | 4.93 | 0.51 |
| `sum` | table | 2.97 | 0.62 | 0.21 |
| `mean` | table | 5.84 | 0.62 | 0.11 |
| `std` | table | 14.26 | 2.11 | 0.15 |
| `corr` | table | 16.61 | 4.72 | 0.28 |
| `group_sum` | table | 14.47 | 12.33 | 0.85 |
| `group_mean` | table | 16.25 | 13.77 | 0.85 |
| `group_count` | table | 11.54 | 14.40 | 1.25 |
| `sort` | table | 49.39 | 47.79 | 0.97 |
| `filter` | table | 6.72 | 6.56 | 0.98 |
| `merge` | table | 45.73 | 86.79 | 1.90 |
| `dropna` | table | 12.92 | 6.67 | 0.52 |
| `fillna` | table | 6.18 | 1.81 | 0.29 |
| `cumsum` | table | 14.10 | 6.05 | 0.43 |
| `shift` | table | 1.31 | 1.40 | 1.07 |
| `rank` | table | 254.29 | 251.47 | 0.99 |
| `drop_duplicates` | table | 7.81 | 10.23 | 1.31 |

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
| `pow scalar` | single column | 1000000 | 0 | 0 | agree |
| `pow scalar` | table | 1000000 | 0 | 0 | agree |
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
| `rpow scalar` | single column | 1000000 | 8.9e-16 | 2.2e-16 | agree |
| `rpow scalar` | table | 1000000 | 8.9e-16 | 2.2e-16 | agree |
| `add shelf` | single column | 1000000 | 0 | 0 | agree |
| `sub shelf` | single column | 1000000 | 0 | 0 | agree |
| `mul shelf` | single column | 1000000 | 0 | 0 | agree |
| `div shelf` | single column | 1000000 | 0 | 0 | agree |
| `truediv shelf` | single column | 1000000 | 0 | 0 | agree |
| `floordiv shelf` | single column | 1000000 | 0 | 0 | agree |
| `mod shelf` | single column | 1000000 | 0 | 0 | agree |
| `pow shelf` | single column | 1000000 | 4.5e-13 | 2.2e-16 | agree |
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
| `log plain` | single column | 1000000 | 8.9e-16 | 2.2e-16 | agree |
| `log plain` | table | 1000000 | 8.9e-16 | 2.2e-16 | agree |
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
| `add scalar` | single column | 0.69 | 0.18 | 0.26 |
| `add scalar` | table | 1.68 | 0.31 | 0.19 |
| `sub scalar` | single column | 0.70 | 0.08 | 0.12 |
| `sub scalar` | table | 1.65 | 0.31 | 0.19 |
| `mul scalar` | single column | 0.70 | 0.08 | 0.11 |
| `mul scalar` | table | 1.64 | 0.32 | 0.20 |
| `div scalar` | single column | 0.87 | 0.12 | 0.14 |
| `div scalar` | table | 1.76 | 0.30 | 0.17 |
| `truediv scalar` | single column | 0.86 | 0.13 | 0.15 |
| `truediv scalar` | table | 1.74 | 0.29 | 0.17 |
| `floordiv scalar` | single column | 26.41 | 3.84 | 0.15 |
| `floordiv scalar` | table | 47.30 | 7.96 | 0.17 |
| `mod scalar` | single column | 23.00 | 0.58 | 0.03 |
| `mod scalar` | table | 41.33 | 0.69 | 0.02 |
| `pow scalar` | single column | 0.68 | 0.64 | 0.94 |
| `pow scalar` | table | 1.43 | 1.35 | 0.94 |
| `radd scalar` | single column | 0.69 | 1.16 | 1.69 |
| `radd scalar` | table | 1.42 | 3.00 | 2.11 |
| `rsub scalar` | single column | 0.67 | 1.15 | 1.71 |
| `rsub scalar` | table | 1.43 | 3.00 | 2.09 |
| `rmul scalar` | single column | 0.68 | 1.14 | 1.67 |
| `rmul scalar` | table | 1.44 | 3.02 | 2.10 |
| `rdiv scalar` | single column | 0.87 | 1.90 | 2.19 |
| `rdiv scalar` | table | 1.73 | 3.99 | 2.31 |
| `rtruediv scalar` | single column | 0.87 | 1.87 | 2.15 |
| `rtruediv scalar` | table | 1.74 | 4.00 | 2.30 |
| `rfloordiv scalar` | single column | 15.46 | 4.39 | 0.28 |
| `rfloordiv scalar` | table | 30.99 | 9.27 | 0.30 |
| `rmod scalar` | single column | 6.46 | 1.10 | 0.17 |
| `rmod scalar` | table | 12.78 | 2.21 | 0.17 |
| `rpow scalar` | single column | 8.09 | 56.61 | 7.00 |
| `rpow scalar` | table | 15.73 | 113.65 | 7.22 |
| `add shelf` | single column | 1.25 | 0.98 | 0.79 |
| `sub shelf` | single column | 1.20 | 0.95 | 0.79 |
| `mul shelf` | single column | 1.29 | 0.96 | 0.74 |
| `div shelf` | single column | 1.27 | 1.56 | 1.23 |
| `truediv shelf` | single column | 1.31 | 1.57 | 1.19 |
| `floordiv shelf` | single column | 23.04 | 3.43 | 0.15 |
| `mod shelf` | single column | 19.59 | 0.59 | 0.03 |
| `pow shelf` | single column | 5.99 | 53.69 | 8.97 |
| `add frame` | table | 2.04 | 1.86 | 0.91 |
| `sub frame` | table | 1.93 | 1.75 | 0.91 |
| `mul frame` | table | 2.21 | 1.79 | 0.81 |
| `div frame` | table | 1.99 | 3.28 | 1.65 |
| `eq scalar` | single column | 0.81 | 0.18 | 0.22 |
| `eq scalar` | table | 1.81 | 0.30 | 0.17 |
| `ne scalar` | single column | 0.83 | 0.16 | 0.20 |
| `ne scalar` | table | 1.92 | 0.30 | 0.16 |
| `lt scalar` | single column | 0.81 | 0.16 | 0.19 |
| `lt scalar` | table | 1.82 | 0.31 | 0.17 |
| `le scalar` | single column | 0.82 | 0.14 | 0.18 |
| `le scalar` | table | 1.91 | 0.31 | 0.16 |
| `gt scalar` | single column | 0.77 | 0.16 | 0.21 |
| `gt scalar` | table | 1.89 | 0.30 | 0.16 |
| `ge scalar` | single column | 0.82 | 0.16 | 0.20 |
| `ge scalar` | table | 1.84 | 0.31 | 0.17 |
| `compare scalar` | single column | 0.80 | 0.14 | 0.18 |
| `compare scalar` | table | 1.88 | 0.32 | 0.17 |
| `lt nonstrict` | table | 1.88 | 0.33 | 0.18 |
| `gt nonstrict` | table | 2.02 | 0.32 | 0.16 |
| `lt shelf` | single column | 1.60 | 1.19 | 0.74 |
| `ge shelf` | single column | 1.59 | 1.15 | 0.72 |
| `eq shelf` | single column | 0.85 | 1.00 | 1.17 |
| `ne shelf` | single column | 0.80 | 0.99 | 1.24 |
| `le shelf` | single column | 0.87 | 0.69 | 0.79 |
| `gt shelf` | single column | 0.82 | 0.78 | 0.95 |
| `lt missing` | single column | 0.84 | 0.15 | 0.18 |
| `eq missing` | single column | 0.86 | 1.15 | 1.34 |
| `ne missing` | single column | 0.82 | 1.15 | 1.41 |
| `land shelf` | single column | 0.72 | 0.16 | 0.22 |
| `land frame` | table | 1.58 | 0.47 | 0.29 |
| `lor shelf` | single column | 0.69 | 0.15 | 0.22 |
| `lor frame` | table | 1.42 | 0.45 | 0.32 |
| `lxor shelf` | single column | 0.69 | 0.16 | 0.23 |
| `lxor frame` | table | 1.43 | 0.45 | 0.31 |
| `rand shelf` | single column | 0.69 | 0.16 | 0.23 |
| `rand frame` | table | 1.72 | 0.45 | 0.26 |
| `ror shelf` | single column | 0.69 | 0.15 | 0.21 |
| `ror frame` | table | 1.82 | 0.45 | 0.25 |
| `rxor shelf` | single column | 0.70 | 0.17 | 0.24 |
| `rxor frame` | table | 1.63 | 0.47 | 0.29 |
| `abs plain` | single column | 0.65 | 0.16 | 0.25 |
| `abs plain` | table | 1.28 | 0.33 | 0.26 |
| `exp plain` | single column | 1.30 | 10.44 | 8.05 |
| `exp plain` | table | 3.35 | 21.01 | 6.27 |
| `log plain` | single column | 2.93 | 12.44 | 4.25 |
| `log plain` | table | 6.06 | 24.20 | 3.99 |
| `clip plain` | single column | 5.74 | 1.26 | 0.22 |
| `clip plain` | table | 12.26 | 2.75 | 0.22 |
| `round zero` | single column | 0.64 | 2.72 | 4.25 |
| `round zero` | table | 1.38 | 5.47 | 3.96 |
| `round two` | single column | 1.67 | 3.07 | 1.84 |
| `round two` | table | 3.53 | 6.28 | 1.78 |
| `round negative` | single column | 1.41 | 3.08 | 2.18 |
| `between open` | single column | 1.62 | 0.48 | 0.30 |
| `between closed` | single column | 1.56 | 0.47 | 0.30 |

## Statistics, cumulative statistics, ranking, correlation



88 of the 88 calls in this family agree. Table 6 gives the accuracy of each call and Table 7 its time.

**Table 6. Accuracy: statistics, cumulative statistics, ranking, correlation, PlussMic against pandas**

| Call | Object | Result length | Largest absolute difference | Largest relative difference | Result |
| --- | --- | --- | --- | --- | --- |
| `prod plain` | single column | 1 | 0 | 0 | agree |
| `skew plain` | single column | 1 | 2.1e-14 | 2.1e-14 | agree |
| `kurtosis plain` | single column | 1 | 1.4e-14 | 1.3e-14 | agree |
| `se mean` | single column | 1 | 1.4e-16 | 1.4e-16 | agree |
| `std population` | single column | 1 | 1.4e-13 | 1.9e-15 | agree |
| `var population` | single column | 1 | 2.2e-11 | 3.8e-15 | agree |
| `std ddof2` | single column | 1 | 1.4e-13 | 1.9e-15 | agree |
| `var ddof2` | single column | 1 | 2.3e-11 | 3.9e-15 | agree |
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
| `corr spearman` | single column | 1 | 0 | 0 | agree |
| `corr kendall` | single column | 1 | 1.4e-17 | 1.4e-17 | agree |
| `corr_with pearson` | single column | 1 | 2.0e-17 | 2.0e-17 | agree |
| `covar ddof1` | single column | 1 | 5.5e-14 | 5.5e-14 | agree |
| `covar ddof0` | single column | 1 | 5.5e-14 | 5.5e-14 | agree |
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
| `sum cases` | table | 2 | 2.2e-08 | 1.4e-15 | agree |
| `sum features` | table | 1000000 | 0 | 0 | agree |
| `mean cases` | table | 2 | 2.1e-14 | 1.3e-15 | agree |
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
| `skew cases` | table | 2 | 2.1e-14 | 2.1e-14 | agree |
| `kurtosis cases` | table | 2 | 3.7e-14 | 2.5e-14 | agree |
| `se cases` | table | 2 | 1.9e-16 | 1.9e-16 | agree |
| `se features` | table | 1000000 | 0 | 0 | agree |
| `std ddof0` | table | 2 | 1.8e-13 | 5.2e-15 | agree |
| `var ddof0` | table | 2 | 2.2e-11 | 1.1e-14 | agree |
| `sum keepnull` | table | 2 | 8.4e-09 | 1.4e-15 | agree |
| `mean keepnull` | table | 2 | 8.0e-15 | 1.3e-15 | agree |
| `ndistinct cases` | table | 3 | 0 | 0 | agree |
| `csmax cases` | table | 2 | 0 | 0 | agree |
| `csmin cases` | table | 2 | 0 | 0 | agree |
| `all true` | table | 2 | 0 | 0 | agree |
| `any mixed` | table | 2 | 0 | 0 | agree |
| `corr_with pearson` | table | 2 | 2.2e-17 | 2.2e-17 | agree |
| `covar ddof1` | table | 2 | 7.6e-11 | 4.9e-14 | agree |
| `covar complete` | table | 2 | 6.8e-13 | 6.0e-16 | agree |
| `percentiles five` | table | 5 | 1.4e-14 | 1.3e-16 | agree |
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
| `prod plain` | single column | 2.50 | 1.55 | 0.62 |
| `skew plain` | single column | 6.91 | 7.42 | 1.07 |
| `kurtosis plain` | single column | 6.27 | 6.48 | 1.03 |
| `se mean` | single column | 9.74 | 5.38 | 0.55 |
| `std population` | single column | 6.15 | 6.16 | 1.00 |
| `var population` | single column | 4.59 | 6.14 | 1.34 |
| `std ddof2` | single column | 6.14 | 5.15 | 0.84 |
| `var ddof2` | single column | 4.60 | 5.10 | 1.11 |
| `count values` | single column | 1.00 | 0.58 | 0.58 |
| `count bool` | single column | 0.57 | 0.73 | 1.28 |
| `ndistinct dropnull` | single column | 34.25 | 63.56 | 1.86 |
| `ndistinct keepnull` | single column | 31.31 | 63.62 | 2.03 |
| `csmax plain` | single column | 0.66 | 5.06 | 7.64 |
| `csmin plain` | single column | 0.66 | 5.03 | 7.67 |
| `all mixed` | single column | 0.01 | 0.00 | 0.09 |
| `all true` | single column | 0.03 | 0.29 | 8.39 |
| `any mixed` | single column | 0.01 | 0.00 | 0.08 |
| `any false` | single column | 0.04 | 0.29 | 8.29 |
| `corr spearman` | single column | 300.68 | 201.92 | 0.67 |
| `corr kendall` | single column | 1.20 | 1.49 | 1.25 |
| `corr_with pearson` | single column | 10.27 | 3.25 | 0.32 |
| `covar ddof1` | single column | 10.11 | 3.16 | 0.31 |
| `covar ddof0` | single column | 11.63 | 3.15 | 0.27 |
| `matmul plain` | single column | 0.16 | 0.26 | 1.65 |
| `mode tied` | single column | 13.51 | 10.63 | 0.79 |
| `mode single` | single column | 10.92 | 10.27 | 0.94 |
| `percentiles five` | single column | 12.30 | 15.57 | 1.27 |
| `describe plain` | single column | 27.18 | 17.69 | 0.65 |
| `cumprod plain` | single column | 4.72 | 3.04 | 0.64 |
| `cummax plain` | single column | 6.90 | 4.67 | 0.68 |
| `cummin plain` | single column | 6.89 | 4.56 | 0.66 |
| `cumsum keepnull` | single column | 3.57 | 6.81 | 1.91 |
| `cummax keepnull` | single column | 5.07 | 8.36 | 1.65 |
| `rank lowest` | single column | 53.49 | 149.65 | 2.80 |
| `rank highest` | single column | 53.64 | 149.54 | 2.79 |
| `rank first` | single column | 54.33 | 150.95 | 2.78 |
| `rank dense` | single column | 53.82 | 149.44 | 2.78 |
| `rank descending` | single column | 53.22 | 153.35 | 2.88 |
| `rank percentage` | single column | 56.07 | 149.56 | 2.67 |
| `rank nulls_top` | single column | 103.63 | 126.66 | 1.22 |
| `rank nulls_bottom` | single column | 106.03 | 125.80 | 1.19 |
| `sum cases` | table | 3.13 | 0.62 | 0.20 |
| `sum features` | table | 99.75 | 25.04 | 0.25 |
| `mean cases` | table | 6.09 | 0.63 | 0.10 |
| `mean features` | table | 102.05 | 27.18 | 0.27 |
| `std cases` | table | 14.77 | 2.11 | 0.14 |
| `std features` | table | 152.74 | 34.96 | 0.23 |
| `var cases` | table | 11.39 | 2.11 | 0.19 |
| `var features` | table | 132.55 | 32.77 | 0.25 |
| `min cases` | table | 6.03 | 2.13 | 0.35 |
| `min features` | table | 137.13 | 26.46 | 0.19 |
| `max cases` | table | 5.98 | 2.36 | 0.39 |
| `max features` | table | 137.52 | 26.40 | 0.19 |
| `median cases` | table | 14.41 | 10.43 | 0.72 |
| `median features` | table | 289.37 | 37.83 | 0.13 |
| `count cases` | table | 2.49 | 0.58 | 0.23 |
| `count features` | table | 74.49 | 11.26 | 0.15 |
| `prod cases` | table | 5.67 | 1.58 | 0.28 |
| `prod features` | table | 102.99 | 30.57 | 0.30 |
| `skew cases` | table | 13.88 | 16.04 | 1.16 |
| `kurtosis cases` | table | 13.38 | 14.33 | 1.07 |
| `se cases` | table | 22.77 | 12.00 | 0.53 |
| `se features` | table | 218.07 | 39.80 | 0.18 |
| `std ddof0` | table | 21.84 | 11.77 | 0.54 |
| `var ddof0` | table | 10.89 | 11.68 | 1.07 |
| `sum keepnull` | table | 0.91 | 0.62 | 0.68 |
| `mean keepnull` | table | 0.91 | 0.62 | 0.68 |
| `ndistinct cases` | table | 72.35 | 127.83 | 1.77 |
| `csmax cases` | table | 4.96 | 7.63 | 1.54 |
| `csmin cases` | table | 4.94 | 7.67 | 1.55 |
| `all true` | table | 1.56 | 0.79 | 0.51 |
| `any mixed` | table | 1.48 | 0.10 | 0.07 |
| `corr_with pearson` | table | 93.71 | 8.26 | 0.09 |
| `covar ddof1` | table | 17.55 | 3.46 | 0.20 |
| `covar complete` | table | 9.33 | 8.05 | 0.86 |
| `percentiles five` | table | 28.01 | 33.35 | 1.19 |
| `describe plain` | table | 53.26 | 19.68 | 0.37 |
| `mode single` | table | 23.38 | 26.16 | 1.12 |
| `matmul plain` | table | 17.50 | 35.78 | 2.04 |
| `cumprod plain` | table | 14.50 | 6.42 | 0.44 |
| `cummax plain` | table | 17.41 | 9.46 | 0.54 |
| `cummin plain` | table | 17.35 | 9.34 | 0.54 |
| `cumsum keepnull` | table | 7.15 | 15.41 | 2.16 |
| `rank lowest` | table | 212.84 | 280.41 | 1.32 |
| `rank dense` | table | 215.46 | 278.90 | 1.29 |
| `rank descending` | table | 253.57 | 259.55 | 1.02 |
| `rank percentage` | table | 251.96 | 250.27 | 0.99 |
| `rank nulls_top` | table | 249.28 | 257.03 | 1.03 |

## Text

The text calls run on the first 200,000 rows of a text column built the same way on both sides: three spellings of "item", a number and a
suffix, with spaces around them, and one row in 50 missing. The `normalize` and `encode` calls run on a second column that mixes the composed and
the decomposed spelling of "café". The `indicate` call runs on a third column of two tags from a list of six, separated by a bar.
A text result is compared through a checksum of each string (the crc32 of its bytes plus 2^32 times its length), which both sides compute after
the clock stops, so a result agrees only when every string is the same.
The Linux build used for this run has no Unicode backend, so the ten calls that run on the second column or change the case of a non-ASCII cell (`normalize`
in its four forms, `direct_normalize`, and `lower`, `upper`, `casefold` and `titlecase` of a table) raise `non-ASCII text requires a Unicode backend` and have no
result; the same calls agree with pandas on macOS.

75 of the 85 calls in this family agree. Table 8 gives the accuracy of each call and Table 9 its time.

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
| `normalize nfc` | single column | 200000 | n/a | n/a | no result |
| `normalize nfd` | single column | 200000 | n/a | n/a | no result |
| `normalize nfkc` | single column | 200000 | n/a | n/a | no result |
| `normalize nfkd` | single column | 200000 | n/a | n/a | no result |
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
| `direct_normalize nfd` | single column | 200000 | n/a | n/a | no result |
| `direct_split delimiter` | single column | 200000 | 0 | 0 | agree |
| `direct_partition plain` | single column | 200000 | 0 | 0 | agree |
| `direct_extract plain` | single column | 200000 | 0 | 0 | agree |
| `direct_indicate plain` | single column | 200000 | 0 | 0 | agree |
| `strip plain` | table | 200000 | 0 | 0 | agree |
| `lstrip plain` | table | 200000 | 0 | 0 | agree |
| `rstrip plain` | table | 200000 | 0 | 0 | agree |
| `lower plain` | table | 200000 | n/a | n/a | no result |
| `upper plain` | table | 200000 | n/a | n/a | no result |
| `casefold plain` | table | 200000 | n/a | n/a | no result |
| `titlecase plain` | table | 200000 | n/a | n/a | no result |
| `length plain` | table | 200000 | 0 | 0 | agree |
| `starts plain` | table | 200000 | 0 | 0 | agree |
| `ends plain` | table | 200000 | 0 | 0 | agree |
| `has literal` | table | 200000 | 0 | 0 | agree |
| `count literal` | table | 200000 | 0 | 0 | agree |
| `replace literal` | table | 200000 | 0 | 0 | agree |
| `pad left` | table | 200000 | 0 | 0 | agree |
| `chars window` | table | 200000 | 0 | 0 | agree |
| `normalize nfd` | table | 200000 | n/a | n/a | no result |
| `encode base64` | table | 200000 | 0 | 0 | agree |

**Table 9. Performance: text, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `strip plain` | single column | 27.71 | 2.28 | 0.08 |
| `strip chars` | single column | 31.76 | 8.22 | 0.26 |
| `lstrip plain` | single column | 26.89 | 3.13 | 0.12 |
| `lstrip chars` | single column | 29.51 | 11.23 | 0.38 |
| `rstrip plain` | single column | 26.79 | 2.59 | 0.10 |
| `rstrip chars` | single column | 30.18 | 12.20 | 0.40 |
| `lower plain` | single column | 19.72 | 2.66 | 0.13 |
| `upper plain` | single column | 27.36 | 2.63 | 0.10 |
| `casefold plain` | single column | 19.50 | 4.49 | 0.23 |
| `titlecase plain` | single column | 48.60 | 3.38 | 0.07 |
| `length plain` | single column | 26.64 | 5.09 | 0.19 |
| `starts plain` | single column | 34.33 | 2.99 | 0.09 |
| `ends plain` | single column | 39.55 | 2.94 | 0.07 |
| `has literal` | single column | 24.94 | 2.75 | 0.11 |
| `has ignorecase` | single column | 32.98 | 36.63 | 1.11 |
| `has regex` | single column | 85.59 | 3.53 | 0.04 |
| `count literal` | single column | 60.80 | 5.21 | 0.09 |
| `count regex` | single column | 186.85 | 6.10 | 0.03 |
| `matches search` | single column | 59.60 | 1.65 | 0.03 |
| `matches full` | single column | 67.91 | 1.28 | 0.02 |
| `fullmatch plain` | single column | 94.82 | 3.23 | 0.03 |
| `replace literal` | single column | 29.49 | 12.78 | 0.43 |
| `replace regex` | single column | 222.76 | 5.71 | 0.03 |
| `pad left` | single column | 32.91 | 35.72 | 1.09 |
| `pad right` | single column | 32.53 | 35.83 | 1.10 |
| `pad center` | single column | 34.34 | 37.56 | 1.09 |
| `chars window` | single column | 27.39 | 3.29 | 0.12 |
| `chars tail` | single column | 24.91 | 3.34 | 0.13 |
| `chars step` | single column | 29.96 | 3.47 | 0.12 |
| `normalize nfc` | single column | 54.90 | n/a | n/a |
| `normalize nfd` | single column | 43.46 | n/a | n/a |
| `normalize nfkc` | single column | 55.59 | n/a | n/a |
| `normalize nfkd` | single column | 44.43 | n/a | n/a |
| `encode base64` | single column | 87.56 | 15.65 | 0.18 |
| `split delimiter` | single column | 182.27 | 60.17 | 0.33 |
| `split limit` | single column | 203.61 | 60.83 | 0.30 |
| `split regex` | single column | 331.87 | 224.86 | 0.68 |
| `partition plain` | single column | 263.74 | 26.65 | 0.10 |
| `extract plain` | single column | 200.57 | 12.51 | 0.06 |
| `findall plain` | single column | 210.78 | 18.95 | 0.09 |
| `indicate plain` | single column | 559.41 | 56.35 | 0.10 |
| `split delimiter` | table | 184.33 | 51.76 | 0.28 |
| `split limit` | table | 203.81 | 53.70 | 0.26 |
| `split regex` | table | 336.73 | 233.22 | 0.69 |
| `partition plain` | table | 266.60 | 26.43 | 0.10 |
| `extract plain` | table | 197.20 | 12.71 | 0.06 |
| `findall plain` | table | 206.89 | 19.98 | 0.10 |
| `indicate plain` | table | 556.94 | 54.58 | 0.10 |
| `matches search` | table | 120.22 | 3.19 | 0.03 |
| `fullmatch plain` | table | 158.15 | 4.25 | 0.03 |
| `direct_strip plain` | single column | 24.05 | 2.77 | 0.12 |
| `direct_lstrip plain` | single column | 23.19 | 3.16 | 0.14 |
| `direct_rstrip plain` | single column | 23.01 | 3.14 | 0.14 |
| `direct_lower plain` | single column | 16.06 | 3.10 | 0.19 |
| `direct_upper plain` | single column | 23.66 | 3.09 | 0.13 |
| `direct_casefold plain` | single column | 15.97 | 5.00 | 0.31 |
| `direct_titlecase plain` | single column | 44.35 | 3.91 | 0.09 |
| `direct_starts plain` | single column | 34.07 | 2.85 | 0.08 |
| `direct_ends plain` | single column | 39.67 | 2.57 | 0.06 |
| `direct_matches search` | single column | 59.51 | 1.70 | 0.03 |
| `direct_fullmatch plain` | single column | 94.70 | 3.22 | 0.03 |
| `direct_pad left` | single column | 27.97 | 30.37 | 1.09 |
| `direct_chars window` | single column | 24.55 | 3.32 | 0.14 |
| `direct_normalize nfd` | single column | 43.79 | n/a | n/a |
| `direct_split delimiter` | single column | 186.98 | 51.65 | 0.28 |
| `direct_partition plain` | single column | 254.65 | 26.40 | 0.10 |
| `direct_extract plain` | single column | 195.33 | 12.62 | 0.06 |
| `direct_indicate plain` | single column | 548.10 | 54.50 | 0.10 |
| `strip plain` | table | 52.80 | 5.38 | 0.10 |
| `lstrip plain` | table | 51.66 | 5.81 | 0.11 |
| `rstrip plain` | table | 51.54 | 5.87 | 0.11 |
| `lower plain` | table | 57.59 | n/a | n/a |
| `upper plain` | table | 70.06 | n/a | n/a |
| `casefold plain` | table | 53.92 | n/a | n/a |
| `titlecase plain` | table | 84.80 | n/a | n/a |
| `length plain` | table | 69.63 | 8.84 | 0.13 |
| `starts plain` | table | 72.63 | 5.74 | 0.08 |
| `ends plain` | table | 82.15 | 5.21 | 0.06 |
| `has literal` | table | 55.57 | 6.28 | 0.11 |
| `count literal` | table | 139.95 | 6.28 | 0.04 |
| `replace literal` | table | 64.72 | 20.12 | 0.31 |
| `pad left` | table | 80.61 | 61.37 | 0.76 |
| `chars window` | table | 61.70 | 6.87 | 0.11 |
| `normalize nfd` | table | 77.31 | n/a | n/a |
| `encode base64` | table | 174.52 | 40.87 | 0.23 |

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
| `isnat plain` | single column | 0.45 | 0.42 | 0.93 |
| `valid plain` | single column | 0.51 | 0.25 | 0.49 |
| `year plain` | single column | 10.67 | 0.65 | 0.06 |
| `month plain` | single column | 10.68 | 0.67 | 0.06 |
| `day plain` | single column | 10.63 | 0.70 | 0.07 |
| `hour plain` | single column | 10.68 | 0.75 | 0.07 |
| `minute plain` | single column | 10.66 | 0.73 | 0.07 |
| `second plain` | single column | 10.67 | 0.84 | 0.08 |
| `weekday plain` | single column | 14.71 | 0.88 | 0.06 |
| `yearday plain` | single column | 11.75 | 0.90 | 0.08 |
| `quarter plain` | single column | 11.67 | 0.93 | 0.08 |
| `week plain` | single column | 20.59 | 1.63 | 0.08 |
| `weekend plain` | single column | 16.41 | 0.91 | 0.06 |
| `month_start plain` | single column | 11.16 | 0.81 | 0.07 |
| `month_end plain` | single column | 12.06 | 0.95 | 0.08 |
| `leap plain` | single column | 15.03 | 0.81 | 0.05 |
| `weekday_name plain` | single column | 93.84 | 76.39 | 0.81 |
| `month_name plain` | single column | 83.46 | 69.25 | 0.83 |
| `fmt plain` | single column | 553.27 | 155.05 | 0.28 |
| `iso plain` | single column | 2,220.97 | 378.89 | 0.17 |
| `epoch seconds` | single column | 2.79 | 3.00 | 1.08 |
| `epoch millis` | single column | 2.81 | 3.00 | 1.07 |
| `epoch days` | single column | 3.45 | 3.02 | 0.87 |
| `span days` | single column | 11.19 | 1.15 | 0.10 |
| `span seconds` | single column | 7.03 | 1.17 | 0.17 |
| `floor hour` | single column | 7.01 | 0.62 | 0.09 |
| `ceil hour` | single column | 7.22 | 0.59 | 0.08 |
| `round hour` | single column | 83.10 | 0.77 | 0.01 |
| `floor day` | single column | 6.28 | 0.50 | 0.08 |
| `ceil day` | single column | 6.59 | 0.51 | 0.08 |
| `round day` | single column | 83.37 | 0.75 | 0.01 |
| `date plain` | single column | 8.28 | 0.49 | 0.06 |
| `time plain` | single column | 34.18 | 0.46 | 0.01 |
| `shift days` | single column | 3.69 | 0.82 | 0.22 |
| `shift months` | single column | 26.15 | 1.24 | 0.05 |
| `shift years` | single column | 25.73 | 1.24 | 0.05 |
| `shift hours` | single column | 6.60 | 1.17 | 0.18 |
| `period month` | single column | 45.44 | 0.54 | 0.01 |
| `period year` | single column | 41.17 | 0.52 | 0.01 |
| `tz hour` | single column | 320.46 | 2.02 | 0.01 |
| `tz date` | single column | 3,729.43 | 1.73 | 0.00 |
| `utc hour` | single column | 14.44 | 1.65 | 0.11 |
| `year plain` | table | 21.36 | 1.64 | 0.08 |
| `month plain` | table | 21.35 | 1.64 | 0.08 |
| `weekday plain` | table | 29.49 | 1.92 | 0.07 |
| `floor hour` | table | 13.94 | 1.17 | 0.08 |
| `fmt plain` | table | 546.20 | 185.66 | 0.34 |
| `shift days` | table | 8.03 | 1.72 | 0.21 |
| `epoch seconds` | table | 5.60 | 6.06 | 1.08 |
| `localize new_york` | single column | 3,445.13 | 3.08 | 0.00 |
| `span days_reversed` | single column | 11.77 | 1.41 | 0.12 |
| `localize new_york` | table | 6,945.03 | 6.14 | 0.00 |
| `isnat plain` | table | 0.90 | 0.73 | 0.81 |
| `valid plain` | table | 1.02 | 0.50 | 0.49 |
| `day plain` | table | 21.30 | 1.58 | 0.07 |
| `hour plain` | table | 21.38 | 1.80 | 0.08 |
| `minute plain` | table | 21.36 | 1.68 | 0.08 |
| `second plain` | table | 21.37 | 1.86 | 0.09 |
| `yearday plain` | table | 23.53 | 1.93 | 0.08 |
| `quarter plain` | table | 23.34 | 2.12 | 0.09 |
| `week plain` | table | 41.04 | 3.31 | 0.08 |
| `weekend plain` | table | 33.24 | 1.96 | 0.06 |
| `month_start plain` | table | 22.75 | 1.66 | 0.07 |
| `month_end plain` | table | 24.63 | 1.96 | 0.08 |
| `leap plain` | table | 30.58 | 1.68 | 0.05 |
| `weekday_name plain` | table | 196.18 | 153.67 | 0.78 |
| `month_name plain` | table | 171.05 | 146.31 | 0.86 |
| `iso plain` | table | 4,413.67 | 753.18 | 0.17 |
| `span days` | table | 20.38 | 1.79 | 0.09 |
| `ceil hour` | table | 13.63 | 1.24 | 0.09 |
| `round hour` | table | 166.08 | 1.48 | 0.01 |
| `date plain` | table | 17.28 | 1.00 | 0.06 |
| `time plain` | table | 68.38 | 0.93 | 0.01 |
| `period month` | table | 90.70 | 1.09 | 0.01 |
| `tz hour` | table | 640.44 | 3.99 | 0.01 |
| `utc hour` | table | 26.41 | 3.21 | 0.12 |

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
| `interp run` | single column | 1000000 | 2.8e-14 | 8.4e-15 | agree |
| `interp run_limit` | single column | 1000000 | 1.4e-14 | 3.6e-15 | agree |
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
| `isnull plain` | single column | 0.73 | 0.18 | 0.25 |
| `notnull plain` | single column | 0.85 | 0.00 | 0.00 |
| `isnan plain` | single column | 0.83 | 0.17 | 0.20 |
| `notnan plain` | single column | 0.87 | 0.35 | 0.40 |
| `isinf plain` | single column | 0.81 | 0.18 | 0.23 |
| `notinf plain` | single column | 0.87 | 0.36 | 0.42 |
| `isposinf plain` | single column | 1.72 | 1.49 | 0.86 |
| `isneginf plain` | single column | 1.59 | 1.48 | 0.93 |
| `isfinite plain` | single column | 0.77 | 0.26 | 0.34 |
| `invalid plain` | single column | 1.56 | 0.88 | 0.56 |
| `nnull plain` | single column | 0.92 | 0.58 | 0.62 |
| `nnan plain` | single column | 0.94 | 0.78 | 0.82 |
| `nposinf plain` | single column | 1.77 | 1.02 | 0.57 |
| `nneginf plain` | single column | 1.67 | 1.04 | 0.62 |
| `fillnan plain` | single column | 2.29 | 1.40 | 0.61 |
| `fillinf plain` | single column | 2.51 | 1.58 | 0.63 |
| `fillposinf plain` | single column | 3.31 | 2.73 | 0.82 |
| `fillneginf plain` | single column | 3.12 | 2.68 | 0.86 |
| `fillinvalid plain` | single column | 3.83 | 4.59 | 1.20 |
| `dropnan plain` | single column | 2.92 | 2.99 | 1.02 |
| `dropinf plain` | single column | 3.20 | 3.18 | 0.99 |
| `dropposinf plain` | single column | 3.82 | 4.19 | 1.10 |
| `dropneginf plain` | single column | 3.61 | 4.12 | 1.14 |
| `dropinvalid plain` | single column | 5.98 | 4.88 | 0.82 |
| `ffill plain` | single column | 2.01 | 2.30 | 1.14 |
| `ffill limit` | single column | 2.01 | 2.29 | 1.14 |
| `bfill plain` | single column | 2.01 | 2.28 | 1.13 |
| `bfill limit` | single column | 2.01 | 2.28 | 1.13 |
| `interp plain` | single column | 36.17 | 17.57 | 0.49 |
| `interp limit` | single column | 49.55 | 17.40 | 0.35 |
| `ffill run` | single column | 2.01 | 2.47 | 1.23 |
| `ffill run_limit` | single column | 2.03 | 2.34 | 1.15 |
| `bfill run` | single column | 2.02 | 2.47 | 1.23 |
| `bfill run_limit` | single column | 2.01 | 2.33 | 1.15 |
| `interp run` | single column | 35.58 | 17.07 | 0.48 |
| `interp run_limit` | single column | 60.35 | 20.69 | 0.34 |
| `replace number` | single column | 2.72 | 1.49 | 0.55 |
| `put shelf` | single column | 2.00 | 0.99 | 0.49 |
| `put scalar` | single column | 1.99 | 1.03 | 0.52 |
| `put null` | single column | 1.95 | 0.95 | 0.49 |
| `duplicated first` | single column | 12.09 | 9.76 | 0.81 |
| `duplicated last` | single column | 11.98 | 9.69 | 0.81 |
| `repeated plain` | single column | 13.09 | 9.07 | 0.69 |
| `distinct plain` | single column | 11.88 | 4.57 | 0.38 |
| `freq plain` | single column | 11.02 | 5.46 | 0.50 |
| `take plain` | single column | 0.63 | 0.34 | 0.54 |
| `head plain` | single column | 0.03 | 0.00 | 0.04 |
| `tail plain` | single column | 0.02 | 0.00 | 0.05 |
| `slice plain` | single column | 0.03 | 0.00 | 0.04 |
| `view plain` | single column | 0.02 | 0.00 | 0.04 |
| `top plain` | single column | 13.07 | 6.56 | 0.50 |
| `bottom plain` | single column | 10.84 | 8.05 | 0.74 |
| `isnull plain` | table | 1.91 | 0.42 | 0.22 |
| `notnull plain` | table | 2.06 | 0.02 | 0.01 |
| `isnan plain` | table | 1.70 | 0.34 | 0.20 |
| `notnan plain` | table | 2.24 | 0.70 | 0.31 |
| `isinf plain` | table | 1.74 | 0.36 | 0.21 |
| `notinf plain` | table | 2.17 | 0.74 | 0.34 |
| `isposinf plain` | table | 3.57 | 2.99 | 0.84 |
| `isneginf plain` | table | 3.34 | 2.96 | 0.88 |
| `invalid plain` | table | 3.07 | 1.73 | 0.56 |
| `fillnan plain` | table | 4.90 | 2.88 | 0.59 |
| `fillinf plain` | table | 5.30 | 3.38 | 0.64 |
| `fillposinf plain` | table | 6.25 | 6.12 | 0.98 |
| `fillneginf plain` | table | 6.27 | 6.06 | 0.97 |
| `fillinvalid plain` | table | 7.12 | 8.54 | 1.20 |
| `fillnull features` | table | 4.33 | 1.39 | 0.32 |
| `dropnan any` | table | 7.31 | 6.08 | 0.83 |
| `dropnan all` | table | 7.82 | 6.45 | 0.83 |
| `dropinf any` | table | 7.53 | 6.57 | 0.87 |
| `dropposinf any` | table | 9.09 | 9.40 | 1.03 |
| `dropneginf any` | table | 9.42 | 9.27 | 0.98 |
| `dropinvalid any` | table | 8.79 | 14.13 | 1.61 |
| `dropnull all` | table | 2.51 | 2.75 | 1.10 |
| `dropnull threshold` | table | 82.33 | 7.11 | 0.09 |
| `dropnull subset` | table | 8.73 | 7.20 | 0.83 |
| `ffill plain` | table | 8.10 | 3.16 | 0.39 |
| `ffill limit` | table | 8.08 | 3.15 | 0.39 |
| `bfill plain` | table | 8.13 | 3.20 | 0.39 |
| `bfill limit` | table | 8.14 | 3.14 | 0.39 |
| `interp plain` | table | 39.28 | 22.14 | 0.56 |
| `interp limit` | table | 52.03 | 22.15 | 0.43 |
| `replace number` | table | 2.61 | 1.31 | 0.50 |
| `mask plain` | table | 5.10 | 4.95 | 0.97 |
| `put shelf` | table | 15.88 | 13.70 | 0.86 |
| `put scalar` | table | 5.11 | 12.95 | 2.53 |
| `drop_duplicates first` | table | 7.72 | 10.28 | 1.33 |
| `drop_duplicates last` | table | 7.64 | 10.08 | 1.32 |
| `duplicated first` | table | 7.67 | 8.27 | 1.08 |
| `duplicated last` | table | 8.08 | 8.30 | 1.03 |
| `repeated plain` | table | 8.26 | 8.35 | 1.01 |
| `freq plain` | table | 13.63 | 14.47 | 1.06 |
| `take plain` | table | 1.02 | 1.17 | 1.14 |
| `head plain` | table | 0.06 | 0.01 | 0.11 |
| `tail plain` | table | 0.06 | 0.01 | 0.11 |
| `slice plain` | table | 0.06 | 0.11 | 1.79 |
| `view plain` | table | 0.06 | 0.01 | 0.23 |
| `top plain` | table | 22.18 | 6.57 | 0.30 |
| `bottom plain` | table | 13.32 | 8.08 | 0.61 |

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
| `sum plain` | table | 1000 | 3.6e-11 | 7.9e-16 | agree |
| `mean plain` | table | 1000 | 3.6e-14 | 7.4e-16 | agree |
| `median plain` | table | 1000 | 0 | 0 | agree |
| `min plain` | table | 1000 | 0 | 0 | agree |
| `max plain` | table | 1000 | 0 | 0 | agree |
| `std plain` | table | 1000 | 1.1e-13 | 1.8e-15 | agree |
| `var plain` | table | 1000 | 1.7e-11 | 3.4e-15 | agree |
| `mode plain` | table | 1000 | 0 | 0 | agree |
| `mode_ties plain` | table | 2000 | 0 | 0 | agree |
| `sum two_keys` | table | 3000 | 9.1e-12 | 6.9e-16 | agree |
| `mean sorted` | table | 1000 | 3.6e-14 | 7.4e-16 | agree |
| `sum keepnull` | table | 1001 | 3.6e-11 | 7.9e-16 | agree |
| `sum dropnull` | table | 1000 | 3.6e-11 | 7.9e-16 | agree |
| `agg specs` | table | 1000 | 3.6e-11 | 7.9e-16 | agree |
| `transform specs` | table | 1000000 | 3.6e-14 | 7.4e-16 | agree |
| `filter groups` | table | 666000 | 0 | 0 | agree |
| `count plain` | single column | 1000 | 0 | 0 | agree |
| `ndistinct plain` | single column | 1000 | 0 | 0 | agree |
| `sum plain` | single column | 1000 | 3.6e-11 | 7.9e-16 | agree |
| `mean plain` | single column | 1000 | 3.6e-14 | 7.4e-16 | agree |
| `median plain` | single column | 1000 | 0 | 0 | agree |
| `min plain` | single column | 1000 | 0 | 0 | agree |
| `max plain` | single column | 1000 | 0 | 0 | agree |
| `std plain` | single column | 1000 | 1.1e-13 | 1.5e-15 | agree |
| `var plain` | single column | 1000 | 1.7e-11 | 3.0e-15 | agree |
| `mode plain` | single column | 1000 | 0 | 0 | agree |
| `agg specs` | single column | 1000 | 4.5e-12 | 7.6e-16 | agree |
| `transform op` | single column | 1000000 | 4.4e-15 | 7.4e-16 | agree |
| `transform specs` | single column | 1000000 | 4.5e-12 | 7.6e-16 | agree |
| `filter groups` | single column | 666000 | 0 | 0 | agree |

**Table 15. Performance: group-by, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `count plain` | table | 12.04 | 12.74 | 1.06 |
| `ndistinct plain` | table | 153.89 | 191.16 | 1.24 |
| `sum plain` | table | 14.74 | 11.92 | 0.81 |
| `mean plain` | table | 16.64 | 11.91 | 0.72 |
| `median plain` | table | 46.55 | 63.06 | 1.35 |
| `min plain` | table | 12.91 | 12.93 | 1.00 |
| `max plain` | table | 12.43 | 13.11 | 1.05 |
| `std plain` | table | 17.11 | 15.46 | 0.90 |
| `var plain` | table | 17.00 | 16.43 | 0.97 |
| `mode plain` | table | 118.57 | 44.80 | 0.38 |
| `mode_ties plain` | table | 33.59 | 31.13 | 0.93 |
| `sum two_keys` | table | 37.47 | 60.30 | 1.61 |
| `mean sorted` | table | 16.62 | 14.21 | 0.85 |
| `sum keepnull` | table | 24.48 | 22.16 | 0.91 |
| `sum dropnull` | table | 18.77 | 25.21 | 1.34 |
| `agg specs` | table | 22.56 | 15.14 | 0.67 |
| `transform specs` | table | 27.87 | 18.69 | 0.67 |
| `filter groups` | table | 27.56 | 22.90 | 0.83 |
| `count plain` | single column | 9.71 | 14.74 | 1.52 |
| `ndistinct plain` | single column | 85.25 | 159.14 | 1.87 |
| `sum plain` | single column | 12.03 | 11.22 | 0.93 |
| `mean plain` | single column | 13.62 | 11.21 | 0.82 |
| `median plain` | single column | 30.41 | 52.61 | 1.73 |
| `min plain` | single column | 10.97 | 11.50 | 1.05 |
| `max plain` | single column | 10.80 | 11.39 | 1.05 |
| `std plain` | single column | 13.58 | 11.92 | 0.88 |
| `var plain` | single column | 13.59 | 11.93 | 0.88 |
| `mode plain` | single column | 116.41 | 45.33 | 0.39 |
| `agg specs` | single column | 17.18 | 11.97 | 0.70 |
| `transform op` | single column | 13.77 | 13.24 | 0.96 |
| `transform specs` | single column | 31.53 | 16.43 | 0.52 |
| `filter groups` | single column | 18.92 | 20.26 | 1.07 |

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
| `arrange plain` | single column | 126.04 | 30.49 | 0.24 |
| `arrange descending` | single column | 127.74 | 31.02 | 0.24 |
| `arrange ties` | single column | 53.11 | 11.82 | 0.22 |
| `arrange ties_descending` | single column | 55.29 | 11.22 | 0.20 |
| `arrange nulls_last` | single column | 98.13 | 53.46 | 0.54 |
| `arrange nulls_first` | single column | 96.84 | 55.16 | 0.57 |
| `arrange descending_nulls_last` | single column | 98.70 | 53.94 | 0.55 |
| `arrange descending_nulls_first` | single column | 98.22 | 54.81 | 0.56 |
| `arrange text` | single column | 116.39 | 48.34 | 0.42 |
| `arrange text_descending` | single column | 118.05 | 48.21 | 0.41 |
| `order plain` | single column | 127.52 | 44.14 | 0.35 |
| `order ties` | single column | 62.81 | 26.87 | 0.43 |
| `order nulls_first` | single column | 109.80 | 68.31 | 0.62 |
| `order two_keys` | single column | 272.59 | 66.15 | 0.24 |
| `sort plain` | table | 128.83 | 53.68 | 0.42 |
| `sort descending` | table | 129.19 | 53.84 | 0.42 |
| `sort ties` | table | 62.31 | 37.15 | 0.60 |
| `sort ties_descending` | table | 63.51 | 36.62 | 0.58 |
| `sort nulls_last` | table | 103.99 | 78.53 | 0.76 |
| `sort ascending` | table | 127.00 | 53.07 | 0.42 |
| `sort nulls_first` | table | 103.90 | 79.18 | 0.76 |
| `sort descending_nulls_first` | table | 105.07 | 78.46 | 0.75 |
| `sort two_keys` | table | 274.29 | 75.57 | 0.28 |
| `sort two_keys_descending` | table | 272.75 | 74.63 | 0.27 |
| `sort then` | table | 274.95 | 74.60 | 0.27 |
| `sort then_descending` | table | 272.02 | 74.43 | 0.27 |
| `sort head` | table | 126.68 | 76.68 | 0.61 |
| `sort tail` | table | 127.27 | 76.56 | 0.60 |
| `sort two_keys_head` | table | 265.46 | 79.98 | 0.30 |
| `arrange frame` | table | 128.54 | 48.24 | 0.38 |
| `arrange frame_two` | table | 272.55 | 71.14 | 0.26 |
| `arrange frame_specs` | table | 273.85 | 71.98 | 0.26 |
| `arrange frame_nulls_first` | table | 98.88 | 71.27 | 0.72 |
| `sort text` | table | 117.77 | 59.69 | 0.51 |
| `sort text_descending` | table | 119.95 | 59.65 | 0.50 |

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
| `rolling sum` | single column | 1000000 | 2.5e-12 | 2.1e-12 | agree |
| `rolling min` | single column | 1000000 | 0 | 0 | agree |
| `rolling max` | single column | 1000000 | 0 | 0 | agree |
| `rolling std` | single column | 1000000 | 6.6e-10 | 2.5e-10 | agree |
| `rolling var` | single column | 1000000 | 3.6e-09 | 5.0e-10 | agree |
| `rolling mean_wide` | single column | 1000000 | 5.7e-14 | 5.9e-15 | agree |
| `rolling sum_min_count` | single column | 1000000 | 2.5e-12 | 2.1e-12 | agree |
| `expanding mean` | single column | 1000000 | 0 | 0 | agree |
| `expanding sum` | single column | 1000000 | 0 | 0 | agree |
| `expanding max` | single column | 1000000 | 0 | 0 | agree |
| `ewm std` | single column | 1000000 | 7.1e-13 | 5.8e-13 | agree |
| `ewm var` | single column | 1000000 | 4.8e-12 | 8.2e-13 | agree |
| `ewm not_adjusted` | single column | 1000000 | 0 | 0 | agree |
| `ewm ignore_nulls` | single column | 1000000 | 2.3e-13 | 3.6e-14 | agree |
| `ewm alpha_large` | single column | 1000000 | 5.7e-14 | 1.3e-14 | agree |
| `lag one` | table | 1000000 | 0 | 0 | agree |
| `lead five` | table | 1000000 | 0 | 0 | agree |
| `diff one` | table | 1000000 | 0 | 0 | agree |
| `returns positive` | table | 1000000 | 0 | 0 | agree |
| `log_returns positive` | table | 1000000 | 9.9e-16 | 9.9e-16 | agree |
| `rolling mean` | table | 1000000 | 2.8e-13 | 2.3e-13 | agree |
| `rolling sum` | table | 1000000 | 2.5e-12 | 2.1e-12 | agree |
| `rolling min` | table | 1000000 | 0 | 0 | agree |
| `rolling max` | table | 1000000 | 0 | 0 | agree |
| `expanding mean` | table | 1000000 | 0 | 0 | agree |
| `ewm mean` | table | 1000000 | 1.7e-13 | 1.6e-14 | agree |

**Table 19. Performance: time series: shifts, returns, rolling, expanding and exponential windows, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `lag one` | single column | 0.70 | 1.49 | 2.11 |
| `lag five` | single column | 0.69 | 1.46 | 2.11 |
| `lead one` | single column | 0.71 | 1.45 | 2.04 |
| `lead five` | single column | 0.68 | 1.45 | 2.12 |
| `diff three` | single column | 0.92 | 1.88 | 2.03 |
| `returns positive` | single column | 5.97 | 2.72 | 0.46 |
| `returns five` | single column | 6.26 | 2.72 | 0.43 |
| `log_returns positive` | single column | 2.45 | 15.30 | 6.25 |
| `rolling sum` | single column | 14.85 | 21.17 | 1.43 |
| `rolling min` | single column | 17.40 | 14.10 | 0.81 |
| `rolling max` | single column | 16.15 | 14.51 | 0.90 |
| `rolling std` | single column | 25.70 | 28.21 | 1.10 |
| `rolling var` | single column | 24.04 | 25.34 | 1.05 |
| `rolling mean_wide` | single column | 15.28 | 21.09 | 1.38 |
| `rolling sum_min_count` | single column | 14.68 | 20.99 | 1.43 |
| `expanding mean` | single column | 12.23 | 14.92 | 1.22 |
| `expanding sum` | single column | 12.13 | 14.63 | 1.21 |
| `expanding max` | single column | 13.88 | 14.23 | 1.03 |
| `ewm std` | single column | 15.33 | 8.66 | 0.56 |
| `ewm var` | single column | 13.48 | 6.32 | 0.47 |
| `ewm not_adjusted` | single column | 9.70 | 9.99 | 1.03 |
| `ewm ignore_nulls` | single column | 9.77 | 4.80 | 0.49 |
| `ewm alpha_large` | single column | 9.85 | 4.86 | 0.49 |
| `lag one` | table | 1.42 | 2.95 | 2.08 |
| `lead five` | table | 1.49 | 3.04 | 2.04 |
| `diff one` | table | 2.22 | 3.76 | 1.69 |
| `returns positive` | table | 17.69 | 5.56 | 0.31 |
| `log_returns positive` | table | 5.21 | 30.69 | 5.89 |
| `rolling mean` | table | 34.22 | 43.48 | 1.27 |
| `rolling sum` | table | 32.50 | 42.56 | 1.31 |
| `rolling min` | table | 35.53 | 28.68 | 0.81 |
| `rolling max` | table | 34.69 | 28.94 | 0.83 |
| `expanding mean` | table | 27.12 | 30.13 | 1.11 |
| `ewm mean` | table | 22.16 | 9.87 | 0.45 |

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
| `pivot_table sum` | table | 13.07 | 46.30 | 3.54 |
| `pivot_table mean` | table | 13.04 | 46.26 | 3.55 |
| `pivot_table count` | table | 12.13 | 46.24 | 3.81 |
| `pivot_table min` | table | 12.67 | 46.55 | 3.67 |
| `pivot_table max` | table | 12.68 | 46.63 | 3.68 |
| `pivot_table two_values` | table | 13.88 | 47.16 | 3.40 |
| `pivot plain` | table | 2.36 | 11.50 | 4.87 |
| `stack plain` | table | 0.84 | 6.28 | 7.47 |
| `lengthen plain` | table | 11.58 | 6.48 | 0.56 |
| `transpose plain` | table | 253.69 | 7.42 | 0.03 |
| `contingency plain` | table | 111.31 | 46.98 | 0.42 |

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
| `unify inner` | table | 9.90 | 19.89 | 2.01 |
| `unify left` | table | 9.58 | 25.06 | 2.62 |
| `unify right` | table | 13.97 | 20.80 | 1.49 |
| `unify outer` | table | 18.03 | 27.43 | 1.52 |
| `unify left_only` | table | 17.49 | 8.86 | 0.51 |
| `unify right_only` | table | 31.58 | 4.74 | 0.15 |
| `unify cross` | table | 5.96 | 7.53 | 1.26 |
| `unify two_keys` | table | 16.99 | 35.01 | 2.06 |
| `unify renamed_keys` | table | 10.84 | 22.70 | 2.09 |
| `unify repeated_keys` | table | 15.47 | 32.51 | 2.10 |
| `extend unite` | table | 1.49 | 2.16 | 1.45 |
| `extend common` | table | 0.80 | 0.58 | 0.72 |
| `extend keep_left` | table | 3.01 | 1.35 | 0.45 |
| `extend keep_right` | table | 3.04 | 1.35 | 0.44 |
| `extend fresh_cases` | table | 1.49 | 3.00 | 2.01 |
| `join plain` | table | 1.23 | 2.68 | 2.18 |
| `combine features` | table | 1.23 | 2.68 | 2.18 |
| `combine update` | table | 1.96 | 3.72 | 1.90 |
| `combine update_fill` | table | 1.96 | 5.14 | 2.63 |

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
| `duplicated first` | single column | 1.66 | 2.59 | 1.56 |
| `duplicated first` | table | 1.66 | 2.66 | 1.61 |
| `duplicated last` | single column | 1.64 | 2.57 | 1.56 |
| `duplicated last` | table | 1.65 | 2.68 | 1.63 |
| `repeated plain` | single column | 2.42 | 2.49 | 1.03 |
| `repeated plain` | table | 2.33 | 2.60 | 1.12 |
| `distinct plain` | single column | 2.19 | 2.03 | 0.92 |
| `distinct plain` | table | 2.18 | 2.05 | 0.94 |
| `distinct keep_null` | single column | 5.53 | 8.99 | 1.63 |
| `isnull plain` | single column | 0.09 | 0.63 | 7.38 |
| `notnull plain` | single column | 0.09 | 0.00 | 0.02 |
| `fillnull plain` | single column | 0.11 | 0.85 | 7.45 |
| `has values` | single column | 3.95 | 2.40 | 0.61 |
| `has values` | table | 3.99 | 2.30 | 0.58 |
| `find targets` | single column | 3.91 | 2.19 | 0.56 |
| `find targets` | table | 3.87 | 2.16 | 0.56 |
| `intersect plain` | single column | 1.30 | 2.90 | 2.24 |
| `intersect plain` | table | 1.27 | 2.83 | 2.23 |
| `diff plain` | single column | 1.39 | 3.40 | 2.45 |
| `diff plain` | table | 1.41 | 3.35 | 2.38 |
| `symdiff plain` | single column | 2.29 | 3.98 | 1.74 |
| `symdiff plain` | table | 2.29 | 3.92 | 1.72 |
| `unite plain` | single column | 1.00 | 3.93 | 3.92 |
| `unite plain` | table | 1.00 | 3.85 | 3.85 |
| `take plain` | single column | 0.02 | 0.02 | 1.04 |
| `take plain` | table | 0.02 | 0.02 | 1.04 |
| `slice position` | single column | 0.11 | 0.00 | 0.01 |
| `slice position` | table | 0.10 | 0.00 | 0.01 |
| `values plain` | single column | 0.13 | 0.00 | 0.00 |
| `values plain` | table | 0.12 | 0.00 | 0.00 |
| `freq plain` | single column | 5.54 | 16.50 | 2.98 |
| `freq plain` | table | 5.69 | 16.51 | 2.90 |
| `sort ascending` | single column | 7.78 | 4.54 | 0.58 |
| `sort descending` | single column | 8.18 | 4.44 | 0.54 |
| `reset plain` | single column | 0.18 | 0.00 | 0.00 |
| `monotonic unsorted` | single column | 0.00 | 0.00 | 0.15 |
| `monotonic sorted` | single column | 0.38 | 0.78 | 2.01 |
| `align plain` | single column | 2.22 | 9.71 | 4.37 |
| `part level` | table | 0.52 | 0.00 | 0.00 |
| `sort ascending` | table | 8.22 | 5.72 | 0.70 |
| `sort descending` | table | 8.48 | 5.68 | 0.67 |
| `sort two_levels` | table | 5.93 | 12.15 | 2.05 |
| `set shelf` | table | 0.01 | 0.00 | 0.16 |
| `reset plain` | table | 0.31 | 0.23 | 0.74 |
| `align plain` | table | 2.66 | 10.02 | 3.77 |
| `monotonic unsorted` | table | 0.00 | 0.00 | 0.94 |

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
| `select filter` | table | 236.19 | 9.64 | 0.04 |
| `select expression` | table | 489.22 | 117.90 | 0.24 |
| `select order_limit` | table | 243.03 | 22.19 | 0.09 |
| `aggregate whole` | table | 251.29 | 33.93 | 0.14 |
| `aggregate group` | table | 326.55 | 102.73 | 0.31 |
| `aggregate having` | table | 319.91 | 98.97 | 0.31 |
| `select distinct` | table | 299.01 | 78.87 | 0.26 |
| `join second_source` | table | 463.03 | 145.79 | 0.31 |
| `join left` | table | 501.39 | 156.42 | 0.31 |

## Reading and writing CSV, tab-separated text and JSON files

These calls read and write a file of 200,000 rows (an id, a city, an amount with an empty cell in one row of 17, a quantity). The input files are written by pandas,
so each reader reads a file made by the other library; each writer saves the table that was read from the CSV file, and the pandas side reads the saved file
back and compares it with the values that were saved. The pandas time is the time of its own reader or writer on the same data. Excel and Parquet files are not
compared here.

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
| `load_csv plain` | table | 200000 | 1.4e-14 | 2.0e-16 | agree |
| `load csv` | table | 200000 | 1.4e-14 | 2.0e-16 | agree |
| `load_txt tab` | table | 200000 | 1.4e-14 | 2.0e-16 | agree |
| `load_json records` | table | 200000 | 8.9e-16 | 1.9e-16 | agree |
| `save_csv plain` | table | 200000 | 4.3e-10 | 4.3e-12 | agree |
| `save_as csv` | table | 200000 | 4.3e-10 | 4.3e-12 | agree |
| `save_txt tab` | table | 200000 | 4.3e-10 | 4.3e-12 | agree |
| `save_json records` | table | 200000 | 8.9e-16 | 7.8e-16 | agree |

**Table 29. Performance: reading and writing csv, tab-separated text and json files, 1,000,000 values**

| Call | Object | pandas (ms) | PlussMic (ms) | PlussMic divided by pandas |
| --- | --- | --- | --- | --- |
| `load_csv plain` | table | 51.97 | 110.50 | 2.13 |
| `load csv` | table | 50.92 | 110.50 | 2.17 |
| `load_txt tab` | table | 52.68 | 112.52 | 2.14 |
| `load_json records` | table | 301.90 | 281.22 | 0.93 |
| `save_csv plain` | table | 411.37 | 431.55 | 1.05 |
| `save_as csv` | table | 408.88 | 432.96 | 1.06 |
| `save_txt tab` | table | 407.60 | 425.41 | 1.04 |
| `save_json records` | table | 177.70 | 576.22 | 3.24 |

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

Calls that stay above twice the pandas time, with the cause of each: `map`, `transform` and `labels_map`/`label_map` (the callback builds a one-cell value for each of the
20,000 cells, and the call to the user's function costs most of the time, so only the bookkeeping around the callback could shrink), `stack` (pandas builds its multi-level index lazily, this writes the case-label text of every cell, 400,000 labels, in parallel), `align` of case labels (every column is rebuilt) and the `last` and `asfreq` resamplers of a frame (one value is picked for every bucket and every column is rebuilt).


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
| `aggregate three` | table | 1 | 5.6e-09 | 4.1e-16 | agree |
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
| `cast_series text` | single column | 53.76 | 24.45 | 0.45 |
| `cast_note integers` | single column | 41.86 | 9.97 | 0.24 |
| `cast_timeline iso` | single column | 184.95 | 60.07 | 0.32 |
| `cast_duration nanos` | single column | 0.61 | 0.42 | 0.69 |
| `cast_series text` | table | 106.27 | 44.48 | 0.42 |
| `cast_note integers` | table | 76.21 | 19.81 | 0.26 |
| `cast_timeline iso` | table | 370.65 | 122.19 | 0.33 |
| `cast_duration nanos` | table | 0.25 | 0.85 | 3.41 |
| `bucketize bins` | single column | 2.82 | 1.23 | 0.44 |
| `select conditions` | single column | 1.72 | 2.32 | 1.35 |
| `weigh trailing` | single column | 1.53 | 0.24 | 0.16 |
| `window sum` | single column | 3.08 | 4.41 | 1.43 |
| `window mean` | single column | 3.13 | 4.42 | 1.41 |
| `window min` | single column | 3.30 | 5.92 | 1.79 |
| `window max` | single column | 3.25 | 5.87 | 1.81 |
| `append plain` | single column | 0.24 | 0.24 | 1.01 |
| `astype float32` | single column | 0.26 | 0.07 | 0.26 |
| `astype float64` | single column | 0.23 | 0.07 | 0.28 |
| `framerize plain` | single column | 0.11 | 0.23 | 2.14 |
| `has value` | single column | 1.06 | 0.74 | 0.70 |
| `has values` | single column | 1.33 | 4.52 | 3.39 |
| `has text` | single column | 3.45 | 2.82 | 0.82 |
| `length text` | single column | 40.66 | 2.44 | 0.06 |
| `fillnull _zero` | single column | 0.67 | 1.86 | 2.79 |
| `transform column` | single column | 0.20 | 0.10 | 0.52 |
| `map cells` | single column | 3.34 | 72.25 | 21.62 |
| `transform cells` | single column | 3.34 | 71.87 | 21.49 |
| `map cells` | table | 7.42 | 144.41 | 19.48 |
| `aggregate three` | table | 1.19 | 2.56 | 2.15 |
| `align labels` | table | 2.17 | 9.02 | 4.16 |
| `assign column` | table | 1.60 | 0.28 | 0.18 |
| `astype float32` | table | 0.91 | 0.21 | 0.23 |
| `bucketize bins` | table | 5.78 | 2.48 | 0.43 |
| `conform reference` | table | 5.15 | 13.12 | 2.55 |
| `copy plain` | table | 2.43 | 0.00 | 0.00 |
| `drop two` | table | 1.37 | 0.00 | 0.00 |
| `encode onehot` | table | 48.23 | 71.07 | 1.47 |
| `encode ordinal` | table | 6.68 | 19.08 | 2.86 |
| `equals same` | table | 4.16 | 3.80 | 0.91 |
| `equals different` | table | 0.69 | 0.70 | 1.01 |
| `factor city` | table | 6.10 | 19.14 | 3.14 |
| `fillnull _zero` | table | 1.25 | 2.10 | 1.68 |
| `get column` | single column | 0.01 | 0.00 | 0.10 |
| `has number` | table | 16.80 | 2.24 | 0.13 |
| `has text` | table | 3.40 | 2.69 | 0.79 |
| `insert column` | table | 3.10 | 0.11 | 0.03 |
| `put _mask` | table | 1.63 | 4.93 | 3.02 |
| `query expression` | table | 2.55 | 3.58 | 1.41 |
| `rename one` | table | 2.58 | 0.00 | 0.00 |
| `rename _one` | table | 2.60 | 0.00 | 0.00 |
| `reorder names` | table | 4.55 | 0.00 | 0.00 |
| `set column` | table | 3.10 | 0.14 | 0.04 |
| `set _column` | table | 2.87 | 0.18 | 0.06 |
| `transform clip` | table | 6.40 | 0.79 | 0.12 |
| `where mask` | table | 1.67 | 1.39 | 0.84 |
| `zoom block` | table | 3.51 | 0.43 | 0.12 |
| `tally grp` | table | 1.47 | 2.30 | 1.56 |
| `window specs` | table | 3.06 | 5.49 | 1.80 |
| `update other` | table | 10.17 | 24.88 | 2.45 |
| `match unite` | table | 20.55 | 21.51 | 1.05 |
| `select conditions` | table | 1.95 | 1.25 | 0.64 |
| `matrix floats` | table | 1.21 | 1.57 | 1.30 |
| `feataxis_like text` | table | 1.01 | 0.00 | 0.00 |
| `feataxis_prefix text` | table | 6.70 | 0.01 | 0.00 |
| `feataxis_suffix text` | table | 6.67 | 0.01 | 0.00 |
| `feataxis_match text` | table | 1.20 | 0.01 | 0.00 |
| `feataxis_series text` | table | 0.83 | 0.00 | 0.00 |
| `feataxis_note text` | table | 4.83 | 0.00 | 0.00 |
| `feataxis_timeline text` | table | 0.31 | 0.00 | 0.00 |
| `feataxis_duration text` | table | 0.30 | 0.00 | 0.00 |
| `case_at row` | table | 0.44 | 0.30 | 0.68 |
| `case_slice range` | table | 0.36 | 2.35 | 6.44 |
| `case_take rows` | table | 0.98 | 0.92 | 0.94 |
| `case_where mask` | table | 8.30 | 5.05 | 0.61 |
| `case_labels one` | table | 14.05 | 22.35 | 1.59 |
| `case_pick one` | table | 13.93 | 15.83 | 1.14 |
| `contingency_freq plain` | table | 24.80 | 23.77 | 0.96 |
| `contingency_share plain` | table | 24.86 | 23.88 | 0.96 |
| `contingency_to_frame rows` | table | 34.83 | 33.72 | 0.97 |
| `contingency_marginalize one` | table | 24.45 | 33.51 | 1.37 |
| `contingency_slice one` | table | 14.77 | 33.56 | 2.27 |
| `contingency_to_array plain` | single column | 24.01 | 47.21 | 1.97 |
| `label_set text` | single column | 0.06 | 0.00 | 0.01 |
| `label_pos one` | single column | 2.49 | 9.54 | 3.83 |
| `labels_isnull plain` | single column | 7.06 | 0.64 | 0.09 |
| `labels_notnull plain` | single column | 7.06 | 0.01 | 0.00 |
| `labels_fillnull text` | single column | 7.00 | 0.00 | 0.00 |
| `labels_pos one` | single column | 2.41 | 9.35 | 3.88 |
| `labels_codes plain` | table | 12.22 | 38.71 | 3.17 |
| `labels_levels plain` | table | 11.19 | 13.77 | 1.23 |
| `labels_drop level` | table | 15.56 | 13.88 | 0.89 |
| `labels_order levels` | table | 14.09 | 25.39 | 1.80 |
| `labels_swap levels` | table | 14.06 | 25.41 | 1.81 |
| `labels_rename level` | table | 14.31 | 0.00 | 0.00 |
| `label_map tag` | single column | 3.35 | 21.89 | 6.53 |
| `labels_map tag` | table | 1.80 | 21.82 | 12.12 |
| `unstack term` | table | 57.40 | 61.42 | 1.07 |
| `sort_asc plain` | single column | 5.77 | 3.31 | 0.57 |
| `sort_desc plain` | single column | 9.64 | 3.27 | 0.34 |
| `sort_within city` | table | 31.26 | 44.47 | 1.42 |
| `align labels` | single column | 4.35 | 10.18 | 2.34 |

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
and `bfill` went from 11 times pandas to about 6, `asfreq` from 9 to 4.6, `nearest` from 4.3 to 2.3). The calls that stay slower than pandas are the as-of alignments of a single
column (the matching kernel validates that the axes are ordered), the grouped windows (the window mask and the group aggregation are two passes over the table),
and `resample`/`resampler` of mean, first and last.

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
| `zscore_rolling plain` | single column | 200000 | 2.0e-12 | 1.3e-12 | agree |
| `zscore_rolling plain` | table | 200000 | 2.0e-12 | 1.3e-12 | agree |
| `weigh mean` | table | 200000 | 5.7e-14 | 3.4e-16 | agree |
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
| `add exact` | single column | 2.62 | 4.79 | 1.83 |
| `add exact` | table | 5.87 | 13.66 | 2.33 |
| `sub exact` | single column | 2.59 | 4.77 | 1.84 |
| `sub exact` | table | 5.87 | 13.73 | 2.34 |
| `mul exact` | single column | 2.60 | 4.78 | 1.84 |
| `mul exact` | table | 5.85 | 13.66 | 2.33 |
| `div exact` | single column | 2.61 | 4.84 | 1.86 |
| `div exact` | table | 5.94 | 13.92 | 2.34 |
| `eq exact` | single column | 3.33 | 4.80 | 1.44 |
| `eq exact` | table | 7.86 | 13.70 | 1.74 |
| `ne exact` | single column | 3.32 | 4.79 | 1.44 |
| `ne exact` | table | 7.91 | 13.73 | 1.74 |
| `lt exact` | single column | 3.30 | 4.79 | 1.45 |
| `lt exact` | table | 8.00 | 13.70 | 1.71 |
| `le exact` | single column | 3.30 | 4.79 | 1.45 |
| `le exact` | table | 7.93 | 13.69 | 1.73 |
| `gt exact` | single column | 3.29 | 4.79 | 1.45 |
| `gt exact` | table | 7.87 | 13.70 | 1.74 |
| `ge exact` | single column | 3.32 | 4.79 | 1.44 |
| `ge exact` | table | 8.00 | 13.69 | 1.71 |
| `add backward` | single column | 1.16 | 1.69 | 1.46 |
| `add backward` | table | 2.05 | 5.08 | 2.48 |
| `align_to exact` | single column | 4.97 | 6.36 | 1.28 |
| `align_to backward` | single column | 1.28 | 2.34 | 1.83 |
| `align_to forward` | single column | 1.26 | 2.31 | 1.83 |
| `align_to nearest` | single column | 7.19 | 2.60 | 0.36 |
| `align_to exact` | table | 5.34 | 7.25 | 1.36 |
| `align_to backward` | table | 1.46 | 3.23 | 2.21 |
| `align_to forward` | table | 1.52 | 3.27 | 2.15 |
| `align_to nearest` | table | 7.44 | 3.51 | 0.47 |
| `fill_gaps forward` | single column | 0.52 | 0.31 | 0.60 |
| `fill_gaps backward` | single column | 0.51 | 0.29 | 0.57 |
| `fill_gaps zero` | single column | 0.48 | 0.23 | 0.47 |
| `fill_gaps constant` | single column | 0.49 | 0.23 | 0.46 |
| `fill_gaps forward` | table | 1.82 | 0.61 | 0.33 |
| `fill_gaps backward` | table | 1.83 | 0.63 | 0.34 |
| `fill_gaps zero` | table | 0.93 | 0.39 | 0.42 |
| `sort ascending` | single column | 21.73 | 10.56 | 0.49 |
| `sort descending` | single column | 22.21 | 11.83 | 0.53 |
| `sort ascending` | table | 22.10 | 10.61 | 0.48 |
| `sort descending` | table | 22.54 | 11.84 | 0.53 |
| `zscore_rolling plain` | single column | 9.72 | 10.80 | 1.11 |
| `zscore_rolling plain` | table | 9.70 | 10.81 | 1.11 |
| `weigh mean` | table | 1.94 | 0.27 | 0.14 |
| `resample sum` | single column | 4.58 | 4.08 | 0.89 |
| `resample mean` | single column | 4.04 | 4.94 | 1.22 |
| `resample count` | single column | 3.54 | 2.52 | 0.71 |
| `resample first` | single column | 3.57 | 6.17 | 1.73 |
| `resample max` | single column | 3.01 | 3.34 | 1.11 |
| `resample sum` | table | 4.97 | 5.57 | 1.12 |
| `resample mean` | table | 4.94 | 7.22 | 1.46 |
| `asfreq last` | table | 4.04 | 16.20 | 4.01 |
| `insert_gaps plain` | table | 3.52 | 8.12 | 2.31 |
| `window mean` | table | 5.77 | 4.48 | 0.78 |
| `window sum` | table | 5.75 | 4.48 | 0.78 |
| `window min` | table | 5.72 | 4.44 | 0.78 |
| `window max` | table | 5.73 | 4.47 | 0.78 |
| `window count` | table | 5.65 | 4.42 | 0.78 |
| `resampler sum` | table | 5.02 | 5.54 | 1.10 |
| `resampler mean` | table | 4.92 | 7.21 | 1.46 |
| `resampler min` | table | 4.12 | 4.43 | 1.07 |
| `resampler max` | table | 4.35 | 4.93 | 1.13 |
| `resampler first` | table | 3.99 | 9.05 | 2.27 |
| `resampler last` | table | 3.80 | 16.04 | 4.22 |
| `resampler count` | table | 4.05 | 3.31 | 0.82 |
| `resampler asfreq` | table | 2.09 | 8.15 | 3.89 |
| `resampler ffill` | table | 1.53 | 2.98 | 1.95 |
| `resampler bfill` | table | 1.46 | 2.97 | 2.04 |
| `resampler nearest` | table | 3.26 | 3.05 | 0.94 |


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
rows in this report are from the run after the fixes. Table 34 lists the ratio (PlussMic time over pandas time) before and after. The "before" ratios are
those of the first run, on an Apple M1 Pro laptop with 10 cores; the "after" ratios are from this run, on the node described above, so each ratio is
PlussMic against pandas on the same machine.

**Table 34. Performance: calls that were slower than pandas, before and after the fixes**
| Family | Group | Call | Ratio before | Ratio after |
| --- | --- | --- | ---: | ---: |
| core | frame | `filter` | 127.1 | 0.98 |
| core | series | `shift` | 15.3 | 1.09 |
| core | frame | `shift` | 16.7 | 1.07 |
| core | series | `quantile` | 20.8 | 1.02 |
| core | frame | `sum` | 12.2 | 0.21 |
| core | frame | `drop_duplicates` | 14.1 | 1.31 |
| reductions | series | `any__mixed` | 814.8 | 0.08 |
| reductions | series | `all__mixed` | 758.6 | 0.09 |
| reductions | series | `any__false` | 141.9 | 8.29 |
| reductions | series | `all__true` | 119.6 | 8.39 |
| reductions | frame | `sum__keepnull` | 29.3 | 0.68 |
| reductions | frame | `mean__keepnull` | 33.3 | 0.68 |
| reductions | series | `percentiles__five` | 18.1 | 1.27 |
| reductions | frame | `percentiles__five` | 17.2 | 1.19 |
| missing | frame | `mask__plain` | 83.1 | 0.97 |
| missing | frame | `put__scalar` | 123.3 | 2.53 |
| missing | frame | `put__shelf` | 41.3 | 0.86 |
| missing | frame | `dropinvalid__any` | 71.2 | 1.61 |
| missing | frame | `slice__plain` | 588.5 | 1.79 |
| missing | series | `nnull__plain` | 10.6 | 0.62 |
| core | series | `diff` | 17.3 | 2.09 |
| reductions | series | `csmax__plain` | 18.7 | 7.64 |
| reductions | series | `csmin__plain` | 18.6 | 7.67 |
| core | series | `nunique` | 7.4 | 0.53 |
| core | series | `max` | 5.4 | 1.34 |
| core | series | `min` | 5.2 | 0.75 |
| core | series | `median` | 4.7 | 0.70 |
| missing | frame | `dropnull__all` | 12.8 | 1.10 |
| missing | series | `distinct__plain` | 5.7 | 0.38 |
| missing | series | `freq__plain` | 6.8 | 0.50 |
| text | series | `lower__plain` | 4.8 | 0.13 |
| text | series | `upper__plain` | 3.4 | 0.10 |
| text | series | `casefold__plain` | 4.8 | 0.23 |
| text | series | `chars__tail` | 4.8 | 0.13 |
| text | series | `chars__window` | 4.5 | 0.12 |
| text | series | `count__literal` | 5.1 | 0.09 |
| text | series | `matches__search` | 5.4 | 0.03 |
| missing | series | `top__plain` | 4.1 | 0.50 |
| missing | series | `bottom__plain` | 4.4 | 0.74 |
| missing | frame | `isnan__plain` | 5.3 | 0.20 |
| reductions | series | `corr__kendall` | 14.2 | 1.25 |
| group | frame | `sum__keepnull` | 7.2 | 0.91 |
| group | series | `transform__op` | 4.2 | 0.96 |
| group | frame | `transform__specs` | 4.0 | 0.67 |
| missing | series | `ffill__plain` | 3.2 | 1.14 |
| missing | series | `bfill__plain` | 4.6 | 1.13 |
| reductions | frame | `all__true` | 7.0 | 0.51 |
| reductions | frame | `any__mixed` | 6.3 | 0.07 |
| reductions | frame | `describe__plain` | 5.2 | 0.37 |
| reductions | series | `describe__plain` | 4.2 | 0.65 |
| elementwise | series | `pow__scalar` | 5.2 | 0.94 |
| elementwise | frame | `pow__scalar` | 6.8 | 0.94 |
| missing | frame | `top__plain` | 5.7 | 0.30 |
| missing | frame | `bottom__plain` | 6.1 | 0.61 |
| core | series | `dropna` | 3.3 | 0.98 |
| core | series | `ewm_mean` | 5.2 | 0.51 |
| core | frame | `corr` | 3.3 | 0.28 |
| core | frame | `merge` | 2.7 | 1.90 |
| calendar | series | `isnat__plain` | 2.5 | 0.93 |
| missing | series | `dropnan__plain` | 2.7 | 1.02 |
| missing | series | `dropinf__plain` | 2.6 | 0.99 |
| missing | series | `dropposinf__plain` | 2.9 | 1.10 |
| missing | series | `dropneginf__plain` | 3.0 | 1.14 |
| missing | frame | `take__plain` | 4.0 | 1.14 |
| reductions | series | `count__values` | 6.1 | 0.58 |
| reductions | frame | `count__cases` | 3.8 | 0.23 |
| reductions | frame | `csmax__cases` | 4.4 | 1.54 |
| reductions | frame | `csmin__cases` | 4.4 | 1.55 |
| reductions | frame | `corr_with__pearson` | 3.2 | 0.09 |
| reductions | frame | `covar__ddof1` | 4.9 | 0.20 |
| reductions | frame | `covar__complete` | 5.9 | 0.86 |
| core | series | `filter` | 1.5 | 1.12 |
| core | series | `rolling_mean` | 2.0 | 1.40 |
| reductions | series | `matmul__plain` | 7.5 | 1.65 |
| reductions | series | `mode__tied` | 3.2 | 0.79 |
| reductions | series | `mode__single` | 1.7 | 0.94 |
| reductions | series | `rank__lowest` | 1.6 | 2.80 |
| reductions | series | `rank__nulls_bottom` | 1.5 | 1.19 |
| reductions | frame | `mode__single` | 1.5 | 1.12 |
| reductions | frame | `rank__lowest` | 2.3 | 1.32 |
| reductions | frame | `rank__dense` | 2.0 | 1.29 |
| missing | series | `nposinf__plain` | 1.7 | 0.57 |
| missing | series | `nneginf__plain` | 1.8 | 0.62 |
| missing | series | `fillinvalid__plain` | 1.9 | 1.20 |
| missing | series | `dropinvalid__plain` | 1.7 | 0.82 |
| missing | frame | `fillposinf__plain` | 1.7 | 0.98 |
| missing | frame | `dropneginf__any` | 1.7 | 0.98 |
| group | series | `transform__specs` | 2.2 | 0.52 |
| text | series | `has__regex` | 2.1 | 0.04 |
| text | series | `extract__plain` | 1.9 | 0.06 |
| reshape | frame | `stack__plain` | 448.1 | 7.47 |
| reshape | frame | `pivot__plain` | 10.0 | 4.87 |
| reshape | frame | `pivot_table__sum` | 2.8 | 3.54 |
| merge | frame | `unify__left` | 3.0 | 2.62 |
| merge | frame | `unify__two_keys` | 4.5 | 2.06 |
| merge | frame | `join__plain` | 13.3 | 2.18 |
| merge | frame | `combine__update` | 27.6 | 1.90 |
| merge | frame | `combine__update_fill` | 21.8 | 2.63 |
| labels | series | `has__values` | 15,496.2 | 0.61 |
| labels | frame | `align__plain` | 98.0 | 3.77 |
| window | series | `lag__one` | 0.9 | 2.11 |
| window | series | `lag__five` | 2.2 | 2.11 |
| window | series | `lead__one` | 2.1 | 2.04 |
| window | series | `diff__three` | 1.6 | 2.03 |
| window | frame | `lag__one` | 5.1 | 2.08 |
| window | frame | `lead__five` | 5.1 | 2.04 |
| window | frame | `diff__one` | 1.2 | 1.69 |
| window | series | `lag__one` | 22.5 | 2.11 |
| window | series | `lag__five` | 21.9 | 2.11 |
| window | series | `lead__one` | 22.5 | 2.04 |
| window | series | `lead__five` | 22.5 | 2.12 |
| window | series | `diff__three` | 1.6 | 2.03 |
| window | series | `returns__positive` | 5.1 | 0.46 |
| window | series | `returns__five` | 5.1 | 0.43 |
| window | series | `log_returns__positive` | 5.2 | 6.25 |
| window | series | `rolling__min` | 2.2 | 0.81 |
| window | series | `rolling__max` | 2.4 | 0.90 |
| window | series | `rolling__std` | 2.7 | 1.10 |
| window | series | `rolling__var` | 2.9 | 1.05 |
| window | series | `expanding__max` | 2.5 | 1.03 |
| window | series | `ewm__std` | 4.6 | 0.56 |
| window | series | `ewm__var` | 5.3 | 0.47 |
| window | series | `ewm__not_adjusted` | 1.6 | 1.03 |
| window | frame | `lag__one` | 78.1 | 2.08 |
| window | frame | `lead__five` | 78.3 | 2.04 |
| window | frame | `diff__one` | 1.9 | 1.69 |
| window | frame | `returns__positive` | 3.7 | 0.31 |
| window | frame | `log_returns__positive` | 4.4 | 5.89 |
| window | frame | `rolling__min` | 1.9 | 0.81 |
| window | frame | `rolling__max` | 2.0 | 0.83 |
| ts | series | `fill_gaps__forward` | 267.4 | 0.60 |
| ts | series | `fill_gaps__backward` | 278.1 | 0.57 |
| ts | frame | `fill_gaps__forward` | 158.9 | 0.33 |
| ts | frame | `fill_gaps__backward` | 149.1 | 0.34 |
| ts | series | `zscore_rolling__plain` | 13.1 | 1.11 |
| ts | frame | `zscore_rolling__plain` | 12.1 | 1.11 |
| ts | series | `add__exact` | 8.1 | 1.83 |
| ts | series | `div__exact` | 8.6 | 1.86 |
| access | frame | `query__expression` | 57,820.7 | 1.41 |
| access | series | `cast_timeline__iso` | 5.7 | 0.32 |
| access | frame | `cast_timeline__iso` | 5.6 | 0.33 |
| access | frame | `equals__same` | 29.0 | 0.91 |
| access | frame | `equals__different` | 211.1 | 1.01 |
| access | frame | `unstack__term` | 9.8 | 1.07 |
| ts | frame | `add__exact` | 9.0 | 2.33 |
| ts | frame | `align_to__exact` | 9.9 | 1.36 |
| ts | frame | `asfreq__last` | 14.8 | 4.01 |
| ts | frame | `insert_gaps__plain` | 15.5 | 2.31 |

The causes were these. The ratios quoted inside the descriptions of the fixes, here and in the family sections above, were measured on the Apple M1 Pro
during the work and tell what each fix did there; the tables of this report are from the cluster node.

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
a regex) are bound by that engine, which a different engine would have to replace. The earlier suspect `isnat` needed no change: on the cluster node it takes 0.8 to 0.9 times the pandas time.

A seventh pass took the shifts. A shifted column was slow for two reasons. The loop that copied the values and set the flags in one go ran four times
slower whenever the new column and the flags landed at addresses a page apart (the processor then treats a store and a later load as the same
address), which made the call take 0.5 ms or 2 ms depending on where the memory happened to be. It is now a block copy of the values followed by the
flags of each block, read while the block is still in the cache, and the difference of two cells is a subtraction loop followed by a flag loop in the
same way. The second reason was in the table calls: each column was made on another thread, and a column made on another thread is freed on the calling
thread, so the library never reused its buffer and every call paid for fresh memory. The columns of a table are now made one after another, and a table
costs the sum of its columns (a column of `lag` takes 0.3 ms, a table of two takes 0.56 ms). All 531 comparisons still agree.

Table 35 counts, for each family, the calls that PlussMic does faster than pandas, within twice and more than twice as slow on the cluster node. The
node is a 64-core x86 machine and the first fixes were made on a 10-core arm laptop, so calls that were within twice of pandas there can be slower here:
the element-wise maths (`exp`, `pow` and their kin) and the reductions that read a few cells (`any`, `all`) are the clearest cases. Where a call is bound by
what it does, the cause is known: the regex calls `count`, `replace` and `split` are bound by the standard regular-expression engine, and `lag` and `lead` of a
table make each column and its flags where pandas shifts the table as one block. The other calls above twice pandas on the node have not been traced to a cause yet.

**Table 35. Performance: calls faster than pandas, within twice and more than twice as slow, by family**
| Family | Calls timed | Faster than pandas | Within twice | More than twice as slow |
| --- | ---: | ---: | ---: | ---: |
| core | 40 | 25 | 13 | 2 |
| elementwise | 96 | 67 | 12 | 17 |
| reductions | 88 | 49 | 26 | 13 |
| text | 75 | 70 | 5 | 0 |
| calendar | 76 | 73 | 3 | 0 |
| missing | 99 | 74 | 24 | 1 |
| group | 32 | 19 | 13 | 0 |
| access | 101 | 56 | 23 | 22 |
| ts | 69 | 23 | 33 | 13 |
| labels | 46 | 21 | 11 | 14 |
| sort | 35 | 35 | 0 | 0 |
| window | 34 | 12 | 13 | 9 |
| merge | 19 | 5 | 5 | 9 |
| reshape | 11 | 3 | 0 | 8 |
| sql | 9 | 9 | 0 | 0 |
| io | 8 | 1 | 3 | 4 |

The reshape family came in with three slow calls. `stack` took 367 ms: giving each long row its case and feature as a label read the cell of every level
through a lookup by name for each row and wrote each number through a text stream; the levels are now looked up once, the rows are written side by side,
and a number is written with one formatted print (the same text), which brought it to about 13 ms. The key of every pivot row and column was built with
the output engine, which sets up its options for each cell; it is now written directly, and the pivot table and the pivot of 10,000 rows lost about a
third of their time. `stack` still costs several times pandas, because pandas concatenates the columns and builds no labels, while PlussMic writes a label
for each of the 400,000 long rows; the pivot calls are also slower than pandas because their row and column keys are built as text.
`transpose` and `lengthen` and the contingency table are faster than pandas, and all 11 reshape comparisons agree.

The merge family came in with the slow joins: `unify` built a text key for every row of both tables and looked each up in a map of strings. It now gives every
key an id in one flat table (a number key is one 64-bit word, a negative zero and every NaN share a word), lists the rows of each id once, and writes the
result from those lists; text, time and missing keys keep the text path. `join`, `combine` and `update` took 8 to 30 times pandas because two tables with
equal case labels still built and matched the label text; they now see that the labels are equal and skip the matching, and `put` writes the chosen cells
in one pass and keeps the labels. After the changes all 19 merge calls agree; their ratios are in the tables of that family.

The labels family found one defect and one quadratic call. Sorting by the levels of a structured case axis ordered the joined text, so the level value 10
came before 2; it now orders each level by its own type (a test covers it). `has` with a Shelf of values was or-ed once per value and took 40 s; the values
now go into one flat table and each label is looked up once (about 4 ms). `find`, the label sets (`unite`, `intersect`, `diff`, `symdiff`) and `align` use
the same ids instead of text, and `monotonic` scans the cells directly. The frame `align` finds the pairing of the new labels with the old once and applies it to every column, as pandas reindexes all its blocks with one indexer,
and `freq` orders pairs of two numbers before it writes the text of the labels it keeps. These calls stay slower than pandas and agree on every
comparison: the sets build the result Shelf with a take and an append; `freq` writes the text of every distinct label (a label is text in PlussMic, and a
number in the pandas index); the frame `align` rebuilds every column. `duplicated` and the groups of whole-number cells look each value up in an array indexed by the value when the values lie in a range not much wider than the number of rows (the order of the groups is still the order of first appearance), which brought `duplicated` to the speed of pandas. Sorting by several whole-number case levels sorts one combined key once instead of once per level, and taking cells of a text column copies the chosen texts once into the new column. The case-label calls that stay slower are listed with their ratios in the tables of that family and are not hidden.

The SQL family runs nine statements (select with a filter, an expression, an order and a limit; whole-table and grouped aggregates with `HAVING`; `DISTINCT`;
an inner and a left join with a second source) and all agree. PlussMic is faster than writing the table into SQLite from pandas in all nine (the tables of that family give the ratios), because most of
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
