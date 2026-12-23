<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9bef388a5453 -->

# DataFrameSortBuilder::order

[Back to DataFrameSortBuilder API Reference](../../dataframe_sort_accessor_api_reference)

## Signature

```cpp
Shelf DataFrameSortBuilder::order() const
```

## What It Does

Executes the plan and materializes it as a `Shelf` of `Int64` **row
positions** — the reusable permutation artifact, rather than the sorted
frame itself. Feeding this into [`DataFrame::take`](../dataframe/take.md)
(on the same frame, or any other frame/shelf that shares its row
alignment) reproduces the sorted order.

```{important} A terminal method — this is where unknown-feature validation actually fires
Like [`yield()`](yield.md)/[`head()`](head.md)/[`tail()`](tail.md), calling
`order()` is what actually executes the plan — an unknown feature name
supplied to an earlier `.by(...)`/`.then(...)` call only throws here. See
[`by()`](by.md)'s own edge-case example.
```

- See the important callout above.
- The result's own case labels are the source positions in sorted order —
  the same convention `take()` itself follows.

## Parameters

`None`

## Returns

`Shelf`
    An `Int64` `Series`-kind shelf of row positions, in sorted order.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Materialize the permutation, then apply it via [`take()`](../dataframe/take.md) — useful when several aligned objects need the exact same ordering.

<!-- example: table/reference/dataframe_sort/order_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0, 200.0}))},
  });

  auto ord = df.sort().by("sales").desc().order();
  std::cout << ord; std::cout << "\n";

  auto taken = df.take(ord);
  std::cout << "take(order()):\n" << taken;
  return 0;
}
```

Output

```text
0  3
1  0
2  1
3  2
ptype: Series

take(order()):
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

<!-- example: table/reference/dataframe_sort/order_2.cpp -->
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
    auto ord = bad.sort().by("sales").desc().order();
  } catch (const pluss::Error& e) {
    std::cout << "order: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
order: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_sort/order_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({200.0, 90.0, 100.0, 120.0}))},
  });

  auto ord = df.sort().by("sales").desc().order();
  std::cout << ord; std::cout << "\n";

  auto taken = df.take(ord);
  std::cout << "take(order()):\n" << taken;
  return 0;
}
```

Output

```text
0  0
1  3
2  2
3  1
ptype: Series

take(order()):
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

- [`DataFrameSortBuilder::yield`](yield.md): executes and returns the
  sorted frame directly, when you don't need the raw permutation.
- [`DataFrame::take`](../dataframe/take.md): the row-selection primitive
  this permutation feeds into.
- [`DataFrame::sort`](../dataframe/sort.md): the entry point this builder is
  reached from.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nulls_last.html">
    <span class="label">Previous</span>
    <span class="title">nulls_last</span>
  </a>
  <a class="next-link" href="tail.html">
    <span class="label">Next</span>
    <span class="title">tail</span>
  </a>
</div>

