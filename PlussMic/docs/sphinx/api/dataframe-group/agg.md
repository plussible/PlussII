<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0d4fbeada958 -->

# DataFrameGrouped::agg

[Back to DataFrameGroupBuilder API Reference](../../dataframe_group_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameGrouped::agg(pluss::RangeView<DataFrame::GroupSpec> specs) const
DataFrame DataFrameGrouped::agg(std::initializer_list<DataFrame::GroupSpec> specs) const
```

## What It Does

Collapses the grouped handle to **one row per group**, computing the requested
aggregations from `GroupSpec`.

Each `GroupSpec` provides:

- `output`: output feature name; may be empty for auto-naming
- `feature`: source feature to aggregate; may be empty only for `GroupOp::Count`
- `op`: grouped operation such as `Count`, `Ndistinct`, `Sum`, `Mean`, `Median`,
  `Min`, `Max`, `Std`, `Var`, or `Mode`

This is the most expressive grouped terminal. Use it when you want mixed operations,
custom output names, or explicit row-count columns beside other aggregates.

- Non-count operations require a source `feature`.
- Output feature names must be unique after inference; duplicates are rejected.
- `agg(...)` is the right surface when you want row count explicitly beside other
  aggregates. For example:
  `{"n", "", GroupOp::Count}` and `{"avg_amount", "amount", GroupOp::Mean}`.
- Group keys always lead the result. Aggregated outputs follow them, in the order
  their `GroupSpec` entries were given.
- `GroupOp::Mode` (and every other tie-sensitive grouped op) breaks ties by
  first-occurrence order within the group, not alphabetically or numerically.
- Today only `GroupLayout::Flat` is supported.

## Parameters

**specs** (`pluss::RangeView<GroupSpec>` / `initializer_list<GroupSpec>`)

One or more grouped aggregation specs.

## Returns

`DataFrame`
    One output row per group. Group key columns appear first, followed by one
    output column per `GroupSpec`.

## Practical Examples

### Example 1

Mixed operations in one grouped pass.

<!-- example: table/reference/dataframe_group/agg_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto loans = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "South", "South"}))},
      {"amount", Shelf(pluss::make_series({100.0, 250.0, 80.0, 120.0}))},
      {"status", Shelf(pluss::make_note({"good", "good", "bad", "good"}))},
  });

  auto out = loans.group({.dropnull = true})
                  .by({"region"})
                  .agg({
                      {"loans", "", DataFrame::GroupOp::Count},
                      {"amount_sum", "amount", DataFrame::GroupOp::Sum},
                      {"amount_mean", "amount", DataFrame::GroupOp::Mean},
                      {"status_mode", "status", DataFrame::GroupOp::Mode},
                  });
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================================================
     | region  loans  amount_sum  amount_mean  status_mode
----------------------------------------------------------
0    | North   2      350         175          good       
1    | South   2      200         100          bad        
----------------------------------------------------------
[2 cs x 5 feat]
```
<!-- /example -->

### Example 2

Let output names be inferred.

<!-- example: table/reference/dataframe_group/agg_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto loans = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "South", "South"}))},
      {"amount", Shelf(pluss::make_series({100.0, 250.0, 80.0, 120.0}))},
      {"status", Shelf(pluss::make_note({"good", "good", "bad", "good"}))},
  });
  auto out = loans.group()
                  .by({"region"})
                  .agg({
                      {"", "amount", DataFrame::GroupOp::Min},
                      {"", "amount", DataFrame::GroupOp::Max},
                  });
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================================
     | region  amount_min  amount_max
-------------------------------------
0    | North   100         250       
1    | South   80          120       
-------------------------------------
[2 cs x 3 feat]
```
<!-- /example -->

### Example 3

Aggregate by case-label levels.

<!-- example: table/reference/dataframe_group/agg_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto indexed = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "South", "South"}))},
      {"year", Shelf(pluss::make_series({2023.0, 2024.0, 2023.0, 2024.0}))},
      {"amount", Shelf(pluss::make_series({100.0, 250.0, 80.0, 120.0}))},
  }).labels().set({"region", "year"});

  auto out = indexed.group()
                    .by(DataFrame::LabelGroup{.names = {"region", "year"}})
                    .agg({
                        {"amount_sum", "amount", DataFrame::GroupOp::Sum},
                    });
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===============================
     | region  year  amount_sum
-------------------------------
0    | North   2023  100       
1    | North   2024  250       
2    | South   2023  80        
3    | South   2024  120       
-------------------------------
[4 cs x 3 feat]
```
<!-- /example -->

## See Also

- [`DataFrameGrouped::transform`](transform.md): same grouped reductions, but
  broadcast back to row space instead of collapsing groups.
- [`DataFrameGrouped::count`](count.md): a convenience grouped terminal when explicit
  specs are unnecessary.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="by.html">
    <span class="label">Previous</span>
    <span class="title">by</span>
  </a>
  <a class="next-link" href="transform.html">
    <span class="label">Next</span>
    <span class="title">transform</span>
  </a>
</div>

