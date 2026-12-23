<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 76c25b5d84d4 -->

# Shelf::shape

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
std::pair<std::int64_t, std::int64_t> Shelf::shape() const
```

## What It Does

Returns `{size(), 1}` — a `DataFrame`-shaped view of a `Shelf`'s dimensions, where a
shelf is always exactly one "column" wide. This exists purely for API symmetry with
`DataFrame::shape()` (which returns `{nrows, nfeatures}`); the second element is
always `1` and carries no information `size()` doesn't already give directly.

- The second element is always `1` — a `Shelf` never has more than one "column."
- Equivalent to `{size(), 1}` — no extra computation.

## Parameters

`None`

## Returns

`std::pair<std::int64_t, std::int64_t>`
    `{size(), 1}`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

`shape()`'s second element is always `1`, regardless of length or kind.

<!-- example: table/reference/shelf/shape_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto numbers = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto [rows, cols] = numbers.shape();
  std::cout << rows << " x " << cols;
  return 0;
}
```

Output

```text
3 x 1
```
<!-- /example -->

### Example 2

The shape of an empty slice.

<!-- example: table/reference/shelf/shape_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({4.0, 1.0, 3.0}));
  std::cout << s << "\n";
  std::cout << s.slice(0, 0).shape().first << "\n";
  return 0;
}
```

Output

```text
0  4
1  1
2  3
ptype: Series

0
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/shape_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto numbers = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto [rows, cols] = bad.shape();
  } catch (const pluss::Error& e) {
    std::cout << "shape: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shape: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::size`](size.md) / [`Shelf::ncases`](ncases.md): the row count alone,
  without the fixed `1`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="select.html">
    <span class="label">Previous</span>
    <span class="title">select</span>
  </a>
  <a class="next-link" href="shift.html">
    <span class="label">Next</span>
    <span class="title">shift</span>
  </a>
</div>

