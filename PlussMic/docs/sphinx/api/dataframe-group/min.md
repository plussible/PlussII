<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e80a8e1df68b -->

# DataFrameGrouped::min

[Back to DataFrameGroupBuilder API Reference](../../dataframe_group_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameGrouped::min() const
DataFrame DataFrameGrouped::min(std::string_view feature) const
DataFrame DataFrameGrouped::min(std::initializer_list<std::string_view> features) const
DataFrame DataFrameGrouped::min(pluss::RangeView<std::string_view> features) const
```

## What It Does

Computes per-group minimum for each non-key value feature — the grouped convenience
terminal equivalent to calling [`agg()`](agg.md) with a `GroupOp::Min` spec for every
remaining value feature.

When you pass one or more feature names, `min(...)` only aggregates those selected
value features instead of every remaining non-key value feature.

- A group where the value feature is entirely null has a null minimum, not `0`.
- Works on any numeric value feature; comparing non-numeric features throws, same as
  [`agg()`](agg.md) with `GroupOp::Min`.

## Parameters

**feature** / **features** (`std::string_view` / `initializer_list<string_view>` /
`pluss::RangeView<string_view>`, optional)

Select one or more non-key value features to min-reduce. Omit them to reduce every
remaining non-key value feature on the current frame.

## Returns

`DataFrame`
    One row per group. The group key column(s) come first, followed by one
    `{feature}_min` column per non-key value feature.

## Practical Examples

### Example 1

Smallest loan amount per region.

<!-- example: table/reference/dataframe_group/min_1.cpp -->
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
                 .min();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | region  amount_min
-------------------------
0    | North   100       
1    | South   80        
-------------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 2

Min only one selected feature on a wider value side.

<!-- example: table/reference/dataframe_group/min_2.cpp -->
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

  auto out2 = wide.group().by({"region"}).min({"units"});
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
========================
     | region  units_min
------------------------
0    | North   1        
1    | South   3        
------------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_group/min_3.cpp -->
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
                 .min();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | region  amount_min
-------------------------
0    | South   80        
1    | North   100       
-------------------------
[2 cs x 2 feat]
```
<!-- /example -->

## See Also

- [`DataFrameGrouped::max`](max.md)
- [`DataFrameGrouped::agg`](agg.md)

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="median.html">
    <span class="label">Previous</span>
    <span class="title">median</span>
  </a>
  <a class="next-link" href="max.html">
    <span class="label">Next</span>
    <span class="title">max</span>
  </a>
</div>

