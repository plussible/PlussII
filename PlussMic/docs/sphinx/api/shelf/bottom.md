<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 07cda0812197 -->

# Shelf::bottom

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfView Shelf::bottom(std::int64_t n, bool render = false) const
```

## What It Does

Returns the `n` **smallest**-valued entries, sorted ascending, as a `ShelfView` —
the mirror image of [`top()`](top.md). An `n` larger than `size()` is clamped to `size()`, and a negative `n` raises `pluss::Error`, the same as `top()`.

- A negative `n` raises `pluss::Error`; an `n` larger than `size()` is clamped to `size()`.
- `NULL` cells sort last, same as [`top()`](top.md).

## Parameters

**n** (`std::int64_t`)

Number of smallest-valued entries to keep. Must not be negative; a value larger than `size()` is clamped to `size()`.

**render** (`bool`, default `false`)

See [`head()`](head.md)'s parameter description — auto-render-on-scope-exit
only.

## Returns

`ShelfView`
    A view over the `n` smallest values, in ascending order, with `NULL`s sorted
    last.

## Errors

Raises `pluss::Error` when an argument is outside its allowed range; or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The three smallest values, ascending.

<!-- example: table/reference/shelf/bottom_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({30.0, 10.0, 50.0, 20.0, 40.0}));
  auto out = scores.bottom(3);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  20
2  30
ptype: Series
```
<!-- /example -->

### Example 2

A negative `n` raises `pluss::Error`.

<!-- example: table/reference/shelf/bottom_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({30.0, 10.0, 50.0, 20.0, 40.0}));
  try {
    auto out = scores.bottom(-1);
    std::cout << out << "\n";
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::bottom: n must be >= 0
```
<!-- /example -->

### Example 3

An error: an argument outside its allowed range.

<!-- example: table/reference/shelf/bottom_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = s.bottom(-1);
    std::cout << "bottom: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::bottom: n must be >= 0
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/bottom_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({30.0, 10.0, 50.0, 20.0, 40.0}));
  Shelf bad;
  try {
    auto out = bad.bottom(3);
  } catch (const pluss::Error& e) {
    std::cout << "bottom: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bottom: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::top`](top.md): the largest-values counterpart.
- [`Shelf::arrange`](arrange.md): the full sort this method takes a
  prefix of.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bfill.html">
    <span class="label">Previous</span>
    <span class="title">bfill</span>
  </a>
  <a class="next-link" href="bounded.html">
    <span class="label">Next</span>
    <span class="title">bounded</span>
  </a>
</div>

