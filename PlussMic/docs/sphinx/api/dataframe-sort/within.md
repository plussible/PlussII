<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e1d3ba0fdcbc -->

# DataFrameSortBuilder::within

[Back to DataFrameSortBuilder API Reference](../../dataframe_sort_accessor_api_reference)

## Signature

```cpp
DataFrameSortBuilder DataFrameSortBuilder::within(std::string_view feature) const
DataFrameSortBuilder DataFrameSortBuilder::within(std::initializer_list<std::string_view> features) const
DataFrameSortBuilder DataFrameSortBuilder::within(pluss::RangeView<std::string_view> features) const
```

## What It Does

Adds grouping key(s) that partition the frame **before** the
[`by(...)`](by.md) value keys are applied — rows are only ever reordered
*within* a group, never across group boundaries. Groups themselves keep
their first-seen relative order in the source frame; only the row order
inside each group changes.

```{important} within() only partitions — it doesn't sort by itself
`within(...)` alone defines no value ordering; pair it with
[`by(...)`](by.md) for the actual sort key(s) applied inside each group.
```

- See the important callout above.
- Group order is taken from the source frame's first occurrence of each
  distinct group value, not sorted alphabetically or by any other criterion.
- Can be combined with [`then(...)`](then.md) for multi-key tie-breaking
  inside each group, exactly as without `within(...)`.
- `within(...)` validates its feature names immediately because the partition itself
  must be resolved before any later terminal can run.

## Parameters

**feature** / **features**

One or more feature names to group by, in priority order. Any feature
kind works; groups are compared by value.

## Returns

`DataFrameSortBuilder`
    A new builder with the group partition set. The value-key plan (set via
    `by()`/`then()`) is unaffected and still required for an actual sort.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Partition by `"city"`, then sort each city's rows by `"sales"` descending — city groups stay in first-seen order (`"Tema"` appears first at row `0`), but rows *within* each city are reordered.

<!-- example: table/reference/dataframe_sort/within_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0, 200.0}))},
  });

  auto out = df.sort().within({"city"}).by("sales").desc().yield();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | city   sales
-------------------
3    | Tema   200  
0    | Tema   120  
1    | Accra  100  
2    | Accra  90   
-------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_sort/within_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0, 200.0}))},
  });
  DataFrame bad;
  try {
    auto out = bad.sort().within({"city"}).by("sales").desc().yield();
  } catch (const pluss::Error& e) {
    std::cout << "within: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
within: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_sort/within_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({200.0, 90.0, 100.0, 120.0}))},
  });

  auto out = df.sort().within({"city"}).by("sales").desc().yield();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | city   sales
-------------------
0    | Tema   200  
3    | Tema   120  
2    | Accra  100  
1    | Accra  90   
-------------------
[4 cs x 2 feat]
```
<!-- /example -->

## See Also

- [`DataFrameSortBuilder::by`](by.md): supplies the value key(s) applied
  inside each group.
- [`DataFrame::sort`](../dataframe/sort.md): the entry point this builder is
  reached from.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="then.html">
    <span class="label">Previous</span>
    <span class="title">then</span>
  </a>
  <a class="next-link" href="yield.html">
    <span class="label">Next</span>
    <span class="title">yield</span>
  </a>
</div>

