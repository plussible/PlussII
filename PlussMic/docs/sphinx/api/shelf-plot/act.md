<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6b7b63e8db79 -->

# ShelfPlotAccessor::act

[Back to ShelfPlotAccessor API Reference](../../shelf_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio ShelfPlotAccessor::act(const ActPlotOptions& options = {}) const
```

## What It Does

Draws an autocorrelation plot for the bound shelf's values — the single-series
specialization of [`DataFramePlotAccessor::act`](../../api/dataframe-plot/act.md), which on
the 2D accessor requires naming a feature; here the bound shelf is always the one and only
feature autocorrelated.

```{note} At least three data points are required
Same as the 2D accessor: a shelf with fewer than three rows throws
`"flash::acfplot requires at least three points"`.
```

- The bound shelf is always the single autocorrelated feature — there is no feature-name
  argument the way the 2D accessor's `act()` has.
- Lag `0` is never shown; spikes start at lag `1`.
- `max_lag` is clamped to `[1, n - 1]`, never throwing for an over-large request.
- Returns a `pluss::pl::Studio` — see [`line()`](line.md) for how to view or save the
  result.

## Parameters

**options** (`ActPlotOptions`)

The identical options documented on
[`DataFramePlotAccessor::act`](../../api/dataframe-plot/act.md) (`max_lag`,
`show_confidence_band`, `confidence_level`, `trace_width`).

## Returns

`pluss::pl::Studio`
    A figure with one pane containing one autocorrelation spike per lag, a zero reference
    line, and (when enabled) two confidence-band reference lines.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Default options.

<!-- example: table/reference/shelf_plot/act_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  std::vector<double> wave;
  for (int i = 0; i < 60; ++i) {
    wave.push_back(std::sin(static_cast<double>(i) * 0.5) + 0.1 * (i % 3));
  }

  auto signal = Shelf(pluss::make_series(wave));
  signal = signal.name("signal");

  auto chart = signal.plot().act();

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 2

An explicit `ActPlotOptions`, narrowing `max_lag` and using a stricter `confidence_level`.

<!-- example: table/reference/shelf_plot/act_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <cmath>
#include <iostream>
#include <vector>

int main() {
  using namespace pluss::table;

  std::vector<double> wave;
  for (int i = 0; i < 60; ++i) {
    wave.push_back(std::sin(static_cast<double>(i) * 0.5) + 0.1 * (i % 3));
  }

  auto signal = Shelf(pluss::make_series(wave));
  signal = signal.name("signal");
  ActPlotOptions options;
  options.max_lag = 12;
  options.confidence_level = 0.99;

  auto chart = signal.plot().act(options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_plot/act_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  std::vector<double> wave;
  for (int i = 0; i < 60; ++i) {
    wave.push_back(std::sin(static_cast<double>(i) * 0.5) + 0.1 * (i % 3));
  }

  auto signal = Shelf(pluss::make_series(wave));
  signal = signal.name("signal");
  Shelf bad;
  try {
    auto chart = bad.plot().act();
  } catch (const pluss::Error& e) {
    std::cout << "act: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
act: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::act`](../../api/dataframe-plot/act.md): the method this
  delegates to.
- [`ShelfPlotAccessor::lag`](lag.md): a single lag's scatter plot, rather than every lag's
  correlation.
- [`ShelfPlotAccessor::bootstrap`](bootstrap.md): another single-feature diagnostic, based
  on resampling rather than lags.

<div class="pluss-inline-prev-next">
  <a class="next-link" href="area.html">
    <span class="label">Next</span>
    <span class="title">area</span>
  </a>
</div>

