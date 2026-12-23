<!-- pluss-hand-authored -->

# TimeSeriesAccessor::fill_gaps

[Back to TimeSeriesAccessor API Reference](../../shelf_ts_accessor_api_reference)

## Signature

```cpp
Shelf TimeSeriesAccessor::fill_gaps(GapFillMode mode = GapFillMode::Forward, std::optional<double> constant = std::nullopt) const
```

## What It Does

Fills missing entries in the bound shelf using one of four strategies:

- **`GapFillMode::Forward`** (the default): each missing position takes the
  nearest **prior** real value.
- **`GapFillMode::Backward`**: each missing position takes the nearest
  **following** real value.
- **`GapFillMode::Zero`**: every missing position becomes `0`.
- **`GapFillMode::Constant`**: every missing position becomes `constant`
  (required for this mode).

A gap that has no real value on the required side at all (a leading gap under
`Forward`, or a trailing gap under `Backward`) is left missing — there's nothing
to fill it with.

- A gap with nothing to fill from on the required side (a leading gap under
  `Forward`, a trailing gap under `Backward`) is left `NULL` rather than
  inventing a value — see Example 4.
- `GapFillMode::Constant` throws
  `"subsp::stats::ts::fill_gaps: constant mode requires a value"` if `constant`
  is absent.
- A pre-existing missing entry in the source shelf is what gets filled — this
  method is specifically about closing gaps the mask already marks, not about
  detecting new ones.

## Parameters

**mode** (`GapFillMode`, default `Forward`)

Which fill strategy to use.

**constant** (`std::optional<double>`, default `std::nullopt`)

The fill value for `GapFillMode::Constant`. Ignored by every other mode;
required (throws if absent) when `mode` is `Constant`.

## Returns

`Shelf`
    A new shelf, same length as the bound source, with gaps filled per `mode`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

`Forward` (the default) — each gap takes the nearest prior value.

<!-- example: table/reference/shelf_ts/fill_gaps_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out = with_gap.ts().fill_gaps();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  10
2  30
3  40
ptype: Series
```
<!-- /example -->

### Example 2

`Backward` — each gap takes the nearest following value instead.

<!-- example: table/reference/shelf_ts/fill_gaps_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out2 = with_gap.ts().fill_gaps(pluss::subsp::stats::ts::GapFillMode::Backward);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  30
2  30
3  40
ptype: Series
```
<!-- /example -->

### Example 3

`Zero` and `Constant` fill every gap with a fixed value, regardless of neighbors.

<!-- example: table/reference/shelf_ts/fill_gaps_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto zeroed = with_gap.ts().fill_gaps(pluss::subsp::stats::ts::GapFillMode::Zero);
  std::cout << zeroed; std::cout << "\n";

  auto constant = with_gap.ts().fill_gaps(pluss::subsp::stats::ts::GapFillMode::Constant, -1.0);
  std::cout << constant; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  0
2  30
3  40
ptype: Series

0  10
1  -1
2  30
3  40
ptype: Series
```
<!-- /example -->

### Example 4

A gap with nothing to fill from stays missing — a leading gap under `Forward` has no prior value to reach for.

<!-- example: table/reference/shelf_ts/fill_gaps_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto leading_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0}),
      pluss::make_series(std::vector<bool>{false, true, true})
  );
  auto out3 = leading_gap.ts().fill_gaps();
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  20
2  30
ptype: Series
```
<!-- /example -->

### Example 5

`Constant` mode without a value throws.

<!-- example: table/reference/shelf_ts/fill_gaps_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  try {
    auto bad = with_gap.ts().fill_gaps(pluss::subsp::stats::ts::GapFillMode::Constant);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
subsp::stats::ts::fill_gaps: constant mode requires a value
```
<!-- /example -->

### Example 6

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_ts/fill_gaps_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  Shelf bad;
  try {
    auto out = bad.ts().fill_gaps();
  } catch (const pluss::Error& e) {
    std::cout << "fill_gaps: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fill_gaps: TimeSeriesAccessor::fill_gaps: source Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::ffill`](../shelf/ffill.md), [`Shelf::bfill`](../shelf/bfill.md):
  the equivalent top-level operations outside the `ts()` accessor, with the same
  forward/backward semantics.
- [`TimeSeriesAccessor::align_to`](align_to.md): aligning onto a different time
  axis, optionally filling any newly-introduced gaps the same way.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="expanding.html">
    <span class="label">Previous</span>
    <span class="title">expanding</span>
  </a>
  <a class="next-link" href="ge.html">
    <span class="label">Next</span>
    <span class="title">ge</span>
  </a>
</div>

