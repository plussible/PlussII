<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 83c8412b6872 -->

# Shelf::weigh

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::weigh(pluss::RangeView<double> weights, WindowStatistic statistic = WindowStatistic::Mean, std::int64_t min_count = 1) const
```

## What It Does

Computes a **weighted trailing window** statistic over the shelf — like a
fixed-width rolling window, but instead of every position in the window
counting equally, each contributes according to `weights`. The window width is
implicitly `weights.size()`; `weights[0]` applies to the *oldest* position in
each window and `weights.back()` applies to the *most recent* (current)
position — the natural left-to-right reading order.

Near the start of the shelf, where a full window isn't yet available, the
missing leading positions are treated as absent (contributing zero weight)
rather than zero-valued — so early rows still compute a properly normalized
weighted average over however many real positions are actually available,
they just do so over a *smaller* effective window. Missing (`NULL`) entries
within a window are excluded the same way.

```{note} weights are ignored for Minimum/Maximum
For `WindowStatistic::Minimum` and `WindowStatistic::Maximum`, the actual
`weights` *values* don't affect the result at all — only `weights.size()`
does, since "weighted minimum/maximum" isn't a well-defined idea. These two
statistics fall back to a plain (unweighted) rolling min/max over a window the
same width as `weights`.
```

- `weights[0]` applies to the oldest position in each window, `weights.back()`
  to the most recent — the window width is always `weights.size()`.
- Near the start of the shelf, unavailable leading positions contribute zero
  weight (not a zero value), so early results are still properly normalized
  weighted averages over a smaller effective window.
- `Minimum`/`Maximum` ignore the actual weight values — see the important note
  above.
- `weights` must be non-empty, or it throws `"Shelf::weigh: weights cannot be
  empty"`. `min_count` must be in `(0, weights.size()]`, or it throws
  `"Shelf::weigh: invalid min_count"`.
- Restricted to numeric `Series` payloads.

## Parameters

**weights** (`pluss::RangeView<double>`)

The per-position weights, oldest to newest. Implicitly sets the window
width to `weights.size()`. Must be non-empty, or it throws.

**statistic** (`WindowStatistic`, default `Mean`)

Which statistic to compute inside each weighted window: `Sum`, `Mean`,
`Minimum`, `Maximum`, `Var`, or `Std` (`Minimum`/`Maximum` ignore the
weight values — see the note above).

**min_count** (`std::int64_t`, default `1`)

The smallest number of observed (weighted-eligible) positions in a window
still considered valid. Must be `> 0` and `<= weights.size()`, or it
throws.

## Returns

`Shelf`
    A new shelf the same length as the source, holding the weighted
    statistic at each position.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A weighted moving average — later (more recent) positions in each window count for more.

<!-- example: table/reference/shelf/weigh_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out = readings.weigh({1.0, 2.0, 3.0});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  16
2  23.33333333
3  33.33333333
4  43.33333333
ptype: Series
```
<!-- /example -->

### Example 2

`min_count` can require a fuller window before a position counts as valid.

<!-- example: table/reference/shelf/weigh_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out2 = readings.weigh({1.0, 2.0, 3.0}, WindowStatistic::Mean, 3);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  NULL
2  23.33333333
3  33.33333333
4  43.33333333
ptype: Series
```
<!-- /example -->

### Example 3

`Sum` reports the weighted total directly, without normalizing by the weight total.

<!-- example: table/reference/shelf/weigh_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out3 = readings.weigh({1.0, 2.0, 3.0}, WindowStatistic::Sum);
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  30
1  80
2  140
3  200
4  260
ptype: Series
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/weigh_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  Shelf bad;
  try {
    auto out3 = bad.weigh({1.0, 2.0, 3.0}, WindowStatistic::Sum);
  } catch (const pluss::Error& e) {
    std::cout << "weigh: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
weigh: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::bounded`](bounded.md): the more general custom-window method this
  builds a fixed, weighted trailing window on top of.
- [`Shelf::ts`](ts.md): the time-series accessor's `rolling()` provides an
  *unweighted* fixed-width rolling window.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="view.html">
    <span class="label">Previous</span>
    <span class="title">view</span>
  </a>
  <a class="next-link" href="window.html">
    <span class="label">Next</span>
    <span class="title">window</span>
  </a>
</div>

