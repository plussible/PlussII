<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8baf039b7674 -->

# DataFrameSortBuilder::nulls_last

[Back to DataFrameSortBuilder API Reference](../../dataframe_sort_accessor_api_reference)

## Signature

```cpp
DataFrameSortBuilder DataFrameSortBuilder::nulls_last() const
```

## What It Does

Moves missing values to the **end** of the result for the active key — the
most recently added key via [`by(...)`](by.md)/[`then(...)`](then.md). This
is also the builder's own default (`nulls_last = true` on
[`DataFrame::sort(...)`](../dataframe/sort.md) unless overridden).

```{important} nulls_last() mutates only the active key
Same scoping rule as [`asc()`](asc.md)/[`desc()`](desc.md) — this changes
only the most recently added key's null placement, not every key in the
plan.
```

- See the important callout above.
- Requires an active key to exist — call `.by(...)`/`.then(...)` first.
- Mainly useful to reverse a prior `.nulls_first()` on the active key, or
  when a builder-level `nulls_last = false` default needs overriding back
  for this specific key.

## Parameters

`None`

## Returns

`DataFrameSortBuilder`
    A new builder with the active key's null placement set to end.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Explicit `nulls_last()` reproduces the builder's default placement — a missing `"sales"` value sorts after every real value.

<!-- example: table/reference/dataframe_sort/nulls_last_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0}),
                       pluss::make_series(std::vector<bool>{true, false, true}))},
  });

  auto out = df.sort().by("sales").nulls_last().yield();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | sales
------------
2    | 90   
0    | 120  
1    | NULL 
------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_sort/nulls_last_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0}),
                       pluss::make_series(std::vector<bool>{true, false, true}))},
  });
  DataFrame bad;
  try {
    auto out = bad.sort().by("sales").nulls_last().yield();
  } catch (const pluss::Error& e) {
    std::cout << "nulls_last: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nulls_last: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_sort/nulls_last_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"sales", Shelf(pluss::make_series({90.0, 100.0, 120.0}),
                       pluss::make_series(std::vector<bool>{true, false, true}))},
  });

  auto out = df.sort().by("sales").nulls_last().yield();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | sales
------------
0    | 90   
2    | 120  
1    | NULL 
------------
[3 cs x 1 feat]
```
<!-- /example -->

## See Also

- [`DataFrameSortBuilder::nulls_first`](nulls_first.md): the opposite
  placement.
- [`DataFrameSortBuilder::by`](by.md): supplies the key this method mutates.
- [`DataFrame::sort`](../dataframe/sort.md): the entry point this builder is
  reached from, whose `nulls_last` parameter sets every key's default.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nulls_first.html">
    <span class="label">Previous</span>
    <span class="title">nulls_first</span>
  </a>
  <a class="next-link" href="order.html">
    <span class="label">Next</span>
    <span class="title">order</span>
  </a>
</div>

