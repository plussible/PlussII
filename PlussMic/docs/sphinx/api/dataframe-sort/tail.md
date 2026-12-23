<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ce526e846533 -->

# DataFrameSortBuilder::tail

[Back to DataFrameSortBuilder API Reference](../../dataframe_sort_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameSortBuilder::tail(std::int64_t n) const
```

## What It Does

Executes the plan and returns only the bottom-ranked `n` rows — the mirror
image of [`head(n)`](head.md).

```{important} A terminal method — unknown-feature validation fires here
Same as [`yield()`](yield.md)/[`order()`](order.md)/[`head()`](head.md) —
calling `tail()` is what actually executes the plan. See [`by()`](by.md)'s
own edge-case example.
```

- See the important callout above.
- `n` must be non-negative.
- `tail(n)` reflects the planned ordering; it is not equivalent to the
  unsorted frame's own trailing rows.

## Parameters

**n** (`std::int64_t`)

How many bottom-ranked rows to return. Must be non-negative.

## Returns

`DataFrame`
    The last `n` rows under the planned ordering.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The two lowest-ranked rows under a `"sales"`-descending plan — i.e. the two smallest `sales` values.

<!-- example: table/reference/dataframe_sort/tail_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0, 200.0}))},
  });

  auto bot2 = df.sort().by("sales").desc().tail(2);
  std::cout << bot2; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | city   sales
-------------------
1    | Accra  100  
2    | Accra  90   
-------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 2

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_sort/tail_2.cpp -->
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
    auto bot2 = bad.sort().by("sales").desc().tail(2);
  } catch (const pluss::Error& e) {
    std::cout << "tail: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tail: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_sort/tail_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({200.0, 90.0, 100.0, 120.0}))},
  });

  auto bot2 = df.sort().by("sales").desc().tail(2);
  std::cout << bot2; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | city   sales
-------------------
2    | Accra  100  
1    | Accra  90   
-------------------
[2 cs x 2 feat]
```
<!-- /example -->

## See Also

- [`DataFrameSortBuilder::head`](head.md): the top-ranked counterpart.
- [`DataFrameSortBuilder::yield`](yield.md): the full sorted frame, with no
  row limit.
- [`DataFrame::sort`](../dataframe/sort.md): the entry point this builder is
  reached from.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="order.html">
    <span class="label">Previous</span>
    <span class="title">order</span>
  </a>
  <a class="next-link" href="then.html">
    <span class="label">Next</span>
    <span class="title">then</span>
  </a>
</div>

