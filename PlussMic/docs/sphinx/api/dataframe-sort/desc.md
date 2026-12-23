<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2e0d46beb1e5 -->

# DataFrameSortBuilder::desc

[Back to DataFrameSortBuilder API Reference](../../dataframe_sort_accessor_api_reference)

## Signature

```cpp
DataFrameSortBuilder DataFrameSortBuilder::desc() const
```

## What It Does

Marks the **active key** — the most recently added key via
[`by(...)`](by.md) or [`then(...)`](then.md) — as descending.

```{important} desc() mutates only the active key, not the whole plan
Same scoping as [`asc()`](asc.md) — see that page's own important callout.
Call `.then(...)` before `.desc()` when you want the newly-appended
tie-break key to be the one flipped, not the primary key.
```

- See the important callout above.
- Requires an active key to exist — call `.by(...)`/`.then(...)` first.
- Equivalent to supplying an `ArrangeSpec{feature, /*ascending=*/false, ...}`
  directly to `by()`/`then()`, just expressed as a follow-up mutation.

## Parameters

`None`

## Returns

`DataFrameSortBuilder`
    A new builder with the active key's direction set to descending.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Sort by `"sales"` descending.

<!-- example: table/reference/dataframe_sort/desc_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0, 200.0}))},
  });

  auto out = df.sort().by("sales").desc().yield();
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

<!-- example: table/reference/dataframe_sort/desc_2.cpp -->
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
    auto out = bad.sort().by("sales").desc().yield();
  } catch (const pluss::Error& e) {
    std::cout << "desc: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
desc: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_sort/desc_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({200.0, 90.0, 100.0, 120.0}))},
  });

  auto out = df.sort().by("sales").desc().yield();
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

- [`DataFrameSortBuilder::asc`](asc.md): the opposite direction.
- [`DataFrameSortBuilder::then`](then.md): append a new key before flipping
  its direction, per the important callout above.
- [`DataFrame::sort`](../dataframe/sort.md): the entry point this builder is
  reached from.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="by.html">
    <span class="label">Previous</span>
    <span class="title">by</span>
  </a>
  <a class="next-link" href="head.html">
    <span class="label">Next</span>
    <span class="title">head</span>
  </a>
</div>

