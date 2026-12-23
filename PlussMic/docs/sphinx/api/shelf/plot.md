<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 07e4a5e49238 -->

# Shelf::plot

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfPlotAccessor Shelf::plot() const
ShelfPlotAccessor Shelf::plot(const DataFramePlotOptions& options) const
```

## What It Does

Enters the single-series charting accessor bound to the current `Shelf` — line, step,
area, scatter, bar, histogram, box, violin, pie, and a handful of diagnostic plots, one
chart kind per method. `plot()` itself draws nothing; it just binds the shelf (and,
optionally, shared chart-wide defaults, the same `DataFramePlotOptions`
[`DataFrame::plot`](../dataframe/plot.md) takes) and hands back an accessor whose methods
each return a `pluss::pl::Studio` — the same figure type every 2D and 3D `DataFrame` chart
method returns.

Every method on the returned accessor works by wrapping the bound shelf (and, for
two-shelf overloads, a second companion shelf) into a small one- or two-column
`DataFrame` and delegating straight into the matching method on
[`DataFramePlotAccessor`](../../dataframe_plot_api_reference) — see the
[ShelfPlotAccessor API Reference](../../shelf_plot_api_reference)'s important callout,
and [`line()`](../shelf-plot/line.md)'s page, for the full naming and row-label rules
that wrapping follows.

- `plot()` never touches or copies the shelf's data beyond what the requested chart needs
  to draw — it is a lightweight accessor, not a materialized copy.
- Every chart method returns a `pluss::pl::Studio`; that type's own methods (theming,
  sizing, legends, exporting) are documented in `PlussPl`'s reference, not here.
- `DataFramePlotOptions::default_x_feature`/`default_hue_feature` have no effect on this
  accessor — see the Parameters section above.
- There is no `Shelf::plot3d` — 3D charting is only available on
  [`DataFrame::plot3d`](../dataframe/plot3d.md).

## Parameters

**options** (`const DataFramePlotOptions&`, optional)

Chart-wide defaults shared across every plot drawn from the returned accessor — tick/label
rotation, figure size, tight layout, and more. `default_x_feature` and `default_hue_feature`
are still accepted (the same value is reused from the `DataFrame` accessor) but have no
effect here, since every `ShelfPlotAccessor` method resolves its own x-axis or hue
explicitly via a second `Shelf` argument rather than a named feature string.

## Returns

`ShelfPlotAccessor`
    An accessor bound to the current shelf (and, if given, `options`). Each of its methods
    (`.line()`, `.scatter()`, `.bar()`, `.hist()`, and so on) builds and returns a
    `pluss::pl::Studio` figure, ready to further customize or save.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Enter the plotting accessor and draw a line chart with default options.

<!-- example: table/reference/shelf/plot_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  revenue = revenue.name("revenue");

  auto chart = revenue.plot().line();
  chart.save_svg("revenue_line.svg");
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

Share chart-wide options (figure size) across every chart drawn from one accessor.

<!-- example: table/reference/shelf/plot_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  DataFramePlotOptions options;
  options.width = 900.0;
  options.height = 500.0;

  auto accessor = revenue.plot(options);
  auto chart = accessor.line();
  chart.save_png("revenue_wide.png");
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

<!-- example: table/reference/shelf/plot_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  revenue = revenue.name("revenue");
  Shelf bad;
  try {
    auto chart = bad.plot().line();
  } catch (const pluss::Error& e) {
    std::cout << "plot: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
plot: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ShelfPlotAccessor API Reference`](../../shelf_plot_api_reference): the full list of
  chart methods available from this accessor.
- [`DataFrame::plot`](../dataframe/plot.md): the multi-feature counterpart this accessor's
  methods delegate into internally.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="percentiles.html">
    <span class="label">Previous</span>
    <span class="title">percentiles</span>
  </a>
  <a class="next-link" href="pow.html">
    <span class="label">Next</span>
    <span class="title">pow</span>
  </a>
</div>

