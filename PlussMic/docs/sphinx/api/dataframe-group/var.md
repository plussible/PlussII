<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2efc5ad69748 -->

# DataFrameGrouped::var

[Back to DataFrameGroupBuilder API Reference](../../dataframe_group_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameGrouped::var() const
DataFrame DataFrameGrouped::var(std::string_view feature) const
DataFrame DataFrameGrouped::var(std::initializer_list<std::string_view> features) const
DataFrame DataFrameGrouped::var(pluss::RangeView<std::string_view> features) const
```

## What It Does

Computes grouped sample variance (`n - 1` denominator) for each non-key value
feature — the grouped convenience terminal equivalent to calling [`agg()`](agg.md)
with a `GroupOp::Var` spec for every remaining value feature. Like [`std()`](std.md),
a group needs at least **two** observed values to produce a defined variance. A
group with one observed value gives `NaN` (0 divided by 0), not `0`, and a group with none
gives `NULL`.

When you pass one or more feature names, `var(...)` only aggregates those selected
value features instead of every remaining non-key value feature.

- `var()` and `std()` are related by `std = sqrt(var)`; a group with one observed
  value gives `NaN` in both, and a group with none gives `NULL`.
- Use it only on value features where variance is meaningful (numeric, additive
  quantities).

## Parameters

**feature** / **features** (`std::string_view` / `initializer_list<string_view>` /
`pluss::RangeView<string_view>`, optional)

Select one or more non-key value features to variance-reduce. Omit them to reduce every
remaining non-key value feature on the current frame.

## Returns

`DataFrame`
    One row per group. The group key column(s) come first, followed by one
    `{feature}_var` column per non-key value feature.

## Practical Examples

### Example 1

One region with three observations, one with a single observation.

<!-- example: table/reference/dataframe_group/var_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto loans = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "North", "South"}))},
      {"amount", Shelf(pluss::make_series({10.0, 20.0, 30.0, 50.0}))},
  });

  auto out = loans.features({"region", "amount"})
                 .group()
                 .by({"region"})
                 .var();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | region  amount_var
-------------------------
0    | North   100       
1    | South   NaN       
-------------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 2

Variance only for one selected feature.

<!-- example: table/reference/dataframe_group/var_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto wide = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "North", "South"}))},
      {"amount", Shelf(pluss::make_series({10.0, 20.0, 30.0, 50.0}))},
      {"units", Shelf(pluss::make_series({1.0, 3.0, 5.0, 7.0}))},
  });

  auto out2 = wide.group().by({"region"}).var({"units"});
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
========================
     | region  units_var
------------------------
0    | North   4        
1    | South   NaN      
------------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_group/var_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto loans = DataFrame({
      {"region", Shelf(pluss::make_note({"South", "North", "North", "North"}))},
      {"amount", Shelf(pluss::make_series({50.0, 30.0, 20.0, 10.0}))},
  });

  auto out = loans.features({"region", "amount"})
                 .group()
                 .by({"region"})
                 .var();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | region  amount_var
-------------------------
0    | South   NaN       
1    | North   100       
-------------------------
[2 cs x 2 feat]
```
<!-- /example -->

## See Also

- [`DataFrameGrouped::std`](std.md)
- [`DataFrameGrouped::agg`](agg.md)

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="std.html">
    <span class="label">Previous</span>
    <span class="title">std</span>
  </a>
  <a class="next-link" href="mode.html">
    <span class="label">Next</span>
    <span class="title">mode</span>
  </a>
</div>

