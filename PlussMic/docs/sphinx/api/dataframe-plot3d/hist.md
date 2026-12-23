<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2c0ee9a1083c -->

# DataFramePlot3DAccessor::hist

[Back to DataFramePlot3DAccessor API Reference](../../dataframe_plot3d_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio DataFramePlot3DAccessor::hist(
    std::string_view x_feature,
    std::string_view y_feature,
    const Hist3DPlotOptions& options = {}) const
```

## What It Does

Draws a 3D (bivariate) histogram: `x_feature` and `y_feature` are jointly binned into a
`bins_x` × `bins_y` grid over their combined ranges, and each grid cell's count (or, with
`normalize = true`, its share of the total) becomes that cell's height. By default this
height is rendered as a field of vertical bars — one per grid cell — but `options` can
switch the same underlying grid to a continuous surface or a wireframe mesh instead. This
is the two-feature analog of [`DataFramePlotAccessor::hist`](../dataframe-plot/hist.md),
which bins a single feature into a 2D bar chart.

See [`line()`](line.md) for the shared `Studio`-return / no-`cout` mechanics, feature-to-
axis conversion rules, and the full `Plot3DSceneOptions`/`Plot3DTraceOptions` layering
explanation — this page only covers what's specific to `hist()`.

- `bins_x`/`bins_y` are floored to `4`; `smooth_passes` is floored to `1`.
- `normalize` divides by the grid total only when that total is finite and positive;
  otherwise raw counts pass through unchanged.
- The render shape is `as_wireframe` → `as_surface` → default bars, checked in that fixed
  order — see the note above.
- Returns a `pluss::pl::Studio` — see [`line()`](line.md)'s important callout for how to
  view or save the result.

## Parameters

**x_feature**, **y_feature** (`std::string_view`, both required)

The two numeric features jointly binned into the grid. Both must resolve to numeric
values — see [`line()`](line.md)'s note on feature-to-axis conversion.

**options** (`Hist3DPlotOptions`)

| Option | Default | Purpose |
|---|---|---|
| `bins_x` | 26 | Number of bins along x; at least 4 are used. |
| `bins_y` | 20 | Number of bins along y; at least 4 are used. |
| `normalize` | false | Divide cells by the total count. |
| `smooth` | false | Smooth the grid before rendering. |
| `smooth_passes` | 1 | Number of smoothing passes; at least 1 is used. |
| `as_surface` | false | Draw a continuous surface. |
| `as_wireframe` | false | Draw a wireframe; takes precedence over `as_surface`. |
| `scene` | Pane defaults | Camera, theme, lighting, and grid settings. |
| `trace` | Trace defaults | Trace shading and material settings. |
| `align` | Inner, Auto, pad value 0 | Shared with Catalog plotting; this DataFrame method does not use it. |

`bins_x`/`bins_y` are floored to a minimum of `4` each — a request below that is
silently clamped up, never throwing. `normalize = true` divides every cell by the grid's
total count, turning raw counts into a density-like share (skipped if the total is
non-finite or `0`, in which case the raw counts pass through unchanged). `smooth = true`
applies a smoothing pass to the grid before rendering, repeated `smooth_passes` times
(floored to a minimum of `1`); this softens sharp bin-to-bin jumps at the cost of
blurring the exact counts. `as_wireframe` and `as_surface` control the render shape —
see the note below for exactly how they interact. `align` is present for the same
value-reuse-with-`Catalog::plot3d()` reason as `Scatter3DPlotOptions`'s (see
[`scatter()`](scatter.md)) — inert on `DataFramePlot3DAccessor::hist()` itself.

```{note} Three mutually exclusive render shapes, checked in a fixed order
`as_wireframe` is checked first: if `true`, the grid is drawn as a **wireframe mesh**
(same shape [`wireframe()`](wireframe.md) draws), regardless of `as_surface`. Otherwise,
if `as_surface` is `true`, the grid is drawn as a **continuous surface** (same shape
[`surface()`](surface.md) draws). If neither flag is set (the default for both), the
grid is drawn as a field of **3D bars** — one vertical "spire" per grid cell, the
conventional 3D-histogram look. Setting both flags is legal; `as_wireframe` simply wins.
```

## Returns

`pluss::pl::Studio`
    A figure with one 3D pane containing a single trace over the `bins_x` × `bins_y` grid,
    shaped as bars, a surface, or a wireframe depending on `options`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Default options: the conventional 3D-bar histogram.

<!-- example: table/reference/dataframe_plot3d/hist_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  std::vector<double> xs, ys;
  for (int i = 0; i < 200; ++i) {
    xs.push_back(std::sin(static_cast<double>(i) * 0.1) * 5.0);
    ys.push_back(std::cos(static_cast<double>(i) * 0.13) * 5.0);
  }

  auto samples = DataFrame({
      {"a", Shelf(pluss::make_series(xs))},
      {"b", Shelf(pluss::make_series(ys))},
  });

  auto chart = samples.plot3d().hist("a", "b");
  chart.save_svg("ab_hist3d.svg");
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

`normalize = true`: cell heights become a share of the total instead of a raw count.

<!-- example: table/reference/dataframe_plot3d/hist_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <cmath>
#include <iostream>
#include <vector>

int main() {
  using namespace pluss::table;

  std::vector<double> xs, ys;
  for (int i = 0; i < 200; ++i) {
    xs.push_back(std::sin(static_cast<double>(i) * 0.1) * 5.0);
    ys.push_back(std::cos(static_cast<double>(i) * 0.13) * 5.0);
  }

  auto samples = DataFrame({
      {"a", Shelf(pluss::make_series(xs))},
      {"b", Shelf(pluss::make_series(ys))},
  });
  Hist3DPlotOptions options;
  options.normalize = true;

  auto chart = samples.plot3d().hist("a", "b", options);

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

A coarser grid with smoothing applied.

<!-- example: table/reference/dataframe_plot3d/hist_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <cmath>
#include <iostream>
#include <vector>

int main() {
  using namespace pluss::table;

  std::vector<double> xs, ys;
  for (int i = 0; i < 200; ++i) {
    xs.push_back(std::sin(static_cast<double>(i) * 0.1) * 5.0);
    ys.push_back(std::cos(static_cast<double>(i) * 0.13) * 5.0);
  }

  auto samples = DataFrame({
      {"a", Shelf(pluss::make_series(xs))},
      {"b", Shelf(pluss::make_series(ys))},
  });
  Hist3DPlotOptions coarse;
  coarse.bins_x = 10;
  coarse.bins_y = 10;
  coarse.smooth = true;
  coarse.smooth_passes = 2;

  auto chart = samples.plot3d().hist("a", "b", coarse);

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

`as_surface = true`: the same binned grid, rendered as a continuous surface instead of discrete bars.

<!-- example: table/reference/dataframe_plot3d/hist_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <cmath>
#include <iostream>
#include <vector>

int main() {
  using namespace pluss::table;
  std::vector<double> xs, ys;
  for (int i = 0; i < 200; ++i) {
    xs.push_back(std::sin(static_cast<double>(i) * 0.1) * 5.0);
    ys.push_back(std::cos(static_cast<double>(i) * 0.13) * 5.0);
  }
  Hist3DPlotOptions coarse;
  coarse.bins_x = 10;
  coarse.bins_y = 10;
  coarse.smooth = true;
  coarse.smooth_passes = 2;
  auto samples = DataFrame({
      {"a", Shelf(pluss::make_series(xs))},
      {"b", Shelf(pluss::make_series(ys))},
  });
  Hist3DPlotOptions surface_render;
  surface_render.as_surface = true;

  auto chart = samples.plot3d().hist("a", "b", surface_render);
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

`as_wireframe = true`: the same grid again, this time as a wireframe mesh.

<!-- example: table/reference/dataframe_plot3d/hist_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <cmath>
#include <iostream>
#include <vector>

int main() {
  using namespace pluss::table;

  std::vector<double> xs, ys;
  for (int i = 0; i < 200; ++i) {
    xs.push_back(std::sin(static_cast<double>(i) * 0.1) * 5.0);
    ys.push_back(std::cos(static_cast<double>(i) * 0.13) * 5.0);
  }

  auto samples = DataFrame({
      {"a", Shelf(pluss::make_series(xs))},
      {"b", Shelf(pluss::make_series(ys))},
  });
  Hist3DPlotOptions wire_render;
  wire_render.as_wireframe = true;

  auto chart = samples.plot3d().hist("a", "b", wire_render);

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

Both `as_surface` and `as_wireframe` set: `as_wireframe` wins, per the note above.

<!-- example: table/reference/dataframe_plot3d/hist_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <cmath>
#include <iostream>
#include <vector>

int main() {
  using namespace pluss::table;

  std::vector<double> xs, ys;
  for (int i = 0; i < 200; ++i) {
    xs.push_back(std::sin(static_cast<double>(i) * 0.1) * 5.0);
    ys.push_back(std::cos(static_cast<double>(i) * 0.13) * 5.0);
  }

  auto samples = DataFrame({
      {"a", Shelf(pluss::make_series(xs))},
      {"b", Shelf(pluss::make_series(ys))},
  });
  Hist3DPlotOptions both_flags;
  both_flags.as_surface = true;
  both_flags.as_wireframe = true;

  auto chart = samples.plot3d().hist("a", "b", both_flags);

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

Requesting fewer than 4 bins on either axis is silently clamped, not thrown.

<!-- example: table/reference/dataframe_plot3d/hist_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <cmath>
#include <iostream>
#include <vector>

int main() {
  using namespace pluss::table;

  std::vector<double> xs, ys;
  for (int i = 0; i < 200; ++i) {
    xs.push_back(std::sin(static_cast<double>(i) * 0.1) * 5.0);
    ys.push_back(std::cos(static_cast<double>(i) * 0.13) * 5.0);
  }

  auto samples = DataFrame({
      {"a", Shelf(pluss::make_series(xs))},
      {"b", Shelf(pluss::make_series(ys))},
  });
  Hist3DPlotOptions tiny;
  tiny.bins_x = 1;
  tiny.bins_y = 2;

  auto chart = samples.plot3d().hist("a", "b", tiny);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 8

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_plot3d/hist_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  std::vector<double> xs, ys;
  for (int i = 0; i < 200; ++i) {
    xs.push_back(std::sin(static_cast<double>(i) * 0.1) * 5.0);
    ys.push_back(std::cos(static_cast<double>(i) * 0.13) * 5.0);
  }

  auto samples = DataFrame({
      {"a", Shelf(pluss::make_series(xs))},
      {"b", Shelf(pluss::make_series(ys))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot3d().hist("a", "b");
  } catch (const pluss::Error& e) {
    std::cout << "hist: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
hist: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFramePlot3DAccessor::surface`](surface.md) / [`wireframe`](wireframe.md): the same
  two render shapes `hist()`'s `as_surface`/`as_wireframe` flags borrow, but built from an
  aggregated pivot grid instead of a binned count grid.
- [`DataFramePlotAccessor::hist`](../dataframe-plot/hist.md): the single-feature 2D
  histogram this method generalizes to two features.

<div class="pluss-inline-prev-next">
  <a class="next-link" href="line.html">
    <span class="label">Next</span>
    <span class="title">line</span>
  </a>
</div>

