<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5b7ecafd54fb -->

# Shelf::min

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfValue Shelf::min() const
```

## What It Does

Returns the smallest observed value in the shelf, as a scalar `ShelfValue` —
and unlike [`sum()`](sum.md)/[`mean()`](mean.md)/[`median()`](median.md), this
works on **every** payload kind, not just numeric `Series`:

- **Numeric `Series`**: the smallest number.
- **`Note`-kind**: the alphabetically-first string.
- **`Timeline`/`TimeIndex`**: the earliest timestamp.

Missing entries are excluded first (via [`dropnull()`](dropnull.md) when a
validity mask is present). An empty shelf, or one where every entry is
missing, throws.

See [`Shelf::sum`'s note on printing a `ShelfValue`](sum.md) — the examples
below use `.to_dbl()` for numeric results and `.to_str()` for `Note`/temporal
results, rather than streaming the `ShelfValue` directly.

- Works on every payload kind — numeric `Series`, `Note`, `Timeline`,
  `TimeIndex` — unlike `sum()`/`mean()`/`median()`, which are `Series`-only.
- Missing entries are excluded first, via the same mechanism as
  [`dropnull()`](dropnull.md).
- An empty shelf, or one where every entry is missing, throws `"Shelf::min on
  an empty (all-null) selection"`.

## Parameters

`None`

## Returns

`ShelfValue`
    A scalar holding the smallest observed value, in the source shelf's own
    payload kind (a one-entry `Series`, `Note`, `Timeline`, or `TimeIndex`).

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Smallest value in a numeric shelf.

<!-- example: table/reference/shelf/min_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({30.0, 10.0, 50.0, 20.0, 40.0}));
  auto out = scores.min();
  std::cout << out.to_dbl();
  return 0;
}
```

Output

```text
10
```
<!-- /example -->

### Example 2

Alphabetically-first value in a `Note`-kind shelf.

<!-- example: table/reference/shelf/min_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"banana", "apple", "cherry"}));
  auto out2 = words.min();
  std::cout << out2.to_str();
  return 0;
}
```

Output

```text
apple
```
<!-- /example -->

### Example 3

Earliest timestamp in a `Timeline`-kind shelf.

<!-- example: table/reference/shelf/min_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = Shelf(pluss::make_timeline({
      "2024-03-01T00:00:00Z", "2024-01-15T00:00:00Z", "2024-02-10T00:00:00Z"
  }));
  auto out3 = events.min();
  std::cout << out3.to_str();
  return 0;
}
```

Output

```text
2024-01-15T00:00:00.000000000+00:00
```
<!-- /example -->

### Example 4

Missing entries are excluded before finding the minimum.

<!-- example: table/reference/shelf/min_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({30.0, 5.0, 50.0}),
      pluss::make_series(std::vector<bool>{true, false, true})
  );
  auto out4 = with_gap.min();
  std::cout << out4.to_dbl();
  return 0;
}
```

Output

```text
30
```
<!-- /example -->

### Example 5

A shelf with no observed values throws.

<!-- example: table/reference/shelf/min_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto all_missing = Shelf(
      pluss::make_series({1.0, 2.0}),
      pluss::make_series(std::vector<bool>{false, false})
  );
  try {
    auto bad = all_missing.min();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::min on an empty (all-null) selection
```
<!-- /example -->

### Example 6

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/min_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"banana", "apple", "cherry"}));
  Shelf bad;
  try {
    auto out2 = bad.min();
  } catch (const pluss::Error& e) {
    std::cout << "min: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
min: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::max`](max.md): the largest-value counterpart.
- [`Shelf::csmin`](csmin.md): the case *label* of the row holding the minimum,
  rather than the minimum value itself.
- [`Shelf::bottom`](bottom.md): the `n` smallest entries, rather than just the
  single smallest.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="median.html">
    <span class="label">Previous</span>
    <span class="title">median</span>
  </a>
  <a class="next-link" href="mod.html">
    <span class="label">Next</span>
    <span class="title">mod</span>
  </a>
</div>

