<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5eb86fdf4cfb -->

# DataFrameGrouped::mean

[Back to DataFrameGroupBuilder API Reference](../../dataframe_group_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameGrouped::mean() const
DataFrame DataFrameGrouped::mean(std::string_view feature) const
DataFrame DataFrameGrouped::mean(std::initializer_list<std::string_view> features) const
DataFrame DataFrameGrouped::mean(pluss::RangeView<std::string_view> features) const
```

## What It Does

Computes group-wise arithmetic mean for each non-key value feature — the grouped
convenience terminal equivalent to calling [`agg()`](agg.md) with a `GroupOp::Mean`
spec for every remaining value feature.

When you pass one or more feature names, `mean(...)` only aggregates those selected
value features instead of every remaining non-key value feature.

- The convenience terminal is best when all remaining value features should take the
  same grouped operation.
- Passing `mean({"amount"})` or `mean("amount")` is the targeted form when you only
  want a subset of the value side.
- If you need one mean and one count in the same output, use [`agg()`](agg.md)
  instead.
- A group where the value feature is entirely null means to null, not `0`.

## Parameters

**feature** / **features** (`std::string_view` / `initializer_list<string_view>` /
`pluss::RangeView<string_view>`, optional)

Select one or more non-key value features to average. Omit them to average every
remaining non-key value feature on the current frame.

## Returns

`DataFrame`
    One row per group. The group key column(s) come first, followed by one
    `{feature}_mean` column per non-key value feature.

## Practical Examples

### Example 1

Mean of both remaining value features per city.

<!-- example: table/reference/dataframe_group/mean_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"amount", Shelf(pluss::make_series({100.0, 80.0, 50.0, 40.0}))},
      {"units", Shelf(pluss::make_series({2.0, 1.0, 3.0, 1.0}))},
  });

  auto out = sales.features({"city", "amount", "units"})
                 .group()
                 .by({"city"})
                 .mean();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================================
     | city   amount_mean  units_mean
-------------------------------------
0    | Accra  90           1.5       
1    | Tema   45           2         
-------------------------------------
[2 cs x 3 feat]
```
<!-- /example -->

### Example 2

Average only one selected value feature.

<!-- example: table/reference/dataframe_group/mean_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"amount", Shelf(pluss::make_series({100.0, 80.0, 50.0, 40.0}))},
      {"units", Shelf(pluss::make_series({2.0, 1.0, 3.0, 1.0}))},
  });
  auto out2 = sales.group()
                  .by({"city"})
                  .mean({"amount"});
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | city   amount_mean
-------------------------
0    | Accra  90         
1    | Tema   45         
-------------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_group/mean_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"city", Shelf(pluss::make_note({"Tema", "Tema", "Accra", "Accra"}))},
      {"amount", Shelf(pluss::make_series({40.0, 50.0, 80.0, 100.0}))},
      {"units", Shelf(pluss::make_series({1.0, 3.0, 1.0, 2.0}))},
  });

  auto out = sales.features({"city", "amount", "units"})
                 .group()
                 .by({"city"})
                 .mean();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================================
     | city   amount_mean  units_mean
-------------------------------------
0    | Tema   45           2         
1    | Accra  90           1.5       
-------------------------------------
[2 cs x 3 feat]
```
<!-- /example -->

## See Also

- [`DataFrameGrouped::median`](median.md)
- [`DataFrameGrouped::sum`](sum.md)

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sum.html">
    <span class="label">Previous</span>
    <span class="title">sum</span>
  </a>
  <a class="next-link" href="median.html">
    <span class="label">Next</span>
    <span class="title">median</span>
  </a>
</div>

