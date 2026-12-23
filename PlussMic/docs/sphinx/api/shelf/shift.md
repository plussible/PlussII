<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a3f69cc229d0 -->

# Shelf::shift

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::shift(std::int64_t periods = 1) const
```

## What It Does

Shifts every value forward (`periods > 0`) or backward (`periods < 0`) by
`periods` positions, keeping the shelf the same length — positions that shift in
from beyond either edge become `NULL`, and values shifted past the opposite edge
are dropped entirely (not wrapped around). `periods = 0` (or an empty shelf) is a
no-op, returning `*this` unchanged.

- Values shifted past either edge are dropped, not wrapped around.
- Vacated positions (and any already-`NULL` positions that moved) are `NULL` in
  the result.
- `periods = 0`, or shifting an empty shelf, returns `*this` unchanged.
- Works on every payload kind, not just `Series`.

## Parameters

**periods** (`std::int64_t`, default `1`)

Number of positions to shift. Positive shifts values to later positions
(introducing `NULL`s at the start); negative shifts values to earlier positions
(introducing `NULL`s at the end).

## Returns

`Shelf`
    A new shelf, same length as `*this`, with values shifted and the vacated
    positions set to `NULL`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A positive shift moves values later; the leading positions become `NULL`.

<!-- example: table/reference/shelf/shift_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out = readings.shift(1);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  10
2  20
3  30
ptype: Series
```
<!-- /example -->

### Example 2

A negative shift moves values earlier; the trailing positions become `NULL`.

<!-- example: table/reference/shelf/shift_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out2 = readings.shift(-2);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  30
1  40
2  NULL
3  NULL
ptype: Series
```
<!-- /example -->

### Example 3

`periods = 0` is a no-op.

<!-- example: table/reference/shelf/shift_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out3 = readings.shift(0);
  std::cout << out3; std::cout << "\n";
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

### Example 4

A cell that was already `NULL` before the shift stays `NULL` after moving to its new position.

<!-- example: table/reference/shelf/shift_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_null = Shelf(pluss::make_series({1.0, 2.0, 3.0}),
      pluss::make_series(std::vector<bool>{true, false, true}));
  auto out4 = with_null.shift(1);
  std::cout << out4; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  1
2  NULL
ptype: Series
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/shift_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  Shelf bad;
  try {
    auto out3 = bad.shift(0);
  } catch (const pluss::Error& e) {
    std::cout << "shift: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shift: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::ffill`](ffill.md) / [`Shelf::bfill`](bfill.md): fill the `NULL`s a
  shift introduces, if that's the goal instead.
- [`Shelf::slice`](slice.md) / [`Shelf::take`](take.md): drop or reorder entries
  without introducing `NULL`s.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shape.html">
    <span class="label">Previous</span>
    <span class="title">shape</span>
  </a>
  <a class="next-link" href="shuffle.html">
    <span class="label">Next</span>
    <span class="title">shuffle</span>
  </a>
</div>

