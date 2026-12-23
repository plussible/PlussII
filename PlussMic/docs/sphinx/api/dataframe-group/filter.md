<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 87987929804f -->

# DataFrameGrouped::filter

[Back to DataFrameGroupBuilder API Reference](../../dataframe_group_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameGrouped::filter(const pluss::Series& keep) const
DataFrame DataFrameGrouped::filter(const Shelf& keep) const
```

## What It Does

Keeps or drops **whole groups** from the original source frame.

This is not row-wise filtering. `keep` is interpreted at the **group level**:
one boolean per group, in grouped order. If a group's slot is `true`, every row in
that group survives. If it is `false`, every row in that group is removed.

- `filter(...)` expects **group count**, not row count.
- The safest pattern is: compute grouped summary from the same grouped handle shape,
  derive a boolean mask from that summary, then pass it to `filter(...)`.
- Returned rows keep their original order and original case labels from the source
  frame — filtering never renumbers or reindexes survivors.
- `sort` in `GroupOptions` affects the order of groups in the summary you likely used
  to build `keep`; that is why the safest mask source is an `agg(...)` call on the
  same grouped handle shape.

## Parameters

**keep** (`Series` or `Shelf`)

A boolean grouped mask with one element per group.

## Returns

`DataFrame`
    A filtered version of the original frame, preserving original row order among
    surviving rows.

## Practical Examples

### Example 1

Keep only regions whose grouped total is above a threshold.

<!-- example: table/reference/dataframe_group/filter_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "South", "South"}))},
      {"amount", Shelf(pluss::make_series({100.0, 250.0, 80.0, 120.0}))},
  });

  auto totals = sales.group()
                    .by({"region"})
                    .agg({
                        {"amount_sum", "amount", DataFrame::GroupOp::Sum},
                    });

  auto keep = totals.features("amount_sum").gt(200.0);
  auto out = sales.group().by({"region"}).filter(keep);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
     | region  amount
---------------------
0    | North   100   
1    | North   250   
---------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 2

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_group/filter_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"region", Shelf(pluss::make_note({"South", "South", "North", "North"}))},
      {"amount", Shelf(pluss::make_series({120.0, 80.0, 250.0, 100.0}))},
  });

  auto totals = sales.group()
                    .by({"region"})
                    .agg({
                        {"amount_sum", "amount", DataFrame::GroupOp::Sum},
                    });

  auto keep = totals.features("amount_sum").gt(200.0);
  auto out = sales.group().by({"region"}).filter(keep);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
     | region  amount
---------------------
2    | North   250   
3    | North   100   
---------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 3

The same call with the first entry moved to the end.

<!-- example: table/reference/dataframe_group/filter_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "South", "South", "North"}))},
      {"amount", Shelf(pluss::make_series({250.0, 80.0, 120.0, 100.0}))},
  });

  auto totals = sales.group()
                    .by({"region"})
                    .agg({
                        {"amount_sum", "amount", DataFrame::GroupOp::Sum},
                    });

  auto keep = totals.features("amount_sum").gt(200.0);
  auto out = sales.group().by({"region"}).filter(keep);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
     | region  amount
---------------------
0    | North   250   
3    | North   100   
---------------------
[2 cs x 2 feat]
```
<!-- /example -->

## See Also

- [`DataFrame::filter`](../dataframe/filter.md): row-wise filtering, not group-wise.
- [`DataFrameGrouped::agg`](agg.md): often used immediately before deriving `keep`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="transform.html">
    <span class="label">Previous</span>
    <span class="title">transform</span>
  </a>
  <a class="next-link" href="count.html">
    <span class="label">Next</span>
    <span class="title">count</span>
  </a>
</div>

