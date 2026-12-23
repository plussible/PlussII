<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: caec046f4baa -->

# DataFramePlot3DAccessor::line

[Back to DataFramePlot3DAccessor API Reference](../../dataframe_plot3d_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio DataFramePlot3DAccessor::line(
    std::string_view x_feature,
    std::string_view y_feature,
    std::string_view z_feature,
    const Line3DPlotOptions& options = {}) const
```

## What It Does

Draws a single connected 3D path: row `i`'s `(x, y, z)` triple becomes point `i` on the
line, and consecutive rows are joined in **frame row order** — there is no sorting by any
axis first. This is the 3D counterpart of [`DataFramePlotAccessor::line`](../dataframe-plot/line.md),
but every axis here is an explicit, required feature; there is no x-axis-resolution fallback
to row labels the way the 2D accessor has.

This page also establishes mechanics shared by every method on
`DataFramePlot3DAccessor` — [`scatter()`](scatter.md), [`hist()`](hist.md),
[`surface()`](surface.md), and [`wireframe()`](wireframe.md) all work the same way with
respect to `Studio`, feature-to-axis conversion, and the two 3D options described
below.

```{important} Every method returns a Studio, same as the 2D accessor
Nothing is drawn to the console. Every method on `DataFramePlot3DAccessor` builds and
returns a `pluss::pl::Studio`, exactly like every method on the 2D
[`DataFramePlotAccessor`](../dataframe-plot/line.md) — `Studio` has no `operator<<`, so
`std::cout << chart` does not compile. Call `.show()`, `.save_svg(path)`,
`.save_png(path)`, `.save_pdf(path)`, `.to_svg()`, or `.to_pdf()` to actually view or
persist the figure. Every example on this page ends with one of these calls instead of a
`std::cout` block.
```

```{note} How a feature becomes a numeric axis value
Every 3D method resolves each named feature to a plain `double` per row before plotting:
a `Series`-kind feature is used as-is; a `Timeline`- or `TimeIndex`-kind feature is
converted to **epoch nanoseconds** (so a genuine timestamp feature can be used directly as
an `x`/`y`/`z` axis, plotted on a raw nanosecond scale); a `Note`-kind feature is cast to
`Series` (a text-to-number parse, which produces `NaN` for text that doesn't parse as a
number rather than throwing outright). Any other `Shelf` kind throws `"DataFrame::plot:
unsupported Shelf kind for numeric plotting"`. A resolved axis whose length doesn't match
the frame's row count throws `"DataFrame::plot: feature '<name>' length mismatch with
cases"` — note this shared low-level check's message always says `"DataFrame::plot"`, even
when it fires from a `plot3d()` call.
```

- Every axis argument is required — there is no optional-argument or row-label fallback
  here, unlike [`DataFramePlotAccessor::line`](../dataframe-plot/line.md)'s `x_feature`.
- Points are connected strictly in frame row order, never sorted by any axis.
- `Plot3DSceneOptions` and `Plot3DTraceOptions` both apply their fields in a fixed
  preset-then-explicit-override order — see the callouts above; this same layering rule
  applies to every method on this accessor.
- A `Timeline`/`TimeIndex` feature used as an axis is converted to epoch nanoseconds, not
  calendar-aware tick labels.
- Returns a `pluss::pl::Studio` — see the important callout above for how to view or save
  the result.

## Parameters

**x_feature**, **y_feature**, **z_feature** (`std::string_view`, all required)

The three features providing each row's `x`, `y`, and `z` coordinate — see the note
above for how each is converted to a numeric value. Unlike the 2D accessor's `x_feature`
arguments, none of these are optional and there is no frame-row-label fallback.

**options** (`Line3DPlotOptions`)

| Option | Default | Purpose |
|---|---|---|
| `scene` | Pane defaults | Camera, theme, lighting, and grid settings. |
| `trace` | Trace defaults | Line shading, material, width, and transparency. |
| `align` | Inner, Auto, pad value 0 | Shared with Catalog plotting; this DataFrame method does not use it. |

`scene` and `trace` are shared across the 3D plotting methods. The `align` setting
applies to Catalog plotting; this DataFrame method ignores it.


The scene accepts these settings. An unset optional setting leaves the pane default in place.

| Setting | Choices or default | Purpose |
|---|---|---|
| `preset` | Survey, Presentation, Studio, Topology; unset | Sets a coordinated scene style. |
| `theme` | Paper, Ocean, Slate, Mist; unset | Chooses the color theme. |
| `camera_preset` | Spatial, TopDown, Front, Side, Isometric; unset | Chooses a camera angle. |
| `grid_style` | None, Major, MajorMinor; unset | Controls grid lines. |
| `camera` | Unset | Supplies explicit camera settings instead of a preset angle. |
| `lighting` | Unset | Supplies explicit lights instead of a preset rig. |

Explicit camera settings use azimuth −37.5°, elevation 30°, view angle 30°, and orthographic projection by default. Projection can be Perspective or Orthographic. Explicit lighting starts with `clear_first` and `headlight` enabled; `lamp_left`, `lamp_right`, and `sun_key` are disabled by default.


Every field in `Plot3DSceneOptions` is a `std::optional` that defaults to
`std::nullopt`, meaning "leave the pane's built-in default alone." When several
fields *are* set, they're applied in a fixed order, each one layering on top of
(and able to override) whatever came before: **`preset`** first (a coordinated style that sets
a theme, grid style, camera angle, and a lighting rig all at once — see the preset
table below), then **`theme`** (overrides just the color theme), then
**`grid_style`** (`None`, `Major`, or `MajorMinor`), then **`camera_preset`**
(overrides just the camera angle), then **`camera`** (an explicit
`Camera3DOptions`, overriding any preset's angle with exact numbers), then
**`lighting`** (an explicit `Lighting3DOptions`, overriding any preset's lights).
Setting both `camera_preset` and `camera` is legal — `camera` applies last and wins.

| `ScenePreset3D` | Theme | Camera | Lighting |
|---|---|---|---|
| `Survey` | Ocean | Isometric | headlight + left lamp |
| `Presentation` | Paper | perspective, low/wide angle | headlight + right lamp + sun key |
| `Studio` | Slate | Spatial (the library-wide default angle) | headlight + both lamps |
| `Topology` | Mist | TopDown | headlight only |


The trace accepts these settings. An unset optional setting leaves the trace default in place.

| Setting | Choices or default | Purpose |
|---|---|---|
| `preset` | Path, Cloud, Surface, Wireframe, Spire, Volume; unset | Sets a coordinated trace style. |
| `shade` | Faceted, Flat, Smooth; unset | Chooses surface shading. |
| `lighting` | None, Flat, Gouraud; unset | Chooses how the trace responds to light. |
| `material` | Default, Dull, Shiny, Metal; unset | Chooses the material finish. |
| `line_width` | Unset | Sets stroke width. |
| `transparent` | Unset | Controls transparency. |


Same layering rule as `Plot3DSceneOptions`: **`preset`** applies first (a coordinated choice of
shade/lighting/material/width/transparency tuned for one trace shape — `Path` is
tuned for line traces, `Cloud` for scatter, `Surface` for filled meshes,
`Wireframe` for mesh edges, `Spire` for 3D-bar histograms, `Volume` for
translucent solids), then any explicitly-set `shade`, `lighting`, `material`,
`line_width`, or `transparent` fields override just that one aspect of the preset.
None of `line()`'s example calls below set a `preset`, so the pane/trace defaults
(not any preset's values) are what's actually drawn unless noted otherwise.

## Returns

`pluss::pl::Studio`
    A figure with one 3D pane containing a single connected line trace through the `n`
    `(x, y, z)` points, in row order.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Default options: a simple 3D path.

<!-- example: table/reference/dataframe_plot3d/line_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto points = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({4.0, 3.0, 5.0, 2.0}))},
      {"z", Shelf(pluss::make_series({2.0, 5.0, 4.0, 6.0}))},
  });

  auto chart = points.plot3d().line("x", "y", "z");
  chart.save_svg("path3d.svg");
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

A `Line3DPlotOptions` with a scene preset for a presentation-style camera and theme.

<!-- example: table/reference/dataframe_plot3d/line_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto points = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({4.0, 3.0, 5.0, 2.0}))},
      {"z", Shelf(pluss::make_series({2.0, 5.0, 4.0, 6.0}))},
  });
  Line3DPlotOptions options;
  options.scene.preset = pluss::pl::flash::ScenePreset3D::Presentation;

  auto chart = points.plot3d().line("x", "y", "z", options);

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

Overriding just the camera angle with an explicit `Camera3DOptions`, leaving the theme and lighting at their pane defaults.

<!-- example: table/reference/dataframe_plot3d/line_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto points = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({4.0, 3.0, 5.0, 2.0}))},
      {"z", Shelf(pluss::make_series({2.0, 5.0, 4.0, 6.0}))},
  });
  Line3DPlotOptions options;
  options.scene.camera = pluss::pl::flash::Camera3DOptions{
      .azimuth_deg = 20.0,
      .elevation_deg = 45.0,
      .view_angle_deg = 25.0,
      .projection = pluss::pl::ProjectionKind::Perspective,
  };

  auto chart = points.plot3d().line("x", "y", "z", options);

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

A trace preset (`Path`, tuned for line traces) combined with an explicit `line_width` override — the preset sets shading/lighting/material/width, and the explicit `line_width` then overrides just that one field.

<!-- example: table/reference/dataframe_plot3d/line_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto points = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({4.0, 3.0, 5.0, 2.0}))},
      {"z", Shelf(pluss::make_series({2.0, 5.0, 4.0, 6.0}))},
  });
  Line3DPlotOptions options;
  options.trace.preset = pluss::pl::flash::TracePreset3D::Path;
  options.trace.line_width = 3.5F;

  auto chart = points.plot3d().line("x", "y", "z", options);
  chart.save_pdf("path3d_styled.pdf");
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

Both a `camera_preset` and an explicit `camera` set together — the explicit `camera` applies last and wins, since it's later in the fixed layering order.

<!-- example: table/reference/dataframe_plot3d/line_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto points = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({4.0, 3.0, 5.0, 2.0}))},
      {"z", Shelf(pluss::make_series({2.0, 5.0, 4.0, 6.0}))},
  });
  Line3DPlotOptions options;
  options.scene.camera_preset = pluss::pl::flash::CameraPreset3D::TopDown;
  options.scene.camera = pluss::pl::flash::Camera3DOptions{.azimuth_deg = 60.0, .elevation_deg = 15.0};

  auto chart = points.plot3d().line("x", "y", "z", options);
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

A `Timeline` feature used directly as an axis — converted to epoch nanoseconds, per the note above.

<!-- example: table/reference/dataframe_plot3d/line_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"measured_at", Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"}))},
      {"depth_m",     Shelf(pluss::make_series({10.0, 12.0, 9.0}))},
      {"temp_c",      Shelf(pluss::make_series({18.0, 17.5, 19.0}))},
  });

  auto chart = readings.plot3d().line("measured_at", "depth_m", "temp_c");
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

<!-- example: table/reference/dataframe_plot3d/line_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto points = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({4.0, 3.0, 5.0, 2.0}))},
      {"z", Shelf(pluss::make_series({2.0, 5.0, 4.0, 6.0}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot3d().line("x", "y", "z");
  } catch (const pluss::Error& e) {
    std::cout << "line: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
line: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::line`](../dataframe-plot/line.md): the 2D counterpart, with
  optional x-axis resolution and row-label fallback this method doesn't have.
- [`DataFramePlot3DAccessor::scatter`](scatter.md): unconnected 3D points instead of a
  connected path, with optional size/color encoding.
- [`DataFrame::plot3d`](../dataframe/plot3d.md): how to enter this accessor.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="hist.html">
    <span class="label">Previous</span>
    <span class="title">hist</span>
  </a>
  <a class="next-link" href="scatter.html">
    <span class="label">Next</span>
    <span class="title">scatter</span>
  </a>
</div>

