<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 27f1c27b2a6b -->

# DataFrameSortBuilder::then

[Back to DataFrameSortBuilder API Reference](../../dataframe_sort_accessor_api_reference)

## Signature

```cpp
DataFrameSortBuilder DataFrameSortBuilder::then(std::string_view feature) const
DataFrameSortBuilder DataFrameSortBuilder::then(std::initializer_list<std::string_view> features) const
DataFrameSortBuilder DataFrameSortBuilder::then(pluss::RangeView<std::string_view> features) const
DataFrameSortBuilder DataFrameSortBuilder::then(pluss::RangeView<DataFrame::ArrangeSpec> specs) const
```

## What It Does

Appends additional tie-break key(s) after an existing [`by(...)`](by.md)
plan — the mirror image of `by()`, which replaces the plan instead of
extending it.

The appended key is not a separate second sort pass; it becomes the next slot
in the same lexicographic / tuple ordering. So `.by("city").then("sales")`
means "sort by `(city, sales)`", with `sales` used only inside equal-`city`
ties.

```{important} then() requires an existing by() plan
Calling `.then(...)` before any `.by(...)` throws — there's no plan yet to
append to. See Example 3.
```

- See the important callout above.
- Like `by()`, feature-name validation on the appended key(s) is deferred to
  the terminal method, not `.then(...)` itself.
- The last-appended key becomes the active key for
  [`asc()`](asc.md)/[`desc()`](desc.md)/[`nulls_first()`](nulls_first.md)/
  [`nulls_last()`](nulls_last.md).
- Plain feature-name forms inherit one shared builder default; use
  `ArrangeSpec` when an appended tie-break key needs its own direction.

## Parameters

**feature** / **features** / **specs**

Same shapes and meaning as [`by(...)`](by.md)'s corresponding overloads
— plain names inherit the builder's direction/null-placement defaults;
`ArrangeSpec`s carry their own.

## Returns

`DataFrameSortBuilder`
    A new builder with the extra key(s) appended after the existing plan.
    The last appended key becomes the active key.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Sort by `"city"` primarily, breaking ties within each city by `"sales"` descending.

<!-- example: table/reference/dataframe_sort/then_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0, 200.0}))},
  });

  auto out = df.sort().by("city").then("sales").desc().yield();
  std::cout << out; std::cout << "\n";
  try {
    auto out2 = df.sort().then("sales").yield();
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n'));
  }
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
DataFrame::sort.then: no existing sort plan; call .by(...) first
```
<!-- /example -->

### Example 2

`ArrangeSpec`s let appended tie-break keys carry their own direction.

<!-- example: table/reference/dataframe_sort/then_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0, 200.0}))},
  });
  auto out3 = df.sort()
                .by("city")
                .then({DataFrame::ArrangeSpec{"sales", false, true}})
                .yield();
  std::cout << out3; std::cout << "\n";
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

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_sort/then_3.cpp -->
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
    auto out3 = bad.sort()
                  .by("city")
                  .then({DataFrame::ArrangeSpec{"sales", false, true}})
                  .yield();
  } catch (const pluss::Error& e) {
    std::cout << "then: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
then: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameSortBuilder::by`](by.md): starts (and replaces) the plan this
  method appends to.
- [`DataFrameSortBuilder::desc`](desc.md): used above to override the
  appended key's direction.
- [`DataFrame::sort`](../dataframe/sort.md): the entry point this builder is
  reached from.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tail.html">
    <span class="label">Previous</span>
    <span class="title">tail</span>
  </a>
  <a class="next-link" href="within.html">
    <span class="label">Next</span>
    <span class="title">within</span>
  </a>
</div>

