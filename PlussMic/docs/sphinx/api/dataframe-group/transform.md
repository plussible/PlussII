<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: da86784dfe58 -->

# DataFrameGrouped::transform

[Back to DataFrameGroupBuilder API Reference](../../dataframe_group_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameGrouped::transform(pluss::RangeView<DataFrame::GroupSpec> specs) const
DataFrame DataFrameGrouped::transform(std::initializer_list<DataFrame::GroupSpec> specs) const
```

## What It Does

Computes grouped reductions, then **broadcasts the result back to every row in the
original group** instead of collapsing to one row per group.

This is the grouped "decorate each row with a group statistic" surface. Common uses:

- add region mean amount to every row in that region
- add per-customer transaction count to each transaction
- add within-group max/min/spread signals before later row-wise logic

- `transform(...)` returns only the broadcasted grouped features, not the key columns
  and not the original source columns.
- Case order is preserved exactly. This is what makes it suitable for downstream
  row-wise feature engineering.
- Like `agg(...)`, non-count operations require a source `feature`.

## Parameters

**specs** (`pluss::RangeView<GroupSpec>` / `initializer_list<GroupSpec>`)

One or more grouped reduction specs, using the same `GroupSpec` contract as
[`agg()`](agg.md).

## Returns

`DataFrame`
    A frame with the same case count and case labels as the source, containing only
    the broadcasted grouped output features.

## Practical Examples

### Example 1

Attach per-city mean amount to every original row.

<!-- example: table/reference/dataframe_group/transform_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"amount", Shelf(pluss::make_series({100.0, 80.0, 50.0, 40.0}))},
  });

  auto city_mean = sales.group()
                        .by({"city"})
                        .transform({
                            {"amount_mean", "amount", DataFrame::GroupOp::Mean},
                        });
  std::cout << city_mean; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
     | amount_mean
------------------
0    | 90         
1    | 90         
2    | 45         
3    | 45         
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

Broadcast several grouped signals at once.

<!-- example: table/reference/dataframe_group/transform_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"amount", Shelf(pluss::make_series({100.0, 80.0, 50.0, 40.0}))},
  });
  auto stats = sales.group()
                    .by({"city"})
                    .transform({
                        {"amount_mean", "amount", DataFrame::GroupOp::Mean},
                        {"amount_max", "amount", DataFrame::GroupOp::Max},
                        {"n", "", DataFrame::GroupOp::Count},
                    });
  std::cout << stats; std::cout << "\n";
  return 0;
}
```

Output

```text
====================================
     | amount_mean  amount_max  n   
------------------------------------
0    | 90           100         2   
1    | 90           100         2   
2    | 45           50          2   
3    | 45           50          2   
------------------------------------
[4 cs x 3 feat]
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_group/transform_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"city", Shelf(pluss::make_note({"Tema", "Tema", "Accra", "Accra"}))},
      {"amount", Shelf(pluss::make_series({40.0, 50.0, 80.0, 100.0}))},
  });

  auto city_mean = sales.group()
                        .by({"city"})
                        .transform({
                            {"amount_mean", "amount", DataFrame::GroupOp::Mean},
                        });
  std::cout << city_mean; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
     | amount_mean
------------------
0    | 45         
1    | 45         
2    | 90         
3    | 90         
------------------
[4 cs x 1 feat]
```
<!-- /example -->

## See Also

- [`DataFrameGrouped::agg`](agg.md): one row per group instead of row-space
  broadcast.
- [`DataFrame::join`](../dataframe/join.md): if you want to combine the broadcasted
  result explicitly with another frame afterwards.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="agg.html">
    <span class="label">Previous</span>
    <span class="title">agg</span>
  </a>
  <a class="next-link" href="filter.html">
    <span class="label">Next</span>
    <span class="title">filter</span>
  </a>
</div>

