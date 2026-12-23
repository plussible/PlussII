<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 91b7473271be -->

# DataFrameGrouped::sum

[Back to DataFrameGroupBuilder API Reference](../../dataframe_group_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameGrouped::sum() const
DataFrame DataFrameGrouped::sum(std::string_view feature) const
DataFrame DataFrameGrouped::sum(std::initializer_list<std::string_view> features) const
DataFrame DataFrameGrouped::sum(pluss::RangeView<std::string_view> features) const
```

## What It Does

Sums each non-key value feature within each group — the grouped convenience terminal
equivalent to calling [`agg()`](agg.md) with a `GroupOp::Sum` spec for every
remaining value feature.

When you pass one or more feature names, `sum(...)` only aggregates those selected
value features instead of every remaining non-key value feature.

- Intended for additive value features; summing non-numeric features throws, the
  same as [`agg()`](agg.md) with `GroupOp::Sum`.
- Equivalent in spirit to `agg({{"", "amount", GroupOp::Sum}, ...})`, but with
  automatic spec generation (and automatic `{feature}_sum` naming) for every current
  value feature.
- A group where the value feature is entirely null sums to null, not `0`.

## Parameters

**feature** / **features** (`std::string_view` / `initializer_list<string_view>` /
`pluss::RangeView<string_view>`, optional)

Select one or more non-key value features to sum. Omit them to aggregate every
remaining non-key value feature on the current frame.

## Returns

`DataFrame`
    One row per group. The group key column(s) come first, followed by one
    `{feature}_sum` column per non-key value feature.

## Practical Examples

### Example 1

Sum both remaining value features per city.

<!-- example: table/reference/dataframe_group/sum_1.cpp -->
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
                 .sum();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================================
     | city   amount_sum  units_sum
-----------------------------------
0    | Accra  180         3        
1    | Tema   90          4        
-----------------------------------
[2 cs x 3 feat]
```
<!-- /example -->

### Example 2

Sum only one selected feature.

<!-- example: table/reference/dataframe_group/sum_2.cpp -->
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
                  .sum({"amount"});
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
========================
     | city   amount_sum
------------------------
0    | Accra  180       
1    | Tema   90        
------------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_group/sum_3.cpp -->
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
                 .sum();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================================
     | city   amount_sum  units_sum
-----------------------------------
0    | Tema   90          4        
1    | Accra  180         3        
-----------------------------------
[2 cs x 3 feat]
```
<!-- /example -->

## See Also

- [`DataFrameGrouped::mean`](mean.md)
- [`DataFrameGrouped::agg`](agg.md)

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ndistinct.html">
    <span class="label">Previous</span>
    <span class="title">ndistinct</span>
  </a>
  <a class="next-link" href="mean.html">
    <span class="label">Next</span>
    <span class="title">mean</span>
  </a>
</div>

