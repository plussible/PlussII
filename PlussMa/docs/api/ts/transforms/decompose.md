<!-- generated from decompose.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# `pluss::subsp::stats::ts::decompose`

Splits a series into a trend, a seasonal part that repeats every period, and a residual.

## Signature

```cpp
ts::Decomposition ts::decompose(const pluss::Series& x, std::int64_t period,
                                const ts::DecomposeOptions& options = {},
                                pluss::Config cfg = {});
```

## What It Does

`decompose` is the classical seasonal decomposition. It answers "how much of this series is a slow movement, how much is a pattern that comes back every `period` values, and what is left". Call it on monthly, weekly or daily data whose pattern repeats at a known length, to see the pattern on its own or to remove it before modelling.

The trend is a centred moving average over one period. For an even period the average takes the two windows that straddle each value and gives the outermost values half weight, so the average is still centred. The trend is therefore missing (`NaN`) for the first and the last `period / 2` values, and the residual is missing with it. The seasonal part is found by taking, for each position in the period, the mean of the detrended values at that position, then centring those means so that they average to 0 (additive model) or 1 (multiplicative model). The residual is what remains.

The model, set in [`DecomposeOptions`](DecomposeOptions.md), decides how the three parts combine: observed = trend + seasonal + residual for the additive model, and observed = trend × seasonal × residual for the multiplicative one. Use the multiplicative model when the swing of the pattern grows with the level of the series, and the additive one when the swing stays about the same size.

## Parameters

`const pluss::Series& x`
: A one-dimensional series of finite values in time order. It needs at least two full periods of values.

`std::int64_t period`
: The number of values after which the pattern repeats, at least 2. A longer period means a smoother trend and more missing values at each end.

`const ts::DecomposeOptions& options`
: The model, additive by default. See [`DecomposeOptions`](DecomposeOptions.md).

`pluss::Config cfg`
: The element type and device of the result, 64-bit floating point on the CPU by default.

## Returns

A [`Decomposition`](Decomposition.md) with the observed values, the trend, the seasonal part, the residual, and the one repeating cycle of the seasonal part.

## Errors

- `x` must be a defined one-dimensional series.
- `period` must be at least 2.
- `x` needs at least `2 * period` values.
- Every value must be finite: fill or drop missing values first.
- The multiplicative model needs every value to be greater than 0.

## Practical Examples

Checklist: the additive model on a clean pattern (Example 1), an even period on a noisy series (Example 2), an odd period and how many values the trend loses (Example 3), the multiplicative model (Example 4), the parts adding back to the observed values (Example 5), the cycle (Example 6), and the three errors (Examples 7 to 9).

### Example 1

Twelve values made of a straight rise plus a pattern of length four. The pattern is recovered exactly, the trend is the rise, and the residual is zero where the trend exists.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ts = pluss::subsp::stats::ts;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto rise = pluss::series::linspace(10.0, 21.0, 12, as_f64());
  const auto pattern = pluss::make_series(std::vector<double>{2, -1, -3, 2, 2, -1, -3, 2, 2, -1, -3, 2}, {12}, as_f64());
  const auto d = ts::decompose(rise.add(pattern), 4);
  out.writeln("observed ", d.observed);
  out.writeln("trend    ", d.trend);
  out.writeln("seasonal ", d.seasonal);
  out.writeln("residual ", d.residual);
}
```

Output

```text
observed  [12, 10, 9, 15, 16, 14, 13, 19, 20, 18, 17, 23]
trend     [nan, nan, 12, 13, 14, 15, 16, 17, 18, 19, nan, nan]
seasonal  [2, -1, -3, 2, 2, -1, -3, 2, 2, -1, -3, 2]
residual  [nan, nan, 0, 0, 0, 0, 0, 0, 0, 0, nan, nan]
```

### Example 2

Two years of monthly-style values with a period of six and a small wiggle on top. The trend and the seasonal part stay close to what was put in, and the residual holds the wiggle.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ts = pluss::subsp::stats::ts;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto t = pluss::series::arange(0.0, 18.0, 1.0, as_f64());
  const auto pattern = pluss::make_series(std::vector<double>{4, 1, -2, -4, -1, 2, 4, 1, -2, -4, -1, 2, 4, 1, -2, -4, -1, 2}, {18}, as_f64());
  const auto wiggle = t.mul(7.0).sin().mul(0.3);
  const auto d = ts::decompose(t.mul(0.5).add(50.0).add(pattern).add(wiggle), 6);
  out.writeln("trend    ", d.trend);
  out.writeln("seasonal ", d.seasonal);
  out.writeln("residual ", d.residual);
  out.writeln("cycle    ", d.seasonal_cycle);
}
```

Output

```text
trend     [nan, nan, nan, 51.59, 52.03, 52.45, 52.90, 53.39, 53.94, 54.52, 55.09, 55.61, 56.08, 56.51, 56.94, nan, nan, nan]
seasonal  [3.97, 0.91, -2.11, -3.91, -0.91, 2.05, 3.97, 0.91, -2.11, -3.91, -0.91, 2.05, 3.97, 0.91, -2.11, -3.91, -0.91, 2.05]
residual  [nan, nan, nan, 0.07, -0.04, -0.13, -0.15, -0.09, 0.01, -0.06, 0.06, 0.14, 0.16, 0.11, 0.00, nan, nan, nan]
cycle     [3.97, 0.91, -2.11, -3.91, -0.91, 2.05]
```

### Example 3

An odd period has a plain centred average, so the trend loses `period / 2` values (rounded down) at each end: one value at each end for a period of three.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ts = pluss::subsp::stats::ts;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto x = pluss::make_series(std::vector<double>{1, 2, 3, 2, 3, 4, 3, 4, 5}, {9}, as_f64());
  const auto d = ts::decompose(x, 3);
  out.writeln("trend    ", d.trend);
  out.writeln("seasonal ", d.seasonal);
  out.writeln("residual ", d.residual);
}
```

Output

```text
trend     [nan, 2, 2.3333333333333335, 2.6666666666666665, 3, 3.3333333333333335, 3.6666666666666665, 4, nan]
seasonal  [-0.6666666666666665, 0, 0.6666666666666665, -0.6666666666666665, 0, 0.6666666666666665, -0.6666666666666665, 0, 0.6666666666666665]
residual  [nan, 0, 0, 0, 0, 0, 0, 0, nan]
```

### Example 4

The multiplicative model, for a series whose pattern grows with its level. The seasonal part now averages to 1 over one period, and the residual is a ratio close to 1.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ts = pluss::subsp::stats::ts;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto level = pluss::series::linspace(100.0, 210.0, 12, as_f64());
  const auto factor = pluss::make_series(std::vector<double>{1.2, 0.9, 0.7, 1.2, 1.2, 0.9, 0.7, 1.2, 1.2, 0.9, 0.7, 1.2}, {12}, as_f64());
  ts::DecomposeOptions options;
  options.model = ts::DecomposeModel::Multiplicative;
  const auto d = ts::decompose(level.mul(factor), 4, options);
  out.writeln("seasonal ", d.seasonal);
  out.writeln("cycle    ", d.seasonal_cycle);
  out.writeln("residual ", d.residual);
}
```

Output

```text
seasonal  [1.206, 0.907, 0.696, 1.190, 1.206, 0.907, 0.696, 1.190, 1.206, 0.907, 0.696, 1.190]
cycle     [1.206, 0.907, 0.696, 1.190]
residual  [nan, nan, 0.999, 0.999, 1.000, 1.001, 1.000, 1.001, 0.999, 0.999, nan, nan]
```

### Example 5

The three parts add back to the observed values wherever the trend exists, so removing the seasonal part leaves a seasonally adjusted series.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ts = pluss::subsp::stats::ts;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto x = pluss::make_series(std::vector<double>{12, 10, 9, 15, 16, 14, 13, 19, 20, 18, 17, 23}, {12}, as_f64());
  const auto d = ts::decompose(x, 4);
  out.writeln("observed          ", d.observed);
  out.writeln("trend+seasonal+res", d.trend.add(d.seasonal).add(d.residual));
  out.writeln("adjusted          ", d.observed.sub(d.seasonal));
}
```

Output

```text
observed           [12.00, 10.00, 9.00, 15.00, 16.00, 14.00, 13.00, 19.00, 20.00, 18.00, 17.00, 23.00]
trend+seasonal+res [nan, nan, 9.00, 15.00, 16.00, 14.00, 13.00, 19.00, 20.00, 18.00, nan, nan]
adjusted           [10.00, 11.00, 12.00, 13.00, 14.00, 15.00, 16.00, 17.00, 18.00, 19.00, 20.00, 21.00]
```

### Example 6

The seasonal cycle holds one value for each position of the period, starting at the position of the first observation. Its length is the period, and its values repeat through `seasonal`.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ts = pluss::subsp::stats::ts;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto x = pluss::make_series(std::vector<double>{12, 10, 9, 15, 16, 14, 13, 19, 20, 18, 17, 23}, {12}, as_f64());
  const auto d = ts::decompose(x, 4);
  out.writeln("period 4, cycle length", d.seasonal_cycle.numel());
  out.writeln("cycle    ", d.seasonal_cycle);
  out.writeln("seasonal ", d.seasonal);
}
```

Output

```text
period 4, cycle length 4
cycle     [2, -1, -3, 2]
seasonal  [2, -1, -3, 2, 2, -1, -3, 2, 2, -1, -3, 2]
```

### Example 7

Fewer than two full periods, and a period below 2, are refused.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ts = pluss::subsp::stats::ts;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto x = pluss::make_series(std::vector<double>{1, 2, 3, 4, 5, 6, 7}, {7}, as_f64());
  for (const std::int64_t period : {4, 1}) {
    try {
      ts::decompose(x, period);
    } catch (const pluss::Error& e) {
      out.writeln("period", period, "->", e.message());
    }
  }
}
```

Output

```text
period 4 -> subsp::stats::ts::decompose: at least two full periods of values are needed
period 1 -> subsp::stats::ts::decompose: the period must be at least 2
```

### Example 8

A missing value is refused: fill or drop it first.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

namespace ts = pluss::subsp::stats::ts;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto x = pluss::make_series(std::vector<double>{1, 2, std::nan(""), 4, 5, 6, 7, 8}, {8}, as_f64());
  try {
    ts::decompose(x, 3);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
subsp::stats::ts::decompose: the values must be finite; fill or drop the missing ones first
```

### Example 9

The multiplicative model divides by the trend and the seasonal part, so every value must be positive.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ts = pluss::subsp::stats::ts;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto x = pluss::make_series(std::vector<double>{3, 2, 0, 4, 3, 2, 5, 3}, {8}, as_f64());
  ts::DecomposeOptions options;
  options.model = ts::DecomposeModel::Multiplicative;
  try {
    ts::decompose(x, 3, options);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
subsp::stats::ts::decompose: the multiplicative model needs positive values
```

## See Also

- [`DecomposeOptions`](DecomposeOptions.md): additive or multiplicative
- [`Decomposition`](Decomposition.md): what comes back
- [`rolling_mean`](rolling_mean.md): a moving average without the seasonal split
