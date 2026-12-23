<!-- pluss-hand-authored -->

# TimeSeriesAccessor::expanding

[Back to TimeSeriesAccessor API Reference](../../shelf_ts_accessor_api_reference)

## Signature

```cpp
Shelf TimeSeriesAccessor::expanding(WindowStatistic statistic = WindowStatistic::Mean, const StatisticOptions& options = {}) const
```

## What It Does

Computes a **growing (expanding) window statistic**: position `i`'s window is
every position from the very start of the shelf through `i`, so the window
widens by one position at a time rather than staying a fixed size. It's
implemented as [`rolling()`](rolling.md) with the window fixed at the full
shelf length (`max(1, size())`) and `centered = false`, `closure = Right` — the
same trailing-window engine, just wide enough that every position's window
always starts at position `0`.

- Equivalent to [`rolling(max(1, size), statistic, options)`](rolling.md) with
  `centered = false` and `closure = Right` — the same trailing-window engine,
  just wide enough to always start at position `0`.
- `Var`/`Std` additionally require the observation count to exceed `ddof`
  (default `1`), independent of `min_count`.
- A pre-existing missing entry in the source shelf is skipped within every
  window that would otherwise contain it — see Example 4.

## Parameters

**statistic** (`WindowStatistic`, default `Mean`)

The statistic computed over each expanding window: `Sum`, `Mean`, `Minimum`,
`Maximum`, `Var`, `Std`, `Sem`, `Skew`, or `Kurtosis`.

**options** (`const StatisticOptions&`)

`ddof` (default `1`): delta degrees of freedom for `Var`/`Std`. `min_count`
(default `1`): minimum non-missing observations required for a position's
output to be non-`NULL`.

## Returns

`Shelf`
    A new shelf, same length as the bound source, holding the expanding
    statistic at each position.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A growing mean — every position's output is the mean of everything seen so far.

<!-- example: table/reference/shelf_ts/expanding_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out = values.ts().expanding();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  15
2  20
3  25
ptype: Series
```
<!-- /example -->

### Example 2

A growing sample variance — position `0` is `NaN` since a single observation with the default `ddof = 1` is 0 divided by 0.

<!-- example: table/reference/shelf_ts/expanding_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out2 = values.ts().expanding(WindowStatistic::Var);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NaN
1  50
2  100
3  166.6666667
ptype: Series
```
<!-- /example -->

### Example 3

`min_count` can require more observations before a position counts as valid, independent of `ddof`.

<!-- example: table/reference/shelf_ts/expanding_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out3 = values.ts().expanding(WindowStatistic::Mean, StatisticOptions{.min_count = 3});
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  NULL
2  20
3  25
ptype: Series
```
<!-- /example -->

### Example 4

A pre-existing missing entry is skipped, not treated as a real observation.

<!-- example: table/reference/shelf_ts/expanding_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out4 = with_gap.ts().expanding();
  std::cout << out4; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  10
2  20
3  26.66666667
ptype: Series
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_ts/expanding_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  Shelf bad;
  try {
    auto out = bad.ts().expanding();
  } catch (const pluss::Error& e) {
    std::cout << "expanding: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
expanding: TimeSeriesAccessor::expanding: source Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`TimeSeriesAccessor::rolling`](rolling.md): the general fixed-window engine
  this method is a special case of.
- [`TimeSeriesAccessor::ewm`](ewm.md): an alternative "everything seen so far"
  statistic that weights recent observations more heavily instead of weighting
  every observation equally.
- [`Shelf::cumsum`](../shelf/cumsum.md): the running total at every position —
  `expanding(WindowStatistic::Sum)` computes the same thing through a different
  engine.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ewm.html">
    <span class="label">Previous</span>
    <span class="title">ewm</span>
  </a>
  <a class="next-link" href="fill_gaps.html">
    <span class="label">Next</span>
    <span class="title">fill_gaps</span>
  </a>
</div>

