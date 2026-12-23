<!-- pluss-hand-authored -->

# TimeSeriesAccessor::align_to

[Back to TimeSeriesAccessor API Reference](../../shelf_ts_accessor_api_reference)

## Signature

```cpp
Shelf TimeSeriesAccessor::align_to(const Shelf& source_axis, const Shelf& target_axis, TsAlignMode mode = TsAlignMode::Exact) const
Shelf TimeSeriesAccessor::align_to(const Shelf& source_axis, const Shelf& target_axis, TsAlignMode mode, GapFillMode fill_mode, std::optional<double> constant = std::nullopt) const
```

## What It Does

Reindexes the bound shelf's values — currently living at `source_axis` ticks —
onto an entirely new `target_axis`, matching each target tick to a `source_axis`
tick according to `mode`:

- **`Exact`** (the default): a target tick is matched only to a source tick with
  the exact same value; anything unmatched is `NULL`.
- **`Backward`**: each target tick takes the most recent source value at or
  before it (a "last known value" lookup).
- **`Forward`**: each target tick takes the next source value at or after it.
- **`Nearest`**: each target tick takes whichever source value is closest in
  time, before or after — ties break toward the earlier source tick.

The `fill_mode`/`constant` overload additionally runs
[`fill_gaps(fill_mode, constant)`](fill_gaps.md) on the result afterward,
filling in whatever's still `NULL` after alignment.

- `source_axis` must be the same length as the bound shelf — it pairs
  one-to-one with the shelf's own values, position by position.
- `Nearest` breaks a tie between two equally-close source ticks toward the
  *earlier* one.
- The result's length always matches `target_axis.size()`, regardless of the
  bound shelf's own length.
- The fill overload is exactly the 3-argument overload followed by
  [`fill_gaps(fill_mode, constant)`](fill_gaps.md) — there's no option to
  "align without filling" beyond simply calling the 3-argument overload
  directly.

## Parameters

**source_axis** (`const Shelf&`)

The time axis (`Timeline`/`TimeIndex`) the bound shelf's own values
currently live at. Must be the same length as the bound shelf.

**target_axis** (`const Shelf&`)

The new time axis (`Timeline`/`TimeIndex`) to reindex onto. Determines the
result's length.

**mode** (`TsAlignMode`, default `Exact`)

The matching strategy described above.

**fill_mode** (`GapFillMode`, fill overload)

The gap-fill strategy applied after alignment — same as
[`fill_gaps()`](fill_gaps.md)'s `mode`.

**constant** (`std::optional<double>`, fill overload)

The fill value when `fill_mode` is `GapFillMode::Constant`. Required in
that case.

## Returns

`Shelf`
    A new shelf, length `target_axis.size()`, holding the bound values
    reindexed according to `mode` (and optionally gap-filled).

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Reindex a sparse shelf onto a regular daily grid, comparing all four alignment modes.

<!-- example: table/reference/shelf_ts/align_to_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto source_axis = Shelf(pluss::make_timeline(
      {"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z"}));
  auto prices = Shelf(pluss::make_series({100.0, 102.0, 110.0}));

  auto grid = Shelf(pluss::make_timeline({
      "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z",
      "2024-01-04T00:00:00Z", "2024-01-05T00:00:00Z"}));

  auto exact = prices.ts().align_to(source_axis, grid, TsAlignMode::Exact);
  std::cout << exact; std::cout << "\n";
  auto backward = prices.ts().align_to(source_axis, grid, TsAlignMode::Backward);
  auto forward = prices.ts().align_to(source_axis, grid, TsAlignMode::Forward);
  auto nearest = prices.ts().align_to(source_axis, grid, TsAlignMode::Nearest);
  std::cout << backward; std::cout << "\n";
  std::cout << forward; std::cout << "\n";
  std::cout << nearest; std::cout << "\n";
  return 0;
}
```

Output

```text
2024-01-01  100
2024-01-02  102
2024-01-03  NULL
2024-01-04  NULL
2024-01-05  110
ptype: Series

2024-01-01  100
2024-01-02  102
2024-01-03  102
2024-01-04  102
2024-01-05  110
ptype: Series

2024-01-01  100
2024-01-02  102
2024-01-03  110
2024-01-04  110
2024-01-05  110
ptype: Series

2024-01-01  100
2024-01-02  102
2024-01-03  102
2024-01-04  110
2024-01-05  110
ptype: Series
```
<!-- /example -->

### Example 2

The `fill_mode`/`constant` overload fills every still-unmatched position in one call.

<!-- example: table/reference/shelf_ts/align_to_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto source_axis = Shelf(pluss::make_timeline(
      {"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z"}));
  auto prices = Shelf(pluss::make_series({100.0, 102.0, 110.0}));
  auto grid = Shelf(pluss::make_timeline({
      "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z",
      "2024-01-04T00:00:00Z", "2024-01-05T00:00:00Z"}));
  auto filled = prices.ts().align_to(
      source_axis, grid, TsAlignMode::Exact,
      pluss::subsp::stats::ts::GapFillMode::Constant, -1.0);
  std::cout << filled; std::cout << "\n";
  return 0;
}
```

Output

```text
0  100
1  102
2  -1
3  -1
4  110
ptype: Series
```
<!-- /example -->

### Example 3

A `source_axis` whose length doesn't match the bound shelf throws.

<!-- example: table/reference/shelf_ts/align_to_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = Shelf(pluss::make_series({100.0, 102.0, 110.0}));
  auto grid = Shelf(pluss::make_timeline({
      "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z",
      "2024-01-04T00:00:00Z", "2024-01-05T00:00:00Z"}));
  auto short_axis = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}));
  try {
    auto bad = prices.ts().align_to(short_axis, grid);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
TimeSeriesAccessor::align_to: right values and right time axis length mismatch
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_ts/align_to_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto source_axis = Shelf(pluss::make_timeline(
      {"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z"}));
  auto prices = Shelf(pluss::make_series({100.0, 102.0, 110.0}));

  auto grid = Shelf(pluss::make_timeline({
      "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z",
      "2024-01-04T00:00:00Z", "2024-01-05T00:00:00Z"}));
  Shelf bad;
  try {
    auto exact = bad.ts().align_to(source_axis, grid, TsAlignMode::Exact);
  } catch (const pluss::Error& e) {
    std::cout << "align_to: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
align_to: TimeSeriesAccessor::align_to: source Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`TimeSeriesAccessor::fill_gaps`](fill_gaps.md): the gap-fill step the
  `fill_mode`/`constant` overload applies automatically.
- [`TimeSeriesAccessor::resample`](resample.md): reindexes onto a
  frequency-derived axis while also aggregating, rather than a 1:1 lookup.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="add.html">
    <span class="label">Previous</span>
    <span class="title">add</span>
  </a>
  <a class="next-link" href="diff.html">
    <span class="label">Next</span>
    <span class="title">diff</span>
  </a>
</div>

