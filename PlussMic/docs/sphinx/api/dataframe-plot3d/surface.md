<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a1dacd94eed0 -->

# DataFramePlot3DAccessor::surface

[Back to DataFramePlot3DAccessor API Reference](../../dataframe_plot3d_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio DataFramePlot3DAccessor::surface(
    std::string_view x_feature,
    std::string_view y_feature,
    std::string_view z_feature,
    DataFrame::GroupOp op = DataFrame::GroupOp::Mean,
    const Surface3DPlotOptions& options = {}) const
```

## What It Does

Draws a continuous 3D surface mesh over an aggregated grid: `y_feature`'s distinct values
become the grid's rows, `x_feature`'s distinct values become the grid's columns, and each
cell's height is `z_feature` aggregated (using `op`) across every row sharing that
`(x, y)` combination. Internally this is built by calling
`frame_.pivot_table(y_feature, x_feature, z_feature, op, /*dropnull_keys=*/true,
/*render=*/false)` — the same pivot machinery [`DataFramePlotAccessor::heatmap`](../dataframe-plot/heatmap.md)'s
grouped mode uses, but the resulting grid is rendered as a 3D mesh instead of a flat
2D color grid.

See [`line()`](line.md) for the shared `Studio`-return / no-`cout` mechanics and the full
`Plot3DSceneOptions`/`Plot3DTraceOptions` layering explanation — this page only covers what
is specific to `surface()`.

```{important} plot3d still needs a numeric grid even though pivot_table is broader now
`pivot_table()` now supports the full grouped aggregation set here too, including `Std`,
`Var`, and `Mode`. The 3D renderer is narrower for a different reason: after pivoting, the
result still has to become a numeric z-grid. Numeric reductions (`Sum`, `Mean`, `Median`,
`Min`, `Max`, `Std`, `Var`) therefore still require `z_feature` to be numeric. `Mode` is
only meaningful here when the pivoted result can still be converted to numeric values for
plotting.
```

```{note} How each axis gets its grid coordinates
The **y-axis** comes from the pivoted table's row labels (the distinct `y_feature`
values): if a label converts to a finite number, that number is used directly as the
y-coordinate; otherwise (categorical/text `y_feature` values) the row falls back to its
positional index (`0`, `1`, `2`, ...) instead. The **x-axis** comes from the pivoted
table's column names (the distinct `x_feature` values, stringified): each name is parsed
with `strtod` — if the entire string parses cleanly as a number, that's the x-coordinate;
otherwise it falls back to its positional column index the same way. In practice this
means a numeric `x_feature`/`y_feature` produces a genuinely numeric, meaningfully-spaced
grid, while a categorical one produces evenly spaced integer positions — visually similar
to [`surface()`](surface.md)'s grid always being "rectangular" regardless of the original
features' actual value distribution.
```

```{note} Rows where x_feature or y_feature is invalid are silently dropped
`pivot_table()` is always called with `dropnull_keys = true` here — a row whose
`x_feature` or `y_feature` value is invalid (masked/null) is excluded from the pivot
entirely, rather than becoming its own `"NULL"` row or column.
```

```{note} Missing (x, y) combinations fill to zero, not NaN
Once the pivot grid is built, any `(x, y)` cell with no matching rows at all becomes
non-finite in the underlying aggregation and is then replaced with `0` before rendering —
the same zero-fill behavior documented for [`heatmap()`](../dataframe-plot/heatmap.md)'s
grouped mode, not the `NaN`-gap behavior of [`parallel()`](../dataframe-plot/parallel.md).
```

- Numeric aggregations (everything but `Count`/`Ndistinct`) require `z_feature` to already be
  a numeric `Series`.
- `Mode` follows `pivot_table()`'s broader semantics, but only makes sense here when the
  resulting mode values still convert numerically for plotting.
- x/y grid coordinates are parsed-as-number-or-positional-fallback — see the note above.
- Rows with an invalid `x_feature`/`y_feature` are dropped; missing `(x, y)` cells fill to
  `0`, not `NaN`.
- Returns a `pluss::pl::Studio` — see [`line()`](line.md)'s important callout for how to
  view or save the result.

## Parameters

**x_feature** (`std::string_view`)

Feature whose distinct values become the grid's columns (x-axis).

**y_feature** (`std::string_view`)

Feature whose distinct values become the grid's rows (y-axis).

**z_feature** (`std::string_view`)

Feature aggregated into each grid cell's height.

**op** (`DataFrame::GroupOp`, default `Mean`)

The aggregation applied per cell — see the important callout above for which values
are actually supported.

**options** (`Surface3DPlotOptions`)

| Option | Default | Purpose |
|---|---|---|
| `scene` | Pane defaults | Camera, theme, lighting, and grid settings. |
| `trace` | Trace defaults | Surface shading and material settings. |

The same shared options documented in full on [`line()`](line.md); `surface()` has no
fields of its own beyond these two.

## Returns

`pluss::pl::Studio`
    A figure with one 3D pane containing a single continuous surface-mesh trace over the
    aggregated grid.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Default `op` (`Mean`): a numeric x/y grid, aggregated by mean.

<!-- example: table/reference/dataframe_plot3d/surface_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"depth_m", Shelf(pluss::make_series({10.0, 10.0, 20.0, 20.0, 30.0, 30.0}))},
      {"hour",    Shelf(pluss::make_series({0.0, 12.0, 0.0, 12.0, 0.0, 12.0}))},
      {"temp_c",  Shelf(pluss::make_series({18.0, 20.0, 15.0, 16.5, 12.0, 12.5}))},
  });

  auto chart = readings.plot3d().surface("hour", "depth_m", "temp_c");
  chart.save_svg("temp_surface.svg");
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

A different aggregation (`Max`).

<!-- example: table/reference/dataframe_plot3d/surface_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"depth_m", Shelf(pluss::make_series({10.0, 10.0, 20.0, 20.0, 30.0, 30.0}))},
      {"hour",    Shelf(pluss::make_series({0.0, 12.0, 0.0, 12.0, 0.0, 12.0}))},
      {"temp_c",  Shelf(pluss::make_series({18.0, 20.0, 15.0, 16.5, 12.0, 12.5}))},
  });
  auto chart = readings.plot3d().surface("hour", "depth_m", "temp_c", DataFrame::GroupOp::Max);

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

A categorical `x_feature`: falls back to evenly spaced positional x-coordinates instead of parsed numeric values.

<!-- example: table/reference/dataframe_plot3d/surface_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = DataFrame({
      {"site",   Shelf(pluss::make_note({"north", "north", "south", "south"}))},
      {"depth_m", Shelf(pluss::make_series({10.0, 20.0, 10.0, 20.0}))},
      {"temp_c",  Shelf(pluss::make_series({18.0, 15.0, 19.0, 16.0}))},
  });

  auto chart = tagged.plot3d().surface("site", "depth_m", "temp_c");
  chart.save_pdf("site_surface.pdf");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 4

Missing `(x, y)` combinations fill to zero.

<!-- example: table/reference/dataframe_plot3d/surface_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sparse = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0}))},
      {"y", Shelf(pluss::make_series({1.0, 2.0}))},
      {"z", Shelf(pluss::make_series({5.0, 8.0}))},
  });

  auto chart = sparse.plot3d().surface("x", "y", "z");

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 5

`Std` is now supported, producing a sample-standard-deviation grid.

<!-- example: table/reference/dataframe_plot3d/surface_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto repeated = DataFrame({
      {"depth_m", Shelf(pluss::make_series({10.0, 10.0, 10.0, 10.0, 20.0, 20.0, 20.0, 20.0}))},
      {"hour",    Shelf(pluss::make_series({0.0, 0.0, 12.0, 12.0, 0.0, 0.0, 12.0, 12.0}))},
      {"temp_c",  Shelf(pluss::make_series({18.0, 20.0, 15.0, 19.0, 14.0, 15.0, 11.0, 13.0}))},
  });

  auto chart = repeated.plot3d().surface("hour", "depth_m", "temp_c", DataFrame::GroupOp::Std);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 6

A `Plot3DSceneOptions` scene preset applied to the surface.

<!-- example: table/reference/dataframe_plot3d/surface_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"depth_m", Shelf(pluss::make_series({10.0, 10.0, 20.0, 20.0, 30.0, 30.0}))},
      {"hour",    Shelf(pluss::make_series({0.0, 12.0, 0.0, 12.0, 0.0, 12.0}))},
      {"temp_c",  Shelf(pluss::make_series({18.0, 20.0, 15.0, 16.5, 12.0, 12.5}))},
  });
  Surface3DPlotOptions options;
  options.scene.preset = pluss::pl::flash::ScenePreset3D::Topology;

  auto chart = readings.plot3d().surface("hour", "depth_m", "temp_c", DataFrame::GroupOp::Mean, options);
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 7

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_plot3d/surface_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"depth_m", Shelf(pluss::make_series({10.0, 10.0, 20.0, 20.0, 30.0, 30.0}))},
      {"hour",    Shelf(pluss::make_series({0.0, 12.0, 0.0, 12.0, 0.0, 12.0}))},
      {"temp_c",  Shelf(pluss::make_series({18.0, 20.0, 15.0, 16.5, 12.0, 12.5}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot3d().surface("hour", "depth_m", "temp_c");
  } catch (const pluss::Error& e) {
    std::cout << "surface: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
surface: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFramePlot3DAccessor::wireframe`](wireframe.md): the identical grid construction,
  rendered as mesh edges instead of a filled surface.
- [`DataFramePlot3DAccessor::hist`](hist.md): a binned-count grid instead of an
  aggregated-value grid, with `as_surface = true` producing a visually similar mesh.
- [`DataFramePlotAccessor::heatmap`](../dataframe-plot/heatmap.md): the 2D counterpart,
  reusing the same `pivot_table()`-based grouped mode.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="scatter.html">
    <span class="label">Previous</span>
    <span class="title">scatter</span>
  </a>
  <a class="next-link" href="wireframe.html">
    <span class="label">Next</span>
    <span class="title">wireframe</span>
  </a>
</div>

