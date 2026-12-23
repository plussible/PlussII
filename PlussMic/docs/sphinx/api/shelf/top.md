<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: de4fbe4ce8b5 -->

# Shelf::top

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfView Shelf::top(std::int64_t n, bool render = false) const
```

## What It Does

Returns the `n` **largest**-valued entries, sorted descending, as a `ShelfView`
(see [`head()`](head.md) for the shared `ShelfView` mechanics). An `n` larger than `size()` is clamped to `size()`, and a negative `n` raises `pluss::Error`, the same as `DataFrame::top`.

- A negative `n` raises `pluss::Error`; an `n` larger than `size()` is clamped to `size()`.
- `NULL` cells sort last, so they only appear in the result if `n` is large enough
  to reach past every valid value.

## Parameters

**n** (`std::int64_t`)

Number of largest-valued entries to keep. Must not be negative; a value larger than `size()` is clamped to `size()`.

**render** (`bool`, default `false`)

See [`head()`](head.md)'s parameter description — auto-render-on-scope-exit
only.

## Returns

`ShelfView`
    A view over the `n` largest values, in descending order, with `NULL`s sorted
    last.

## Errors

Raises `pluss::Error` when an argument is outside its allowed range; or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The three largest values, descending.

<!-- example: table/reference/shelf/top_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({30.0, 10.0, 50.0, 20.0, 40.0}));
  auto out = scores.top(3);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  50
1  40
2  30
ptype: Series
```
<!-- /example -->

### Example 2

A negative `n` raises `pluss::Error`.

<!-- example: table/reference/shelf/top_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({30.0, 10.0, 50.0, 20.0, 40.0}));
  try {
    auto out = scores.top(-1);
    std::cout << out << "\n";
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::top: n must be >= 0
```
<!-- /example -->

### Example 3

An error: an argument outside its allowed range.

<!-- example: table/reference/shelf/top_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = s.top(-1);
    std::cout << "top: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::top: n must be >= 0
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/top_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({30.0, 10.0, 50.0, 20.0, 40.0}));
  Shelf bad;
  try {
    auto out = bad.top(3);
  } catch (const pluss::Error& e) {
    std::cout << "top: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
top: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::bottom`](bottom.md): the smallest-values counterpart.
- [`Shelf::head`](head.md) / [`Shelf::tail`](tail.md): positional (not
  value-sorted) previews, with the same clamping convention.
- [`Shelf::arrange`](arrange.md): the full sort this method takes a
  prefix of.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_string.html">
    <span class="label">Previous</span>
    <span class="title">to_string</span>
  </a>
  <a class="next-link" href="transform.html">
    <span class="label">Next</span>
    <span class="title">transform</span>
  </a>
</div>

