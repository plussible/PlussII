<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 39f64dd9bd4f -->

# DataFrame::ts

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrameTsAccessor DataFrame::ts() const
DataFrameTsAccessor DataFrame::ts(const TsOptions& options) const
```

## What It Does

Enters the dedicated time-series-*numerics* accessor for the current frame —
period-over-period returns, differencing, lag/lead, rolling and expanding windows,
exponentially-weighted statistics, and more, one method per operation. Unlike
[`tl()`](tl.md) (which requires `Timeline`/`TimeIndex` features), `ts()` requires
**every feature currently on the frame to already be a numeric `Series`** — narrow
to the numeric feature(s) first with [`features()`](features.md), the same idiom
`note()`/`tl()` use for their own kind requirement.

`options` (a `TsOptions`) optionally supplies an explicit time `axis`, a `group` (for
grouped/panel time-series operations), and an `anchor`, letting the accessor's window
and resampling methods reason about actual elapsed time rather than plain row
position. Omitting `options` is equivalent to a default-constructed `TsOptions{}`.

This page previews the accessor's most common entry points. Every one of its methods
has its own dedicated, example-rich reference page — start at the
[DataFrameTsAccessor API Reference](../../dataframe_ts_accessor_api_reference) and
use its left sidebar to jump straight to any method (`lag`, `diff`, `rolling`,
`expanding`, `ewm`, and more).

- Every feature on the frame `.ts()` is called on must already be a numeric
  `Series`; select the numeric feature(s) first with [`features()`](features.md) if
  the source frame has other kinds mixed in.
- `.lag(periods)` on a numeric feature behaves identically to
  [`shift(periods)`](shift.md) scoped to that same feature — both introduce `NULL`
  at the vacated end.
- `ts()` on a frame with no features at all, or a frame containing a non-numeric
  feature, throws before constructing the accessor.

## Parameters

**options** (`const TsOptions&`, optional)

- **`axis`** (`Shelf`, default undefined): an explicit time axis (typically a
  `Timeline`) to align duration-based windows against, instead of plain row order.
- **`group`** (`TsGroup`, default empty): grouping keys for panel-style time series,
  so window/lag operations don't cross group boundaries.
- **`anchor`** (`Shelf`, default undefined): a reference point for anchored
  resampling operations.

## Returns

`DataFrameTsAccessor`
    A lightweight accessor bound to the current (all-numeric) frame and `options`.
    Every method on it returns a new `DataFrame`; the source frame is never mutated.

## Practical Examples

### Example 1

Compute a lag and a period-over-period difference on a numeric feature — after selecting it first.

<!-- example: table/reference/dataframe/ts_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"load",      Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });
  std::cout << readings; std::cout << "\n";
  auto lagged = readings.features({"load"}).ts().lag(1);
  std::cout << lagged; std::cout << "\n";
  return 0;
}
```

Output

```text
======================
     | sensor_id  load
----------------------
0    | 1          10  
1    | 2          20  
2    | 3          15  
3    | 4          30  
----------------------
[4 cs x 2 feat]
===========
     | load
-----------
0    | NULL
1    | 10  
2    | 20  
3    | 15  
-----------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

Compute the period-over-period difference instead.

<!-- example: table/reference/dataframe/ts_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"load",      Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });
  auto changes = readings.features({"load"}).ts().diff(1);
  std::cout << changes; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | load
-----------
0    | NULL
1    |  10 
2    | -5  
3    |  15 
-----------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

A lead of one step instead of a lag.

<!-- example: table/reference/dataframe/ts_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"load", Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });
  std::cout << readings.features({"load"}).ts().lag(-1) << "\n";
  return 0;
}
```

Output

```text
===========
     | load
-----------
0    | 20  
1    | 15  
2    | 30  
3    | NULL
-----------
[4 cs x 1 feat]
```
<!-- /example -->

## See Also

- [`DataFrame::features`](features.md): the usual way to narrow a frame down to just
  its numeric features before calling `.ts()`.
- [`DataFrame::shift`](shift.md): the lower-level positional shift `.ts().lag()`
  is built on, without the time-series-accessor framing.
- [`DataFrame::tl`](tl.md): the equivalent dedicated accessor for calendar/timestamp
  components on `Timeline`/`TimeIndex` features, instead of numeric time-series
  values.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="truediv.html">
    <span class="label">Previous</span>
    <span class="title">truediv</span>
  </a>
  <a class="next-link" href="unify.html">
    <span class="label">Next</span>
    <span class="title">unify</span>
  </a>
</div>

