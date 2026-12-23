<!-- pluss-hand-authored -->

# TimeSeriesAccessor::zscore_rolling

[Back to TimeSeriesAccessor API Reference](../../shelf_ts_accessor_api_reference)

## Signature

```cpp
Shelf TimeSeriesAccessor::zscore_rolling(std::int64_t window, std::int64_t min_periods = 1, double epsilon = 1e-12) const
```

## What It Does

Computes a **rolling z-score**: at each position, `(x - rolling_mean) /
rolling_std`, using a trailing window of `window` positions ending at (and
including) that position. The rolling mean and standard deviation are computed
with a **population** convention (dividing by the window's observed count, not
count `- 1`) — there is no `ddof` parameter here, unlike
[`rolling()`](rolling.md)'s `Var`/`Std`. A position is `NULL` if the rolling
standard deviation isn't usefully positive (`|std| <= epsilon`, including a
perfectly flat window where `std = 0`), isn't finite, or `x` itself isn't
finite at that position.

```{important} a single missing value poisons every window it touches
Unlike [`rolling()`](rolling.md)/[`expanding()`](expanding.md)/
[`grouped()`](grouped.md), this method's underlying engine does **not** skip
missing values within a window — it accumulates every position in the window
with plain floating-point arithmetic, so one missing entry makes the mean *and*
std (and therefore the z-score) come back `NULL` for every position whose
window still contains it, not just that one position. The effect clears on its
own once the missing position scrolls out of the trailing window. See Example 2.
```

- The rolling mean/std here always use a **population** convention (divide by
  count, not count `- 1`) — there's no `ddof` to change that, unlike
  [`rolling()`](rolling.md)'s `Var`/`Std`.
- A window whose standard deviation is `0` (every value in it identical) — or
  below `epsilon` for any other reason — produces `NULL`, not a division by a
  near-zero number.
- See the important callout above: a missing value inside a window poisons that
  window's mean/std entirely, rather than being skipped and shrinking the
  effective window the way [`rolling()`](rolling.md) does.
- `window` must be `> 0`, or it throws `"mov*: window must be > 0"`. `epsilon`
  must be `> 0`, or it throws
  `"subsp::stats::ts::zscore_rolling: epsilon must be > 0"`.

## Parameters

**window** (`std::int64_t`)

The trailing window size, in positions. Must be positive, or it throws.

**min_periods** (`std::int64_t`, default `1`)

The minimum number of positions that must actually exist in a window near
the start of the shelf (a purely structural count based on how much of the
shelf has been seen so far — see the important callout above for why this
is *not* the same as "non-missing observations").

**epsilon** (`double`, default `1e-12`)

The smallest rolling standard deviation still treated as usefully nonzero.
Must be positive, or it throws.

## Returns

`Shelf`
    A new shelf, same length as the bound source, holding the rolling z-score
    at each position.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A rolling z-score over a clean (no missing values) shelf.

<!-- example: table/reference/shelf_ts/zscore_rolling_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out = values.ts().zscore_rolling(3);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  0.7071067812
2  1
3  1
4  1
ptype: Series
```
<!-- /example -->

### Example 2

A single masked-missing value poisons every window that still contains it, then clears once it scrolls out.

<!-- example: table/reference/shelf_ts/zscore_rolling_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true, true})
  );
  auto out2 = with_gap.ts().zscore_rolling(3);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  NULL
2  NULL
3  NULL
4  1
ptype: Series
```
<!-- /example -->

### Example 3

A non-positive `epsilon` throws.

<!-- example: table/reference/shelf_ts/zscore_rolling_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  try {
    auto bad = values.ts().zscore_rolling(3, 1, 0.0);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
subsp::stats::ts::zscore_rolling: epsilon must be > 0
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_ts/zscore_rolling_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  Shelf bad;
  try {
    auto out = bad.ts().zscore_rolling(3);
  } catch (const pluss::Error& e) {
    std::cout << "zscore_rolling: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
zscore_rolling: TimeSeriesAccessor::zscore_rolling: source Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`TimeSeriesAccessor::rolling`](rolling.md): the fixed-window engine used for
  most other window statistics, which does skip missing values within a
  window rather than poisoning it.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="timed.html">
    <span class="label">Previous</span>
    <span class="title">timed</span>
  </a>
</div>

