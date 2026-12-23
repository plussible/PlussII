<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9fb0e5edfda2 -->

# ShelfPlotAccessor::lag

[Back to ShelfPlotAccessor API Reference](../../shelf_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio ShelfPlotAccessor::lag(const LagPlotOptions& options = {}) const
```

## What It Does

Draws a lag plot for the bound shelf's values: a scatter of `x(t)` against
`x(t + lag)` — the single-series specialization of
[`DataFramePlotAccessor::lag`](../../api/dataframe-plot/lag.md), which on the 2D accessor
requires naming a feature; here the bound shelf is always the one and only feature
lagged.

```{note} At least two data points are required
Same as the 2D accessor: a shelf with fewer than two rows throws
`"flash::lagplot requires at least two points"`.
```

- The bound shelf is always the single lagged feature — there is no feature-name argument
  the way the 2D accessor's `lag()` has.
- `lag` is clamped to `[1, n - 1]`, never throwing for an out-of-range request.
- A shelf with fewer than two rows throws before any point is drawn.
- Returns a `pluss::pl::Studio` — see [`line()`](line.md) for how to view or save the
  result.

## Parameters

**options** (`LagPlotOptions`)

The identical options documented on
[`DataFramePlotAccessor::lag`](../../api/dataframe-plot/lag.md) (`lag`,
`max_points`, `marker_area`, `trace_width`).

## Returns

`pluss::pl::Studio`
    A figure with one pane containing a single scatter ("cloud") trace of `x(t)` vs.
    `x(t + lag)`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Default options (`lag = 1`).

<!-- example: table/reference/shelf_plot/lag_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto level = Shelf(pluss::make_series({10.0, 10.5, 11.0, 10.8, 11.2, 11.5, 11.3, 11.8}));
  level = level.name("level");

  auto chart = level.plot().lag();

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

An explicit `LagPlotOptions` with a larger lag.

<!-- example: table/reference/shelf_plot/lag_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto level = Shelf(pluss::make_series({10.0, 10.5, 11.0, 10.8, 11.2, 11.5, 11.3, 11.8}));
  LagPlotOptions options;
  options.lag = 3;

  auto chart = level.plot().lag(options);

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

<!-- example: table/reference/shelf_plot/lag_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto level = Shelf(pluss::make_series({10.0, 10.5, 11.0, 10.8, 11.2, 11.5, 11.3, 11.8}));
  level = level.name("level");
  Shelf bad;
  try {
    auto chart = bad.plot().lag();
  } catch (const pluss::Error& e) {
    std::cout << "lag: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lag: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::lag`](../../api/dataframe-plot/lag.md): the method this
  delegates to.
- [`ShelfPlotAccessor::act`](act.md): every lag's correlation coefficient at once, instead
  of one lag's raw scatter.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="hist.html">
    <span class="label">Previous</span>
    <span class="title">hist</span>
  </a>
  <a class="next-link" href="line.html">
    <span class="label">Next</span>
    <span class="title">line</span>
  </a>
</div>

