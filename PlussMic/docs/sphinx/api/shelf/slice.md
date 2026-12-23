<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f49d1266b22a -->

# Shelf::slice

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::slice(std::int64_t start, std::int64_t stop) const
```

## What It Does

Returns a contiguous `[start, stop)` slice as a plain `Shelf` (not a `ShelfView` —
compare [`view()`](view.md), which wraps this exact operation in a `ShelfView`).
Slice semantics throughout: negative `start`/`stop` count from the end, both
are clamped into `[0, size()]`, and a `stop` at or before the resolved `start`
produces an empty (not erroring) result. Internally implemented as
`take({start, start+1, ..., stop-1})`.

- Negative `start`/`stop` count from the end (the usual slice convention).
- Both bounds are clamped into `[0, size()]` — never throws for out-of-range
  values.
- An inverted or empty resulting range produces a valid, zero-length `Shelf`.

## Parameters

**start** (`std::int64_t`)

Inclusive starting position. Negative values count from the end.

**stop** (`std::int64_t`)

Exclusive ending position. Negative values count from the end.

## Returns

`Shelf`
    A new shelf over positions `[start, stop)`, clamped into range.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A plain forward slice.

<!-- example: table/reference/shelf/slice_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out = scores.slice(1, 4);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  20
1  30
2  40
ptype: Series
```
<!-- /example -->

### Example 2

Negative indices count from the end.

<!-- example: table/reference/shelf/slice_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out2 = scores.slice(-2, 5);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  40
1  50
ptype: Series
```
<!-- /example -->

### Example 3

An inverted range (`stop <= start` after resolving negatives) is an empty result, not an error.

<!-- example: table/reference/shelf/slice_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out3 = scores.slice(4, 1);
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

<!-- example: table/reference/shelf/slice_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  Shelf bad;
  try {
    auto out3 = bad.slice(4, 1);
  } catch (const pluss::Error& e) {
    std::cout << "slice: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
slice: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::view`](view.md): the same operation, wrapped in a `ShelfView`.
- [`Shelf::take`](take.md): the arbitrary-index generalization this method
  delegates to.
- [`Shelf::head`](head.md) / [`Shelf::tail`](tail.md): anchored convenience
  forms.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="skew.html">
    <span class="label">Previous</span>
    <span class="title">skew</span>
  </a>
  <a class="next-link" href="sort.html">
    <span class="label">Next</span>
    <span class="title">sort</span>
  </a>
</div>

