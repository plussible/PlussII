<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 25003be439bc -->

# Shelf::count

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfValue Shelf::count(bool count_true = true) const
```

## What It Does

Counts entries in the shelf — but exactly *what* it counts depends on the
payload's dtype:

- **Non-`Bool` payload** (any numeric `Series`, `Note`, `Timeline`, `TimeIndex`):
  `count()` returns the number of **non-missing entries**. `count_true` must
  stay `true` for these payloads — passing `false` throws, since "count the
  falses" has no meaning outside a boolean payload.
- **`Bool` `Series` payload**: `count_true` switches what gets counted —
  `count(true)` (the default) counts `true` values, `count(false)` counts
  `false` values. This is a genuinely different computation from the non-`Bool`
  case, not just a filter on top of it: it counts by truth value, not by
  missingness.

See [`Shelf::sum`'s note on printing a `ShelfValue`](sum.md) — every example
below uses `.to_int()` to extract a clean integer instead of streaming the
`ShelfValue` directly.

- For non-`Bool` payloads, `count()` is always the non-missing count — a
  shelf with no validity mask reports its full `size()`.
- For a `Bool` `Series` specifically, `count_true` switches between counting
  `true`s and counting `false`s — a fundamentally different question from
  missingness.
- `count(false)` on any non-`Bool` payload throws `"Shelf::count(false) is only
  valid for Bool Series payload"`.

## Parameters

**count_true** (`bool`, default `true`)

For a `Bool` `Series`: which truth value to count. For every other payload:
must stay `true` (the non-missing count); `false` throws.

## Returns

`ShelfValue`
    A scalar `Int64` count.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

On a non-`Bool` payload, `count()` is the non-missing count.

<!-- example: table/reference/shelf/count_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = Shelf(
      pluss::make_series({1.0, 2.0, 3.0, 4.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out = readings.count();
  std::cout << out.to_int();
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 2

On a `Bool` `Series`, `count_true` picks which truth value to tally.

<!-- example: table/reference/shelf/count_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto flags = Shelf(pluss::make_series(std::vector<bool>{true, false, true, true}));
  auto trues = flags.count(true);
  auto falses = flags.count(false);
  std::cout << "trues: " << trues.to_int() << ", falses: " << falses.to_int();
  return 0;
}
```

Output

```text
trues: 3, falses: 1
```
<!-- /example -->

### Example 3

`count(false)` on a non-`Bool` payload throws — `Shelf`'s own guard catches it before delegating further, for `Note`/`Timeline`/`TimeIndex` kinds.

<!-- example: table/reference/shelf/count_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = words.count(false);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::count(false) is only valid for Bool Series payload
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/count_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = Shelf(
      pluss::make_series({1.0, 2.0, 3.0, 4.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  Shelf bad;
  try {
    auto out = bad.count();
  } catch (const pluss::Error& e) {
    std::cout << "count: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
count: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::size`](size.md): the shelf's total length, missing or not.
- [`Shelf::isnull`](isnull.md) / [`Shelf::notnull`](notnull.md): inspect
  missingness position by position instead of a single count.
- [`Shelf::any`](any.md) / [`Shelf::all`](all.md): other `Bool`-only scalar
  reductions.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="corr_with.html">
    <span class="label">Previous</span>
    <span class="title">corr_with</span>
  </a>
  <a class="next-link" href="covar.html">
    <span class="label">Next</span>
    <span class="title">covar</span>
  </a>
</div>

