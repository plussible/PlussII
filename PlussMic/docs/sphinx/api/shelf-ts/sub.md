<!-- pluss-hand-authored -->

# TimeSeriesAccessor::sub

[Back to TimeSeriesAccessor API Reference](../../shelf_ts_accessor_api_reference)

## Signature

```cpp
Shelf TimeSeriesAccessor::sub(const Shelf& other, const Shelf& left_axis, const Shelf& right_axis, TsAlignMode mode = TsAlignMode::Exact) const
```

## What It Does

Subtracts `other` from the bound shelf **after first reindexing `other` onto
the bound shelf's own positions**, using `left_axis` (the bound shelf's time
axis) and `right_axis` (`other`'s own time axis) — exactly the same alignment
[`align_to()`](align_to.md) performs, run automatically before an ordinary
[`Shelf::sub`](../shelf/sub.md). See [`add()`](add.md) for the shared
alignment mechanics this method also uses.

- `left_axis` must be the same length as the bound shelf, and `right_axis`
  must be the same length as `other`, or it throws a length-mismatch error
  naming whichever side is wrong.
- The alignment step is identical to [`align_to()`](align_to.md).
- The subtraction itself, once `other` is aligned, is an ordinary
  [`Shelf::sub`](../shelf/sub.md) — a `NULL` on either side produces `NULL`.

## Parameters

**other** (`const Shelf&`)

The shelf to subtract, currently living at `right_axis` ticks.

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
    A new shelf, same length as the bound shelf, holding
    `bound - aligned(other)` at each position.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Two shelves on different daily axes, subtracted after exact alignment.

<!-- example: table/reference/shelf_ts/sub_1.cpp -->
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
  auto right = Shelf(pluss::make_series({100.0, 200.0}));

  auto out = left.ts().sub(right, left_axis, right_axis);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  -80
2  NULL
ptype: Series
```
<!-- /example -->

### Example 2

The same shelves, aligned with `Backward` — `other`'s most recent known value carries forward.

<!-- example: table/reference/shelf_ts/sub_2.cpp -->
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
  auto right = Shelf(pluss::make_series({100.0, 200.0}));
  auto out2 = left.ts().sub(right, left_axis, right_axis, TsAlignMode::Backward);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  -80
2  -70
ptype: Series
```
<!-- /example -->

### Example 3

A `right_axis` whose length doesn't match `other` throws.

<!-- example: table/reference/shelf_ts/sub_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left_axis = Shelf(pluss::make_timeline(
      {"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"}));
  auto left = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto right = Shelf(pluss::make_series({100.0, 200.0}));
  auto short_axis = Shelf(pluss::make_timeline({"2024-01-02T00:00:00Z"}));
  try {
    auto bad = left.ts().sub(right, left_axis, short_axis);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
TimeSeriesAccessor::sub: right values and right time axis length mismatch
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_ts/sub_4.cpp -->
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
  auto right = Shelf(pluss::make_series({100.0, 200.0}));
  Shelf bad;
  try {
    auto out = bad.ts().sub(right, left_axis, right_axis);
  } catch (const pluss::Error& e) {
    std::cout << "sub: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sub: TimeSeriesAccessor::sub: source Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`TimeSeriesAccessor::add`](add.md): the same align-then-combine pattern,
  fully worked through with both alignment modes.
- [`Shelf::sub`](../shelf/sub.md): the plain positional subtraction this
  method performs after alignment.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rolling_block.html">
    <span class="label">Previous</span>
    <span class="title">rolling_block</span>
  </a>
  <a class="next-link" href="timed.html">
    <span class="label">Next</span>
    <span class="title">timed</span>
  </a>
</div>

