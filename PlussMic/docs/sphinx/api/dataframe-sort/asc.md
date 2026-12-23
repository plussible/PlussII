<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3f67d0c895fe -->

# DataFrameSortBuilder::asc

[Back to DataFrameSortBuilder API Reference](../../dataframe_sort_accessor_api_reference)

## Signature

```cpp
DataFrameSortBuilder DataFrameSortBuilder::asc() const
```

## What It Does

Marks the **active key** — the most recently added key via
[`by(...)`](by.md) or [`then(...)`](then.md) — as ascending.

```{important} asc() mutates only the active key, not the whole plan
Calling `.asc()` after `.by("a").then("b")` changes only `"b"`'s direction;
`"a"` keeps whatever direction it already had. Call `.asc()`/`.desc()`
immediately after the key you mean to change, before adding the next one.
```

- See the important callout above.
- Requires an active key to exist — call `.by(...)`/`.then(...)` first.
- `sort()`'s own `ascending` parameter already defaults every key to
  ascending; `asc()` is mainly useful to reverse a prior `.desc()` on the
  active key, or when `sort(false)` set a descending default that this
  specific key should override back to ascending.

## Parameters

`None`

## Returns

`DataFrameSortBuilder`
    A new builder with the active key's direction set to ascending.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Set the primary key explicitly to ascending (the default direction already, shown here for symmetry with [`desc()`](desc.md)).

<!-- example: table/reference/dataframe_sort/asc_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0, 200.0}))},
  });

  auto out = df.sort().by("sales").asc().yield();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | city   sales
-------------------
2    | Accra  90   
1    | Accra  100  
0    | Tema   120  
3    | Tema   200  
-------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_sort/asc_2.cpp -->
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
    auto out = bad.sort().by("sales").asc().yield();
  } catch (const pluss::Error& e) {
    std::cout << "asc: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
asc: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_sort/asc_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({200.0, 90.0, 100.0, 120.0}))},
  });

  auto out = df.sort().by("sales").asc().yield();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | city   sales
-------------------
1    | Accra  90   
2    | Accra  100  
3    | Tema   120  
0    | Tema   200  
-------------------
[4 cs x 2 feat]
```
<!-- /example -->

## See Also

- [`DataFrameSortBuilder::desc`](desc.md): the opposite direction.
- [`DataFrameSortBuilder::nulls_first`](nulls_first.md) /
  [`nulls_last()`](nulls_last.md): the companion null-placement mutators.
- [`DataFrame::sort`](../dataframe/sort.md): the entry point this builder is
  reached from, whose `ascending` parameter sets every key's default.

<div class="pluss-inline-prev-next">
  <a class="next-link" href="by.html">
    <span class="label">Next</span>
    <span class="title">by</span>
  </a>
</div>

