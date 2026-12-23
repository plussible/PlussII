<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 851cf787a3b3 -->

# DataFrameTsAccessor::weigh

[Back to DataFrameTsAccessor API Reference](../../dataframe_ts_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTsAccessor::weigh(pluss::RangeView<double> weights, WindowStatistic statistic = WindowStatistic::Mean, std::int64_t min_count = 1) const
```

## What It Does

A trailing rolling statistic where each position in the window is scaled by an
explicit weight instead of contributing equally. `weights.size()` fixes the window
size; `weights[0]` applies to the oldest row in the window and `weights.back()`
applies to the current row. Rows at the very start of the series see a
partially-filled window — the missing (not-yet-reached) positions simply don't
contribute, and the remaining weights are **not renormalized to add up to their
original total** beyond dividing by whatever weight total is actually present, so
early rows are naturally computed from fewer, more-recent weights.

`WindowStatistic::Minimum`/`Maximum` ignore the weight *magnitudes* entirely (only
the window width `weights.size()` matters) and fall back to the same trailing
extremum [`rolling()`](rolling.md) computes.

- Unlike an unweighted [`rolling()`](rolling.md), the weights let recent
  observations count more (or less) than older ones within the same window — a
  common building block for smoothing filters distinct from
  [`ewm()`](ewm.md)'s continuously-decaying kernel.
- `Minimum`/`Maximum` only use `weights.size()` as the window width; the actual
  weight values are ignored for those two statistics.
- The result keeps the accessor's original case labels; nothing is dropped or
  re-indexed.

## Parameters

**weights** (`pluss::RangeView<double>`)

The per-position weight kernel, oldest-to-newest. Must not be empty.

**statistic** (`WindowStatistic`, default `Mean`)

`Sum`, `Mean`, `Minimum`, or `Maximum`. (`Var`/`Std`/`Sem`/`Skew`/`Kurtosis` are not
supported by this method.)

**min_count** (`std::int64_t`, default `1`)

Minimum non-null, in-window observations required for a row's output to be
non-`NULL`. Must be between `1` and `weights.size()`.

## Returns

`DataFrame`
    A new frame, same shape and case labels as the accessor's bound features, with
    each feature replaced by its weighted rolling statistic.

## Practical Examples

### Example 1

A 2-element weighted moving average that favors the most recent value.

<!-- example: table/reference/dataframe_ts/weigh_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"load",      Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });

  auto out = readings.features({"load"}).ts().weigh({0.25, 0.75});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | load 
------------
0    | 10   
1    | 17.5 
2    | 16.25
3    | 26.25
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

`WindowStatistic::Minimum` ignores the weight magnitudes entirely — two very different weight vectors of the same size produce identical output.

<!-- example: table/reference/dataframe_ts/weigh_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"load",      Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });
  auto min_a = readings.features({"load"}).ts().weigh({0.25, 0.75}, WindowStatistic::Minimum);
  std::cout << min_a; std::cout << "\n";

  auto min_b = readings.features({"load"}).ts().weigh({5.0, 100.0}, WindowStatistic::Minimum);
  std::cout << min_b; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | load
-----------
0    | 10  
1    | 10  
2    | 15  
3    | 15  
-----------
[4 cs x 1 feat]
===========
     | load
-----------
0    | 10  
1    | 10  
2    | 15  
3    | 15  
-----------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

An empty `weights` list, and an out-of-range `min_count`, each throw.

<!-- example: table/reference/dataframe_ts/weigh_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"load",      Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });
  try {
    auto out = readings.features({"load"}).ts().weigh({});
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }

  try {
    auto out = readings.features({"load"}).ts().weigh({0.25, 0.75}, WindowStatistic::Mean, 3);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::weigh: weights cannot be empty
Shelf::weigh: invalid min_count
```
<!-- /example -->

## See Also

- [`DataFrameTsAccessor::rolling`](rolling.md): the unweighted (equal-contribution)
  trailing window statistic this method generalizes.
- [`DataFrameTsAccessor::ewm`](ewm.md): a different, continuously-decaying weighting
  scheme rather than a fixed, explicit kernel.
- [`DataFrameTsAccessor::bounded`](bounded.md): fully custom window bounds instead
  of a fixed-size weighted kernel.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="timed.html">
    <span class="label">Previous</span>
    <span class="title">timed</span>
  </a>
  <a class="next-link" href="window.html">
    <span class="label">Next</span>
    <span class="title">window</span>
  </a>
</div>

