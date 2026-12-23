<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 786bebeb14f1 -->

# DataFrame::describe

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrameView DataFrame::describe(bool render = false) const
```

## What It Does

Computes descriptive statistics for every numeric feature on the frame and returns them
as a small summary frame: one row per statistic (`count`, `mean`, `std`, `min`, `25%`,
`50%`, `75%`, `max`), one column per participating numeric feature. It is the
value-level counterpart to [`info()`](info.md) — where `info()` tells you the *shape* of
a frame (dtypes, null counts, memory), `describe()` tells you what the *numbers actually
look like*: central tendency, spread, and the shape of the distribution via quartiles.

For an ordinary sales, sensor, or grading table, `describe()` is usually the fastest way
to sanity-check a frame before filtering, grouping, modeling, or plotting it — a `mean`
wildly different from what you expected, a `min` that is negative when it should not be,
or a `max` several orders of magnitude larger than the `75%` line are all visible in one
glance at the summary, long before you would spot them by scrolling through raw rows.

- `describe()` summarizes numeric `Series` features only. `Note`, `Timeline`, and
  `TimeIndex` features are skipped entirely, the same way `city` was skipped in Example 1.
- Quartiles (`25%`, `50%`, `75%`) are computed with linear interpolation between the two
  closest ranks — `50%` therefore coincides with the median exactly, including for
  even-sized samples.
- `std` uses `n - 1` in the denominator (sample standard deviation, Bessel's correction),
  not `n`. A single-observation feature would have an undefined `std` — describe a
  wider sample, or treat a `count = 1` column's `std` as not meaningful.
- `render` changes display behavior only; it never changes which statistics are computed
  or how missing values are handled.

## Parameters

**render** (`bool`, default `false`)

Display toggle for the returned view, following the same convention as
[`head()`](head.md), [`corr()`](corr.md), and the other `DataFrameView`-returning
methods:

- `false`: keep explicit control over when and how you print or render the result.
- `true`: allow the returned `DataFrameView` to auto-render in temporary display
  contexts (for example, a bare `df.describe(true);` statement).

## Returns

`DataFrameView`
    A summary view whose rows are the eight statistics above, in that fixed order, and
    whose columns are exactly the numeric features that participated. The result itself
    is a small, ordinary `DataFrame` under the hood — you can chain further operations on
    it (`round()`, `save_csv()`, `corr()`, and so on) exactly as you would on any other
    frame.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Summarize a frame with a mix of numeric and text features.

<!-- example: table/reference/dataframe/describe_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto corr_base = DataFrame({
      {"x", pluss::make_series({1.0, 2.0, 3.0, 4.0})},
      {"y", pluss::make_series({2.0, 4.0, 6.0, 8.0})},
      {"z", pluss::make_series({4.0, 1.0, 3.0, 2.0})},
      {"city", pluss::make_note({"A", "B", "C", "D"})},
  });

  auto out = corr_base.describe(false);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=============================================
      | x            y            z          
---------------------------------------------
count | 4            4            4          
mean  | 2.5          5            2.5        
std   | 1.290994449  2.581988897  1.290994449
min   | 1            2            1          
25%   | 1.75         3.5          1.75       
50%   | 2.5          5            2.5        
75%   | 3.25         6.5          3.25       
max   | 4            8            4          
---------------------------------------------
[8 cs x 3 feat]
```
<!-- /example -->

### Example 2

Missing values are skipped per feature, not per row.

<!-- example: table/reference/dataframe/describe_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });

  auto summary = orders.describe(false);
  std::cout << summary; std::cout << "\n";
  return 0;
}
```

Output

```text
============================================================
      | order_id     units        unit_price   discount     
------------------------------------------------------------
count | 6            6            5            5            
mean  | 103.5        2.833333333  551.5        0.08         
std   | 1.870828693  1.471960144  580.5111971  0.03082207001
min   | 101          1            42           0.05         
25%   | 102.25       2            45.5         0.05         
50%   | 103.5        2.5          320          0.08         
75%   | 104.75       3.75         1150         0.1          
max   | 106          5            1200         0.12         
------------------------------------------------------------
[8 cs x 4 feat]
```
<!-- /example -->

### Example 3

Pass `render = true` and let the returned view print itself, with no explicit `std::cout` at all.

<!-- example: table/reference/dataframe/describe_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto corr_base = DataFrame({
      {"x", pluss::make_series({1.0, 2.0, 3.0, 4.0})},
      {"y", pluss::make_series({2.0, 4.0, 6.0, 8.0})},
      {"z", pluss::make_series({4.0, 1.0, 3.0, 2.0})},
      {"city", pluss::make_note({"A", "B", "C", "D"})},
  });
  corr_base.describe(true);
  std::cout << corr_base << "\n";
  return 0;
}
```

Output

```text
=============================================
      | x            y            z          
---------------------------------------------
count | 4            4            4          
mean  | 2.5          5            2.5        
std   | 1.290994449  2.581988897  1.290994449
min   | 1            2            1          
25%   | 1.75         3.5          1.75       
50%   | 2.5          5            2.5        
75%   | 3.25         6.5          3.25       
max   | 4            8            4          
---------------------------------------------
[8 cs x 3 feat]
=============================
     | x     y     z     city
-----------------------------
0    | 1     2     4     A   
1    | 2     4     1     B   
2    | 3     6     3     C   
3    | 4     8     2     D   
-----------------------------
[4 cs x 4 feat]
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/describe_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto corr_base = DataFrame({
      {"x", pluss::make_series({1.0, 2.0, 3.0, 4.0})},
      {"y", pluss::make_series({2.0, 4.0, 6.0, 8.0})},
      {"z", pluss::make_series({4.0, 1.0, 3.0, 2.0})},
      {"city", pluss::make_note({"A", "B", "C", "D"})},
  });
  DataFrame bad;
  try {
    bad.describe(true);
  } catch (const pluss::Error& e) {
    std::cout << "describe: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
describe: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::info`](info.md): structural summary (dtypes, null counts, memory) instead
  of a value-level statistical summary.
- [`DataFrame::mean`](mean.md), [`DataFrame::std`](std.md),
  [`DataFrame::percentiles`](percentiles.md): compute one specific statistic directly
  instead of the full table.
- [`DataFrame::corr`](corr.md): pairwise correlation between numeric features, a
  natural next step after `describe()`.
- [`Shelf::describe`](../shelf/describe.md): the same summary for one already-extracted
  feature.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="defined.html">
    <span class="label">Previous</span>
    <span class="title">defined</span>
  </a>
  <a class="next-link" href="div.html">
    <span class="label">Next</span>
    <span class="title">div</span>
  </a>
</div>

