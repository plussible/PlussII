<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: dfea90fd2ef5 -->

# DataFrame::put_

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame& DataFrame::put_(std::string_view feature, const Shelf& bool_mask, const Shelf& value)
DataFrame& DataFrame::put_(std::string_view feature, const Shelf& bool_mask, const Shelf& value, const AlignOptions& options)
DataFrame& DataFrame::put_(std::string_view feature, const Shelf& bool_mask, double value)
DataFrame& DataFrame::put_(std::string_view feature, const Shelf& bool_mask, double value, const AlignOptions& options)
DataFrame& DataFrame::put_(std::string_view feature, const Shelf& bool_mask, std::string_view value)
DataFrame& DataFrame::put_(std::string_view feature, const Shelf& bool_mask, std::string_view value, const AlignOptions& options)
DataFrame& DataFrame::put_(std::string_view feature, const Shelf& bool_mask, const char* value)
DataFrame& DataFrame::put_(std::string_view feature, const Shelf& bool_mask, const char* value, const AlignOptions& options)
DataFrame& DataFrame::put_(std::string_view feature, const Shelf& bool_mask, pluss::null_t value)
DataFrame& DataFrame::put_(std::string_view feature, const Shelf& bool_mask, pluss::null_t value, const AlignOptions& options)
// each Shelf-mask overload above also has a pluss::Series-mask convenience:
DataFrame& DataFrame::put_(std::string_view feature, const pluss::Series& bool_mask, /* value as above */)
```

## What It Does

The in-place counterpart to [`put()`](put.md): rewrites one feature's values at the
rows where `bool_mask` is `true`, mutating `*this` directly and returning a reference
to it, instead of returning a new frame. Every parameter and replacement rule is
identical to `put()` — see that page for the full breakdown of scalar-vs-`Shelf`
replacement semantics; this page only covers what differs about mutating in place.

- `put_()` mutates and returns `*this` by reference; it never allocates a new
  `DataFrame` the way `put()` does.
- Any other `DataFrame` value that shares the same underlying columns (via a prior
  copy) does not see this mutation — `pluss::table::DataFrame`'s copies are
  value-like, not aliased references to shared state.
- See [`put()`](put.md) for the complete parameter and replacement-semantics
  breakdown; every rule there (scalar vs. per-row `Shelf` replacement, `Series`-mask
  convenience overloads, kind constraints) applies identically here.

## Parameters

**feature** (`std::string_view`)

The feature to rewrite in place. Must already exist on the frame.

**bool_mask** (`const Shelf&` or `const pluss::Series&`)

A boolean row mask, identical in behavior to [`put()`](put.md)'s `bool_mask`.

**value** (`const Shelf&`, `double`, `std::string_view`, `const char*`, or
`pluss::null_t`)

The replacement, identical in behavior to [`put()`](put.md)'s `value` — a scalar
broadcasts to every masked row, a `Shelf` supplies a different value per row.

**options** (`const AlignOptions&`, optional)

Controls how `bool_mask` is aligned to the frame's case axis, identical to
[`put()`](put.md)'s `options`.

## Returns

`DataFrame&`
    A reference to `*this`, after `feature`'s masked rows have been rewritten.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Rewrite a feature's masked rows in place, then keep working with the same frame.

<!-- example: table/reference/dataframe/put__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });

  auto is_middle = orders.features("id") == 2.0;
  orders.put_("sales", is_middle, 999.0);
  std::cout << orders; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | id    sales  city  
--------------------------
0    | 1     100    Accra 
1    | 2     999    Tema  
2    | 3     90     Kumasi
--------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 2

Chain a second in-place rewrite onto the same frame.

<!-- example: table/reference/dataframe/put__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto is_middle = orders.features("id") == 2.0;
  orders.put_("city", is_middle, "Tamale");
  std::cout << orders; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | id    sales  city  
--------------------------
0    | 1     100    Accra 
1    | 2     120    Tamale
2    | 3     90     Kumasi
--------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/put__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto is_middle = orders.features("id") == 2.0;
  DataFrame bad;
  try {
    bad.put_("city", is_middle, "Tamale");
  } catch (const pluss::Error& e) {
    std::cout << "put_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
put_: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::put`](put.md): the non-mutating counterpart, returning a new frame
  instead of mutating in place.
- [`DataFrame::mask`](mask.md): nulls out masked cells outright, rather than
  replacing them with a chosen value.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="put.html">
    <span class="label">Previous</span>
    <span class="title">put</span>
  </a>
  <a class="next-link" href="query.html">
    <span class="label">Next</span>
    <span class="title">query</span>
  </a>
</div>

