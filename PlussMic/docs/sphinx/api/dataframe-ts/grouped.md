<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d6139989fcb6 -->

# DataFrameTsAccessor::grouped

[Back to DataFrameTsAccessor API Reference](../../dataframe_ts_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTsAccessor::grouped(std::int64_t window, WindowStatistic statistic = WindowStatistic::Mean, const WindowOptions& options = {}) const
DataFrame DataFrameTsAccessor::grouped(std::string_view group_feature, std::int64_t window, WindowStatistic statistic = WindowStatistic::Mean, const WindowOptions& options = {}) const
DataFrame DataFrameTsAccessor::grouped(const Shelf& groups, std::int64_t window, WindowStatistic statistic = WindowStatistic::Mean, const WindowOptions& options = {}) const
```

## What It Does

The same fixed-size trailing rolling statistic as
[`rolling(window, statistic, options)`](rolling.md), but computed **independently
within each group**, using each group's own rows in their original relative order
(not resorted by group). A row's window never reaches across a group boundary.

- The **no-argument-group overload** (`grouped(window, statistic, options)`)
  requires `TsOptions.group` to already be set (via
  `df.features({...}).ts({.group = ...})`) and throws otherwise.
- The **`group_feature` overload** looks up an existing feature *by name* on the
  exact frame `.ts()` was called on — since `ts()` requires every feature on that
  frame to already be numeric, this only works if the group column is itself
  numeric (or if it wasn't dropped by an earlier `.features({...})` narrowing
  step). In practice, the **`groups`-`Shelf` overload** below is the more
  reliable choice whenever the grouping key is non-numeric, since it lets you
  extract that key *before* narrowing to the numeric value feature(s).
- The **`groups` overload** takes an explicit `Shelf` of grouping keys, one per
  case, matching the frame's case count, independent of whichever features are
  currently bound to the accessor.

- Rows are grouped by matching key value, using each group's original row order —
  `grouped()` does not sort or otherwise reorder cases.
- Every group's rolling computation uses the exact same
  [`rolling()`](rolling.md)-style partial-window and `min_count`/`ddof` semantics,
  just scoped to that group's own rows.
- The no-argument-group overload is the one to reach for when `TsOptions.group` was
  already set once (via `.ts({.group = ...})`) and several grouped operations will
  reuse it without repeating the group argument each time.

## Parameters

**window** (`std::int64_t`)

The trailing window size, in rows, applied independently within each group.

**statistic** (`WindowStatistic`, default `Mean`)

The statistic computed over each window — see [`rolling()`](rolling.md) for the
full set.

**options** (`const WindowOptions&`)

Same fields as [`rolling()`](rolling.md)'s fixed-window overload: `min_count`,
`ddof`, `centered`, `closure`.

**group_feature** (`std::string_view`, one overload)

The name of an existing feature on the frame whose values define the groups.

**groups** (`const Shelf&`, one overload)

An explicit per-case grouping key; must be defined and match the frame's case
count.

## Returns

`DataFrame`
    A new frame, same shape and case labels as the accessor's bound features, with
    each feature replaced by its grouped rolling statistic.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compute a rolling mean scoped independently to each of two groups, using the `groups`-`Shelf` overload so the (non-numeric) group key can be extracted before narrowing to the numeric value feature.

<!-- example: table/reference/dataframe_ts/grouped_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"group", Shelf(pluss::make_note({"A", "A", "B", "B"}))},
      {"load",  Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });
  std::cout << readings; std::cout << "\n";
  auto groups = readings.features("group");
  auto out = readings.features({"load"}).ts().grouped(groups, 2);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
     | group  load
------------------
0    | A      10  
1    | A      20  
2    | B      15  
3    | B      30  
------------------
[4 cs x 2 feat]
===========
     | load
-----------
0    | 10  
1    | 15  
2    | 15  
3    | 22.5
-----------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

The `group_feature` overload, naming the grouping column instead of extracting it into a `Shelf` first.

<!-- example: table/reference/dataframe_ts/grouped_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numeric_groups = DataFrame({
      {"group_id", Shelf(pluss::make_series({1, 1, 2, 2}))},
      {"load",     Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });

  auto out2 = numeric_groups.ts().grouped("group_id", 2);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
     | group_id  load
---------------------
0    | 1         10  
1    | 1         15  
2    | 2         15  
3    | 2         22.5
---------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 3

Call the no-argument-group overload without `TsOptions.group` set, to see it throw.

<!-- example: table/reference/dataframe_ts/grouped_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"group", Shelf(pluss::make_note({"A", "A", "B", "B"}))},
      {"load",  Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });
  try {
    auto out3 = readings.features({"load"}).ts().grouped(2);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
DataFrameTsAccessor::grouped: TsOptions.group is required. Use df.features(...).ts({.group = df.features("group")})
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_ts/grouped_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numeric_groups = DataFrame({
      {"group_id", Shelf(pluss::make_series({1, 1, 2, 2}))},
      {"load",     Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });
  DataFrame bad;
  try {
    auto out2 = bad.ts().grouped("group_id", 2);
  } catch (const pluss::Error& e) {
    std::cout << "grouped: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
grouped: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameTsAccessor::rolling`](rolling.md): the ungrouped fixed-window
  statistic this method scopes per group.
- [`DataFrame::group`](../dataframe/group.md): general-purpose grouping and
  aggregation, for reductions rather than row-aligned rolling statistics.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ge.html">
    <span class="label">Previous</span>
    <span class="title">ge</span>
  </a>
  <a class="next-link" href="gt.html">
    <span class="label">Next</span>
    <span class="title">gt</span>
  </a>
</div>

