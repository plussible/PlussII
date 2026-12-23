<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9eee5ee92e69 -->

# DataFrame::plot3d

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFramePlot3DAccessor DataFrame::plot3d() const
DataFramePlot3DAccessor DataFrame::plot3d(const DataFramePlotOptions& options) const
```

## What It Does

Enters the 3D charting accessor bound to the current frame — 3D scatter, 3D line, a
3D (bivariate) histogram, and aggregated surface/wireframe meshes, for genuinely
three-axis data. Like [`plot()`](plot.md), `plot3d()` itself draws nothing: it binds
the frame (and optional shared chart-wide `options`) and hands back an accessor whose
methods each return a `pluss::pl::Studio` figure — the same `PlussPl` figure type
`plot()`'s 2D accessor returns, documented in `PlussPl`'s own reference.

Every one of the accessor's methods has its own dedicated, example-rich reference
page — start at the
[DataFramePlot3DAccessor API Reference](../../dataframe_plot3d_accessor_api_reference)
and use its left sidebar to jump straight to any method (`scatter`, `line`, `hist`,
`surface`, `wireframe`).

- `plot3d()` covers only genuinely three-dimensional chart kinds (3D scatter, 3D
  line, 3D histogram, surface, wireframe); use [`plot()`](plot.md) for every 2D
  chart kind instead.
- Every chart method returns a `pluss::pl::Studio`; that type's own methods are
  documented in `PlussPl`'s reference, not here.
- Every axis feature is converted to a numeric value before plotting: a `Series`
  feature is used as-is, a `Timeline`/`TimeIndex` feature is converted to epoch
  nanoseconds, and a `Note` feature is cast to numbers (text that doesn't parse as a
  number becomes `NaN` rather than throwing outright). See each method's own page
  for the exact conversion rule and throw text.
- `surface()` and `wireframe()` build their grid via `DataFrame::pivot_table()`
  internally. That means they inherit pivot aggregation behavior, but the final rendered
  grid still has to become numeric for plotting — see
  [`surface()`](../dataframe-plot3d/surface.md)'s notes for the exact conversion rules.

## Parameters

**options** (`const DataFramePlotOptions&`, optional)

Chart-wide defaults shared across every 3D chart drawn from the returned accessor —
the same options [`plot()`](plot.md) accepts. Omit it to use the accessor's
built-in defaults.

## Returns

`DataFramePlot3DAccessor`
    An accessor bound to the current frame (and, if given, `options`). Its methods
    (`.scatter()`, `.line()`, `.hist()`, `.surface()`, `.wireframe()`) each build and
    return a `pluss::pl::Studio` figure.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Enter the 3D plotting accessor and draw a 3D scatter chart.

<!-- example: table/reference/dataframe/plot3d_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  using namespace pluss::table;

  auto points = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"y", Shelf(pluss::make_series({4.0, 3.0, 2.0}))},
      {"z", Shelf(pluss::make_series({2.0, 5.0, 4.0}))},
  });

  auto chart = points.plot3d().scatter("x", "y", "z");
  chart.save_png("points_3d.png");
  std::cout << "panes: " << chart.panes().size() << ", traces in the first: " << chart.panes().front().trace_count() << "\n";
  return 0;
}
```

Output

```text
panes: 1, traces in the first: 1
```
<!-- /example -->

### Example 2

Share chart-wide options (a wider figure) across a 3D chart.

<!-- example: table/reference/dataframe/plot3d_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto points = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"y", Shelf(pluss::make_series({4.0, 3.0, 2.0}))},
      {"z", Shelf(pluss::make_series({2.0, 5.0, 4.0}))},
  });
  DataFramePlotOptions options;
  options.width = 900.0;

  auto chart = points.plot3d(options).scatter("x", "y", "z");
  std::cout << "panes: " << chart.panes().size() << ", traces in the first: " << chart.panes().front().trace_count() << "\n";
  return 0;
}
```

Output

```text
panes: 1, traces in the first: 1
```
<!-- /example -->

### Example 3

Draw an aggregated surface mesh instead — see [`surface()`](../dataframe-plot3d/surface.md) for the full grid-construction rules.

<!-- example: table/reference/dataframe/plot3d_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"depth_m", Shelf(pluss::make_series({10.0, 10.0, 20.0, 20.0}))},
      {"hour",    Shelf(pluss::make_series({0.0, 12.0, 0.0, 12.0}))},
      {"temp_c",  Shelf(pluss::make_series({18.0, 20.0, 15.0, 16.5}))},
  });

  auto surface_chart = readings.plot3d().surface("hour", "depth_m", "temp_c");
  surface_chart.save_svg("temp_surface.svg");
  std::cout << "panes: " << surface_chart.panes().size() << ", traces in the first: " << surface_chart.panes().front().trace_count() << "\n";
  return 0;
}
```

Output

```text
panes: 1, traces in the first: 1
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/plot3d_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

    auto points = DataFrame({
        {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
        {"y", Shelf(pluss::make_series({4.0, 3.0, 2.0}))},
        {"z", Shelf(pluss::make_series({2.0, 5.0, 4.0}))},
    });
    DataFramePlotOptions options;
    options.width = 900.0;
  DataFrame bad;
  try {
      auto chart = bad.plot3d(options).scatter("x", "y", "z");
  } catch (const pluss::Error& e) {
    std::cout << "plot3d: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
plot3d: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::plot`](plot.md): the 2D counterpart to this accessor.
- [`DataFrame::matrix`](matrix.md): the raw numeric matrix behind a frame, for
  lower-level access outside the plotting accessors.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="plot.html">
    <span class="label">Previous</span>
    <span class="title">plot</span>
  </a>
  <a class="next-link" href="pow.html">
    <span class="label">Next</span>
    <span class="title">pow</span>
  </a>
</div>

