<!-- pluss-hand-authored -->

# TimeSeriesAccessor::lt

[Back to TimeSeriesAccessor API Reference](../../shelf_ts_accessor_api_reference)

## Signature

```cpp
Shelf TimeSeriesAccessor::lt(const Shelf& other, const Shelf& left_axis, const Shelf& right_axis, TsAlignMode mode = TsAlignMode::Exact) const
```

## What It Does

Compares the bound shelf against `other` with `<` **after first reindexing
`other` onto the bound shelf's own positions**, using `left_axis` (the bound
shelf's time axis) and `right_axis` (`other`'s own time axis) — exactly the
same alignment [`align_to()`](align_to.md) performs, run automatically before
an ordinary [`Shelf::lt`](../shelf/lt.md). See [`add()`](add.md) for the
shared alignment mechanics and [`eq()`](eq.md) for how a missing aligned
position behaves.

- `left_axis` must be the same length as the bound shelf, and `right_axis`
  must be the same length as `other`, or it throws a length-mismatch error
  naming whichever side is wrong.
- The alignment step is identical to [`align_to()`](align_to.md).
- An unmatched position's comparison is `NULL`, not `false` — see
  [`eq()`](eq.md)'s Notes for the shared reasoning.

## Parameters

**other** (`const Shelf&`)

The shelf to compare against, currently living at `right_axis` ticks.

**left_axis** (`const Shelf&`)

The bound shelf's own time axis (`Timeline`/`TimeIndex`), same length as
the bound shelf.

**right_axis** (`const Shelf&`)

`other`'s time axis (`Timeline`/`TimeIndex`), same length as `other`.

**mode** (`TsAlignMode`, default `Exact`)

The alignment strategy — same meaning as [`align_to()`](align_to.md)'s
`mode`: `Exact`, `Backward`, `Forward`, or `Nearest`.

## Returns

`Shelf`
    A new `Bool`-typed shelf, same length as the bound shelf, holding
    `bound < aligned(other)` at each position.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Two shelves on different daily axes, compared after exact alignment.

<!-- example: table/reference/shelf_ts/lt_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left_axis = Shelf(pluss::make_timeline(
      {"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"}));
  auto left = Shelf(pluss::make_series({10.0, 20.0, 30.0}));

  auto right_axis = Shelf(pluss::make_timeline(
      {"2024-01-02T00:00:00Z", "2024-01-04T00:00:00Z"}));
  auto right = Shelf(pluss::make_series({15.0, 200.0}));

  auto out = left.ts().lt(right, left_axis, right_axis);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  false
2  NULL
ptype: Series
```
<!-- /example -->

### Example 2

The same shelves, aligned with `Backward` — `other`'s most recent known value carries forward, giving `2024-01-03` a real comparison instead of `NULL`.

<!-- example: table/reference/shelf_ts/lt_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left_axis = Shelf(pluss::make_timeline(
      {"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"}));
  auto left = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto right_axis = Shelf(pluss::make_timeline(
      {"2024-01-02T00:00:00Z", "2024-01-04T00:00:00Z"}));
  auto right = Shelf(pluss::make_series({15.0, 200.0}));
  auto out2 = left.ts().lt(right, left_axis, right_axis, TsAlignMode::Backward);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  false
2  false
ptype: Series
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_ts/lt_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left_axis = Shelf(pluss::make_timeline(
      {"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"}));
  auto left = Shelf(pluss::make_series({10.0, 20.0, 30.0}));

  auto right_axis = Shelf(pluss::make_timeline(
      {"2024-01-02T00:00:00Z", "2024-01-04T00:00:00Z"}));
  auto right = Shelf(pluss::make_series({15.0, 200.0}));
  Shelf bad;
  try {
    auto out = bad.ts().lt(right, left_axis, right_axis);
  } catch (const pluss::Error& e) {
    std::cout << "lt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lt: TimeSeriesAccessor::lt: source Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`TimeSeriesAccessor::gt`](gt.md): the mirror-image comparison.
- [`TimeSeriesAccessor::le`](le.md): the inclusive counterpart.
- [`Shelf::lt`](../shelf/lt.md): the plain positional comparison this method
  performs after alignment.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="log_returns.html">
    <span class="label">Previous</span>
    <span class="title">log_returns</span>
  </a>
  <a class="next-link" href="mul.html">
    <span class="label">Next</span>
    <span class="title">mul</span>
  </a>
</div>

