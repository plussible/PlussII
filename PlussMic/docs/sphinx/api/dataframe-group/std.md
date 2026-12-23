<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d117a1f13867 -->

# DataFrameGrouped::std

[Back to DataFrameGroupBuilder API Reference](../../dataframe_group_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameGrouped::std() const
DataFrame DataFrameGrouped::std(std::string_view feature) const
DataFrame DataFrameGrouped::std(std::initializer_list<std::string_view> features) const
DataFrame DataFrameGrouped::std(pluss::RangeView<std::string_view> features) const
```

## What It Does

Computes grouped sample standard deviation (`n - 1` denominator) for each non-key
value feature — the grouped convenience terminal equivalent to calling
[`agg()`](agg.md) with a `GroupOp::Std` spec for every remaining value feature. A
group needs at least **two** observed values to produce a defined standard
deviation; a group with one observed value gives `NaN` (0 divided by 0), not `0`, and a group
with none gives `NULL`.

When you pass one or more feature names, `std(...)` only aggregates those selected
value features instead of every remaining non-key value feature.

- This is the grouped dispersion companion to [`mean()`](mean.md).
- A group with one observed value is `NaN` in the result; a group with none is
  `NULL`.
- Use it only on value features where standard deviation is meaningful (numeric,
  additive quantities).

## Parameters

**feature** / **features** (`std::string_view` / `initializer_list<string_view>` /
`pluss::RangeView<string_view>`, optional)

Select one or more non-key value features to standardize by group. Omit them to reduce
every remaining non-key value feature on the current frame.

## Returns

`DataFrame`
    One row per group. The group key column(s) come first, followed by one
    `{feature}_std` column per non-key value feature.

## Practical Examples

### Example 1

One region with three observations, one with a single observation.

<!-- example: table/reference/dataframe_group/std_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto loans = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "North", "South"}))},
      {"amount", Shelf(pluss::make_series({10.0, 20.0, 30.0, 50.0}))},
  });
  std::cout << loans; std::cout << "\n";

  auto out = loans.features({"region", "amount"})
                 .group()
                 .by({"region"})
                 .std();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
     | region  amount
---------------------
0    | North   10    
1    | North   20    
2    | North   30    
3    | South   50    
---------------------
[4 cs x 2 feat]
=========================
     | region  amount_std
-------------------------
0    | North   10        
1    | South   NaN       
-------------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 2

Standard deviation only for one selected feature.

<!-- example: table/reference/dataframe_group/std_2.cpp -->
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

  auto out2 = wide.group().by({"region"}).std({"units"});
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
========================
     | region  units_std
------------------------
0    | North   2        
1    | South   NaN      
------------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_group/std_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto loans = DataFrame({
      {"region", Shelf(pluss::make_note({"South", "North", "North", "North"}))},
      {"amount", Shelf(pluss::make_series({50.0, 30.0, 20.0, 10.0}))},
  });
  std::cout << loans; std::cout << "\n";

  auto out = loans.features({"region", "amount"})
                 .group()
                 .by({"region"})
                 .std();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
     | region  amount
---------------------
0    | South   50    
1    | North   30    
2    | North   20    
3    | North   10    
---------------------
[4 cs x 2 feat]
=========================
     | region  amount_std
-------------------------
0    | South   NaN       
1    | North   10        
-------------------------
[2 cs x 2 feat]
```
<!-- /example -->

## See Also

- [`DataFrameGrouped::var`](var.md)
- [`DataFrameGrouped::mean`](mean.md)

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="max.html">
    <span class="label">Previous</span>
    <span class="title">max</span>
  </a>
  <a class="next-link" href="var.html">
    <span class="label">Next</span>
    <span class="title">var</span>
  </a>
</div>

