<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a5add82636ec -->

# Shelf::tail

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfView Shelf::tail(std::int64_t n = 5, bool render = false) const
```

## What It Does

Returns the last `n` entries of the shelf as a `ShelfView` — see
[`head()`](head.md) for the shared `ShelfView` mechanics (it's a full `Shelf`
subclass, renders identically). `n` is clamped into `[0, size()]`, same as
`head()` — never throws for an out-of-range `n`.

- `n` is clamped into `[0, size()]`, never throws.
- Printed row indices restart at `0` for the returned view — the original row
  positions aren't preserved in the display.

## Parameters

**n** (`std::int64_t`, default `5`)

Number of trailing entries to keep. Clamped into `[0, size()]`.

**render** (`bool`, default `false`)

See [`head()`](head.md)'s parameter description — auto-render-on-scope-exit
only, no effect on explicit stream insertion.

## Returns

`ShelfView`
    A view over the last `n` entries (or every entry, if `n >= size()`), in their
    original order.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The last two entries, in original order (not reversed).

<!-- example: table/reference/shelf/tail_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out = scores.tail(2);
  std::cout << out; std::cout << "\n";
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

### Example 2

`n` larger than `size()` clamps.

<!-- example: table/reference/shelf/tail_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out2 = scores.tail(100);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  20
2  30
3  40
ptype: Series
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/tail_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  Shelf bad;
  try {
    auto out2 = bad.tail(100);
  } catch (const pluss::Error& e) {
    std::cout << "tail: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tail: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::head`](head.md): the leading-entries counterpart.
- [`Shelf::view`](view.md): an arbitrary `[start, stop)` window.
- [`Shelf::shift`](shift.md): move values by position without dropping any rows.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sum.html">
    <span class="label">Previous</span>
    <span class="title">sum</span>
  </a>
  <a class="next-link" href="take.html">
    <span class="label">Next</span>
    <span class="title">take</span>
  </a>
</div>

