<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8076bec73642 -->

# Shelf::view

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfView Shelf::view(std::int64_t start, std::int64_t stop, bool render = false) const
```

## What It Does

Returns an arbitrary `[start, stop)` positional window as a `ShelfView` — the
general form [`head()`](head.md)/[`tail()`](tail.md) are anchored special cases of.
Delegates directly to [`slice()`](slice.md) internally, so it shares that method's
negative-index and clamping behavior: `start`/`stop` support negative
indices (counted from the end), both are clamped into `[0, size()]`, and a `stop`
that ends up before `start` produces an empty (not erroring) result.

- Delegates to [`slice()`](slice.md) — shares its negative-index and clamping
  semantics exactly.
- Never throws for out-of-range or inverted bounds; an inverted `[start, stop)`
  just produces an empty view.

## Parameters

**start** (`std::int64_t`)

Inclusive starting position. Negative values count from the end.

**stop** (`std::int64_t`)

Exclusive ending position. Negative values count from the end.

**render** (`bool`, default `false`)

See [`head()`](head.md)'s parameter description — auto-render-on-scope-exit
only.

## Returns

`ShelfView`
    A view over positions `[start, stop)`, clamped into range.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A plain forward window.

<!-- example: table/reference/shelf/view_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out = scores.view(1, 3);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  20
1  30
ptype: Series
```
<!-- /example -->

### Example 2

Negative indices count from the end, same as slicing a string.

<!-- example: table/reference/shelf/view_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out2 = scores.view(-3, -1);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  30
1  40
ptype: Series
```
<!-- /example -->

### Example 3

Out-of-range bounds clamp; a `stop` before `start` yields an empty result rather than an error.

<!-- example: table/reference/shelf/view_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out3 = scores.view(3, 1);
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
ptype: Series
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/view_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  Shelf bad;
  try {
    auto out3 = bad.view(3, 1);
  } catch (const pluss::Error& e) {
    std::cout << "view: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
view: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::head`](head.md) / [`Shelf::tail`](tail.md): anchored special cases of
  this method.
- [`Shelf::slice`](slice.md): the plain-`Shelf`-returning method this delegates
  to.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="var.html">
    <span class="label">Previous</span>
    <span class="title">var</span>
  </a>
  <a class="next-link" href="weigh.html">
    <span class="label">Next</span>
    <span class="title">weigh</span>
  </a>
</div>

