<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8b097d0a101e -->

# DataFrame::sort

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrameSortBuilder DataFrame::sort(bool ascending = true, bool nulls_last = true) const
```

## What It Does

The entry point into the frame's reusable sort-planning workflow. `sort()`
binds the current frame — along with the *default* direction and null
placement every subsequently-added key inherits unless overridden — and
hands back a `DataFrameSortBuilder`.

With several keys, the eventual plan is lexicographic / tuple-based: the first
key is primary, the next key breaks ties within equal first-key values, the next
breaks remaining ties, and so on.

- See the important callouts above — `sort()` alone plans nothing, and
  feature-name validation is deferred to the terminal call.
- `ascending`/`nulls_last` set the *builder's* defaults; any per-key override
  (an explicit `.asc()`/`.desc()`/`.nulls_first()`/`.nulls_last()` call, or an
  `ArrangeSpec` with its own fields set) wins for that key specifically.
- Plain `.by({"a", "b", "c"})` uses one shared default for all three keys.
  Mixed per-key directions require `ArrangeSpec`s or post-`by(...)` mutation
  of the active key.
- With plain key-name overloads, `sort(false).by({"age", "salary", "score"})`
  means all three keys are descending. It is not a per-key
  ascending-list case until you move to `ArrangeSpec`s or active-key mutation.
- Not `noexcept`; `sort()` itself does no validation work — every check is
  deferred to the terminal.

## Parameters

**ascending** (`bool`, default `true`)

The default sort direction every key added via `.by(...)`/`.then(...)`
inherits, unless that key overrides it (e.g. via an `ArrangeSpec`, or a
later `.desc()` call).

**nulls_last** (`bool`, default `true`)

The default null placement every key inherits, unless overridden.

## Returns

`DataFrameSortBuilder`
    A binder for the current frame — call `.by(...)` to start planning value
    keys, `.within(...)` to partition into groups first, then a terminal
    method to execute.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The simplest plan: one key, default ascending direction, executed with `.yield()`.

<!-- example: table/reference/dataframe/sort_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0, 200.0}))},
  });

  auto out = df.sort().by("sales").yield();
  std::cout << out; std::cout << "\n";
  auto out2 = df.sort(false).by("sales").yield();
  std::cout << out2; std::cout << "\n";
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

Several plain feature names all inherit the same builder default.

<!-- example: table/reference/dataframe/sort_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0, 200.0}))},
  });
  auto out3 = df.sort(false).by({"city", "sales"}).yield();
  std::cout << out3; std::cout << "\n";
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

### Example 3

Use `ArrangeSpec`s when different keys need different directions.

<!-- example: table/reference/dataframe/sort_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0, 200.0}))},
  });
  auto out4 = df.sort().by({
      DataFrame::ArrangeSpec{"city", true, true},
      DataFrame::ArrangeSpec{"sales", false, true},
  }).yield();
  std::cout << out4; std::cout << "\n";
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
3    | Tema   200  
0    | Tema   120  
-------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/sort_4.cpp -->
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
    auto out3 = bad.sort(false).by({"city", "sales"}).yield();
  } catch (const pluss::Error& e) {
    std::cout << "sort: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sort: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [DataFrameSortBuilder API Reference](../../dataframe_sort_accessor_api_reference):
  the full method list this builder exposes.
- [`DataFrameSortBuilder::by`](../dataframe-sort/by.md): the method that
  actually starts the key plan.
- [`DataFrame::arrange`](arrange.md): the direct execute-now sorter, for when
  you don't need a reusable plan.
- [`DataFrame::take`](take.md): the row-selection primitive
  [`order()`](../dataframe-sort/order.md)'s materialized permutation feeds into.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="slice.html">
    <span class="label">Previous</span>
    <span class="title">slice</span>
  </a>
  <a class="next-link" href="split.html">
    <span class="label">Next</span>
    <span class="title">split</span>
  </a>
</div>

