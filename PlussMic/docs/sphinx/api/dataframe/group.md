<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 31b72b403482 -->

# DataFrame::group

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrameGroupBuilder DataFrame::group() const
DataFrameGroupBuilder DataFrame::group(const GroupOptions& options) const
```

## What It Does

Enters the grouped-workflow builder for the current frame. `group()` itself does not
aggregate, broadcast, or filter yet. It only captures **group-level execution policy**
through `GroupOptions`, after which you choose:

- `.by({...})` for ordinary feature keys
- `.by(LabelGroup{...})` for case-label levels
- `.agg({...})` for explicit named per-group reductions
- `.transform({...})` for broadcasted grouped values back to original row order
- `.filter(keep)` for keeping or dropping whole groups
- grouped convenience terminals such as `.count()`, `.sum()`, `.mean()`, `.median()`,
  `.min()`, `.max()`, `.std()`, `.var()`, `.mode()`, and `.ndistinct()`, each
  available either as a no-argument "all remaining value features" form or a
  targeted selected-feature form

The mental model is:

1. `group(...)` chooses grouping policy.
2. `by(...)` chooses what defines a group.
3. A grouped terminal actually executes the work.

This keeps grouping declarative and stable. You do not pass keys, specs, null policy,
sort policy, and execution mode into one giant call; the builder separates those
concerns cleanly.

- Explicit `.agg({...})` is the most precise form when you want mixed operations or
  custom output names.
- Convenience terminals such as `.mean()` and `.sum()` operate on the current frame's
  non-key value features by default.
- Those same convenience terminals also accept one or more feature names when you want
  to aggregate only a targeted subset, for example
  ``group().by({"city"}).mean({"price"})``.
- Convenience `.count()` counts non-null values for the current non-key value features.
  Use `.agg({{"count", "", DataFrame::GroupOp::Count}})` when you want row count per
  group as an explicit aggregate.
- `.transform({...})` returns only the broadcasted grouped output features, not the
  key columns and not the original frame.
- `.filter(keep)` expects one boolean per group, in the same group order produced by
  `.agg(...)` on the same grouped handle.
- For multi-key grouping, rows belong to the same group only if the **entire key
  tuple** matches. This is not a "group by first key, then re-group by the second"
  pipeline.

## Parameters

**options** (`const GroupOptions&`, optional)

- `dropnull`: drop rows with null group keys before grouping
- `sort`: sort groups lexicographically by key instead of preserving first-seen order
- `layout`: grouped result layout; currently only `GroupLayout::Flat` is supported

The zero-argument overload is shorthand for `GroupOptions{}`.

## Returns

`DataFrameGroupBuilder`
    A lightweight builder bound to the current frame. Calling `by(...)` returns a
    grouped handle, and grouped terminals return a new `DataFrame`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Group by one key and aggregate explicitly.

<!-- example: table/reference/dataframe/group_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"units",  Shelf(pluss::make_series({2, 5, 1, 3}))},
      {"price",  Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0}))},
  });

  auto by_city = orders.group({.dropnull = true})
                     .by({"city"})
                     .agg({
                         {"units_total", "units", DataFrame::GroupOp::Sum},
                         {"avg_price", "price", DataFrame::GroupOp::Mean},
                     });
  std::cout << by_city; std::cout << "\n";
  return 0;
}
```

Output

```text
====================================
     | city   units_total  avg_price
------------------------------------
0    | Accra  7            622.75   
1    | Tema   4            735      
------------------------------------
[2 cs x 3 feat]
```
<!-- /example -->

### Example 2

Use a grouped convenience terminal after selecting value columns.

<!-- example: table/reference/dataframe/group_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"units",  Shelf(pluss::make_series({2, 5, 1, 3}))},
      {"price",  Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0}))},
  });
  auto means = orders.features({"city", "units", "price"})
                   .group()
                   .by({"city"})
                   .mean();
  std::cout << means; std::cout << "\n";
  return 0;
}
```

Output

```text
====================================
     | city   units_mean  price_mean
------------------------------------
0    | Accra  3.5         622.75    
1    | Tema   2           735       
------------------------------------
[2 cs x 3 feat]
```
<!-- /example -->

### Example 3

Ask for row counts explicitly.

<!-- example: table/reference/dataframe/group_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"units",  Shelf(pluss::make_series({2, 5, 1, 3}))},
      {"price",  Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0}))},
  });
  auto rows = orders.features({"city"})
                 .group()
                 .by({"city"})
                 .agg({
                     {"count", "", DataFrame::GroupOp::Count},
                 });
  std::cout << rows; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | city   count
-------------------
0    | Accra  2    
1    | Tema   2    
-------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 4

Broadcast a grouped statistic back to the original row space.

<!-- example: table/reference/dataframe/group_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"units",  Shelf(pluss::make_series({2, 5, 1, 3}))},
      {"price",  Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0}))},
  });
  auto city_mean = orders.group()
                      .by({"city"})
                      .transform({
                          {"price_mean", "price", DataFrame::GroupOp::Mean},
                      });
  std::cout << city_mean; std::cout << "\n";
  return 0;
}
```

Output

```text
=================
     | price_mean
-----------------
0    | 622.75    
1    | 622.75    
2    | 735       
3    | 735       
-----------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 5

Keep whole groups from a grouped boolean mask.

<!-- example: table/reference/dataframe/group_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"units",  Shelf(pluss::make_series({2, 5, 1, 3}))},
      {"price",  Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0}))},
  });
  auto totals = orders.group()
                    .by({"city"})
                    .agg({
                        {"units_total", "units", DataFrame::GroupOp::Sum},
                    });
  auto keep = totals.features("units_total").gt(4.0);
  auto only_large = orders.group().by({"city"}).filter(keep);
  std::cout << only_large; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | city   units  price
--------------------------
0    | Accra  2      1200 
1    | Accra  5      45.5 
--------------------------
[2 cs x 3 feat]
```
<!-- /example -->

### Example 6

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/group_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"units",  Shelf(pluss::make_series({2, 5, 1, 3}))},
      {"price",  Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0}))},
  });
  DataFrame bad;
  try {
    auto city_mean = bad.group()
                        .by({"city"})
                        .transform({
                            {"price_mean", "price", DataFrame::GroupOp::Mean},
                        });
  } catch (const pluss::Error& e) {
    std::cout << "group: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
group: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::aggregate`](aggregate.md): reduce the whole frame to one summary row.
- [`DataFrame::pivot_table`](pivot_table.md): grouped aggregation reshaped into columns.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="get.html">
    <span class="label">Previous</span>
    <span class="title">get</span>
  </a>
  <a class="next-link" href="gt.html">
    <span class="label">Next</span>
    <span class="title">gt</span>
  </a>
</div>

