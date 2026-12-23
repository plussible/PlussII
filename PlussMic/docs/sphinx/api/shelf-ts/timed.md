<!-- pluss-hand-authored -->

# TimeSeriesAccessor::timed

[Back to TimeSeriesAccessor API Reference](../../shelf_ts_accessor_api_reference)

## Signature

```cpp
Shelf TimeSeriesAccessor::timed(const Shelf& axis, std::int64_t duration_nanos, TimeWindowStatistic statistic = TimeWindowStatistic::Mean, const StatisticOptions& options = {}, WindowClosure closure = WindowClosure::Right) const
```

## What It Does

Computes a **calendar-duration trailing window statistic**: each position's window
is every position whose `axis` tick falls within `duration_nanos` nanoseconds of
that position's own tick (per `closure`), rather than a fixed row count. `axis`
can be a `Timeline`, a `TimeIndex`, or a plain `Int64` `Series` of nanosecond
ticks; it must be the same length as the bound shelf, contain no missing
entries, and be sorted ascending (not necessarily evenly spaced — the window
width is a genuine span of time, so it naturally covers a different *number* of
positions at each row when ticks are irregular).

`closure` controls which end of each `[tick - duration_nanos, tick]` span is
included:

- **`Right`** (the default) and **`Both`**: the position's own tick is always
  included in its own window (trivially, since it's exactly `0` away from
  itself).
- **`Left`** and **`Neither`**: the position's own tick is **excluded** from its
  own window entirely — the window only looks strictly before the current
  position.

Only `Sum`, `Mean`, `Var`, and `Std` are supported.

- With `closure = Right` (the default) or `Both`, a position's own tick is
  always part of its own window. With `Left` or `Neither`, it never is — the
  window only looks strictly before the current position.
- `axis` must be non-missing and sorted ascending, or it throws
  `"Shelf::timed: axis cannot contain null values"` /
  `"Shelf::timed: axis must be monotonic"` respectively.
- `axis` must be `Timeline`, `TimeIndex`, or an `Int64` nanoseconds `Series`, or
  it throws `"Shelf::timed: axis must be Timeline, TimeIndex, or Int64
  nanoseconds"`.
- `duration_nanos` must be `> 0`, or it throws
  `"Shelf::timed: duration_nanos must be > 0"`.
- Only `Sum`, `Mean`, `Var`, and `Std` are supported (unlike the fixed-window
  [`rolling()`](rolling.md), which also supports `Minimum`/`Maximum`/`Sem`/
  `Skew`/`Kurtosis`).
- A pre-existing missing entry in the bound shelf (not the axis) is skipped
  within any window that contains it, the same as [`rolling()`](rolling.md).

## Parameters

**axis** (`const Shelf&`)

A `Timeline`, `TimeIndex`, or `Int64`-nanoseconds `Series`, the same length
as the bound shelf, non-missing and sorted ascending.

**duration_nanos** (`std::int64_t`)

The window width, in nanoseconds. Must be positive.

**statistic** (`TimeWindowStatistic`, default `Mean`)

`Sum`, `Mean`, `Var`, or `Std`.

**options** (`const StatisticOptions&`)

`ddof` (default `1`): delta degrees of freedom for `Var`/`Std`. `min_count`
(default `1`): minimum non-missing observations required for a position's
output to be non-`NULL`.

**closure** (`WindowClosure`, default `Right`)

Which end(s) of each duration window are inclusive.

## Returns

`Shelf`
    A new shelf, same length as the bound source, holding the duration-window
    statistic at each position.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

An irregular tick axis — the window naturally covers a different number of positions at each row, since it's a genuine span of time rather than a fixed count.

<!-- example: table/reference/shelf_ts/timed_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  // Ticks at 0s, 1s, 2s, 4s, 7s (as whole-second nanosecond ticks).
  auto axis = Shelf(pluss::make_series(std::vector<std::int64_t>{0, 1'000'000'000, 2'000'000'000, 4'000'000'000, 7'000'000'000}));
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));

  auto out = readings.ts().timed(axis, 3'000'000'000, TimeWindowStatistic::Mean);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  15
2  20
3  35
4  50
ptype: Series
```
<!-- /example -->

### Example 2

`closure = Left` excludes each position's own tick from its own window — the window only looks strictly before the current position.

<!-- example: table/reference/shelf_ts/timed_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto axis = Shelf(pluss::make_series(std::vector<std::int64_t>{0, 1'000'000'000, 2'000'000'000, 4'000'000'000, 7'000'000'000}));
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out2 = readings.ts().timed(
      axis, 3'000'000'000, TimeWindowStatistic::Mean, {}, WindowClosure::Left);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  10
2  15
3  25
4  40
ptype: Series
```
<!-- /example -->

### Example 3

A non-monotonic axis throws.

<!-- example: table/reference/shelf_ts/timed_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto bad_axis = Shelf(pluss::make_series(std::vector<std::int64_t>{0, 2'000'000'000, 1'000'000'000}));
  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  try {
    auto bad = values.ts().timed(bad_axis, 1'000'000'000);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::timed: axis must be monotonic
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_ts/timed_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  // Ticks at 0s, 1s, 2s, 4s, 7s (as whole-second nanosecond ticks).
  auto axis = Shelf(pluss::make_series(std::vector<std::int64_t>{0, 1'000'000'000, 2'000'000'000, 4'000'000'000, 7'000'000'000}));
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  Shelf bad;
  try {
    auto out = bad.ts().timed(axis, 3'000'000'000, TimeWindowStatistic::Mean);
  } catch (const pluss::Error& e) {
    std::cout << "timed: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
timed: TimeSeriesAccessor::timed: source Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`TimeSeriesAccessor::rolling`](rolling.md): the calendar-duration overload of
  `rolling()` delegates straight to this method, restricting `axis` to
  `Timeline`/`TimeIndex` and parsing `duration` from a string like `"2D"`.
- [`TimeSeriesAccessor::grouped`](grouped.md): a fixed-row-count window computed
  independently per group, rather than a duration-based window.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sub.html">
    <span class="label">Previous</span>
    <span class="title">sub</span>
  </a>
  <a class="next-link" href="zscore_rolling.html">
    <span class="label">Next</span>
    <span class="title">zscore_rolling</span>
  </a>
</div>

