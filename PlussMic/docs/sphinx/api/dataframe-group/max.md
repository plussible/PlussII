<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 413beeea0a2e -->

# DataFrameGrouped::max

[Back to DataFrameGroupBuilder API Reference](../../dataframe_group_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameGrouped::max() const
DataFrame DataFrameGrouped::max(std::string_view feature) const
DataFrame DataFrameGrouped::max(std::initializer_list<std::string_view> features) const
DataFrame DataFrameGrouped::max(pluss::RangeView<std::string_view> features) const
```

## What It Does

Computes per-group maximum for each non-key value feature — the grouped convenience
terminal equivalent to calling [`agg()`](agg.md) with a `GroupOp::Max` spec for every
remaining value feature.

When you pass one or more feature names, `max(...)` only aggregates those selected
value features instead of every remaining non-key value feature.

- A group where the value feature is entirely null has a null maximum, not `0`.
- Works on any numeric value feature; comparing non-numeric features throws, same as
  [`agg()`](agg.md) with `GroupOp::Max`.

## Parameters

**feature** / **features** (`std::string_view` / `initializer_list<string_view>` /
`pluss::RangeView<string_view>`, optional)

Select one or more non-key value features to max-reduce. Omit them to reduce every
remaining non-key value feature on the current frame.

## Returns

`DataFrame`
    One row per group. The group key column(s) come first, followed by one
    `{feature}_max` column per non-key value feature.

## Practical Examples

### Example 1

Largest loan amount per region.

<!-- example: table/reference/dataframe_group/max_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto loans = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "South", "South"}))},
      {"amount", Shelf(pluss::make_series({100.0, 250.0, 80.0, 120.0}))},
  });

  auto out = loans.features({"region", "amount"})
                 .group()
                 .by({"region"})
                 .max();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | region  amount_max
-------------------------
0    | North   250       
1    | South   120       
-------------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 2

Max only one selected feature on a wider value side.

<!-- example: table/reference/dataframe_group/max_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto wide = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "South", "South"}))},
      {"amount", Shelf(pluss::make_series({100.0, 250.0, 80.0, 120.0}))},
      {"units", Shelf(pluss::make_series({5.0, 1.0, 3.0, 4.0}))},
  });

  auto out2 = wide.group().by({"region"}).max({"units"});
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
========================
     | region  units_max
------------------------
0    | North   5        
1    | South   4        
------------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_group/max_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto loans = DataFrame({
      {"region", Shelf(pluss::make_note({"South", "South", "North", "North"}))},
      {"amount", Shelf(pluss::make_series({120.0, 80.0, 250.0, 100.0}))},
  });

  auto out = loans.features({"region", "amount"})
                 .group()
                 .by({"region"})
                 .max();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | region  amount_max
-------------------------
0    | South   120       
1    | North   250       
-------------------------
[2 cs x 2 feat]
```
<!-- /example -->

## See Also

- [`DataFrameGrouped::min`](min.md)
- [`DataFrameGrouped::agg`](agg.md)

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="min.html">
    <span class="label">Previous</span>
    <span class="title">min</span>
  </a>
  <a class="next-link" href="std.html">
    <span class="label">Next</span>
    <span class="title">std</span>
  </a>
</div>

