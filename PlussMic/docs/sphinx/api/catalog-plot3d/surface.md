<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f1db5b610344 -->

# CatalogPlot3DAccessor::surface

[Back to CatalogPlot3DAccessor API Reference](../../catalog_plot3d_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::CatalogPlot3DAccessor::surface(std::string_view x_key, std::string_view y_key, std::string_view z_key, pluss::table::DataFrame::GroupOp op = pluss::table::DataFrame::GroupOp::Mean, const pluss::table::Surface3DPlotOptions& options = {}) const
pluss::pl::Studio pluss::kindle::CatalogPlot3DAccessor::surface(std::string_view x_key, std::string_view y_key, std::string_view z_key, pluss::table::DataFrame::GroupOp op, const CatalogSurface3DPlotOptions& options) const
```

## What It Does

Draws z over a grid of x and y as a surface. Where several rows fall in one cell of the grid, `op` combines their z values.

## Parameters

| Parameter | Meaning |
|---|---|
| `x_key / y_key / z_key` | The keys: the grid positions and the height. |
| `op` | How several z values in one cell are combined: `Count`, `Ndistinct`, `Sum`, `Mean` (default), `Median`, `Min`, `Max`, `Std`, `Var` or `Mode`. |
| `options` | Drawing settings, or the catalog settings that hold them. |

### Fields of `pluss::kindle::CatalogSurface3DPlotOptions` (the drawing fields are those of `pluss::table::Surface3DPlotOptions`)

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `scene` | ``pluss::table::Plot3DSceneOptions`` | `defaults` | The look of the whole scene: `preset` (`Survey`, `Presentation`, `Studio`, `Topology`), `theme` (`Paper`, `Ocean`, `Slate`, `Mist`), `camera_preset` (`Spatial`, `TopDown`, `Front`, `Side`, `Isometric`), `camera` (exact angles; wins over the preset), `lighting` (explicit lights), `grid_style` (`None`, `Major`, `MajorMinor`). Unset parts follow the preset. |
| `trace` | ``pluss::table::Plot3DTraceOptions`` | `defaults` | The look of the drawn shape: `preset` (`Path`, `Cloud`, `Surface`, `Wireframe`, `Spire`, `Volume`), `shade` (`Faceted`, `Flat`, `Smooth`), `lighting` (`None`, `Flat`, `Gouraud`), `material` (`Default`, `Dull`, `Shiny`, `Metal`), `line_width`, `transparent`. |
| `ragged` | ``std::optional<pluss::mic::Policy::Ragged>`` | `none` | How keys of different lengths line up; unset uses the catalog's carried policy, else the rows every key has. |

## Returns

A `pluss::pl::Studio` holding the figure. Save it with `save_pdf` or display it with `show`.

## Errors

Raises `pluss::Error` when a named key does not exist or is not made of numbers, when keys of different lengths cannot be lined up, or when the catalog was declared without a value.

## Practical Examples

### Example 1

Values of z over a grid of x and y, as a surface.

<!-- example: kindle/reference/catalog_plot3d/surface_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 2.0, 2.0, 2.0}))},
      {"y", Stream(pluss::make_series({0.0, 1.0, 2.0, 0.0, 1.0, 2.0, 0.0, 1.0, 2.0}))},
      {"z", Stream(pluss::make_series({0.0, 1.0, 4.0, 1.0, 2.0, 5.0, 4.0, 5.0, 8.0}))},
  });
  data.plot3d().surface("x", "y", "z").save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 2

Several z values fall in one cell of the grid; the operation combines them. Each operation in turn.

<!-- example: kindle/reference/catalog_plot3d/surface_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({0.0, 0.0, 1.0, 1.0, 1.0, 2.0, 2.0, 0.0, 1.0}))},
      {"y", Stream(pluss::make_series({0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 2.0, 2.0, 2.0}))},
      {"z", Stream(pluss::make_series({1.0, 3.0, 2.0, 4.0, 6.0, 5.0, 7.0, 8.0, 9.0}))},
  });
  const std::vector<std::pair<std::string, pluss::table::GroupOp>> ops = {{"count", pluss::table::GroupOp::Count}, {"ndistinct", pluss::table::GroupOp::Ndistinct}, {"sum", pluss::table::GroupOp::Sum}, {"mean", pluss::table::GroupOp::Mean}, {"median", pluss::table::GroupOp::Median}, {"min", pluss::table::GroupOp::Min}, {"max", pluss::table::GroupOp::Max}, {"std", pluss::table::GroupOp::Std}, {"var", pluss::table::GroupOp::Var}, {"mode", pluss::table::GroupOp::Mode}};
  for (const auto& [name, op] : ops) {
    data.plot3d().surface("x", "y", "z", op).save_pdf(name + ".pdf");
    std::cout << "saved " << name << ".pdf\n";
  }
  return 0;
}
```

Output

```text
saved count.pdf
saved ndistinct.pdf
saved sum.pdf
saved mean.pdf
saved median.pdf
saved min.pdf
saved max.pdf
saved std.pdf
saved var.pdf
saved mode.pdf
```
<!-- /example -->

### Example 3

The drawing settings through the table options.

<!-- example: kindle/reference/catalog_plot3d/surface_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 2.0, 2.0, 2.0}))},
      {"y", Stream(pluss::make_series({0.0, 1.0, 2.0, 0.0, 1.0, 2.0, 0.0, 1.0, 2.0}))},
      {"z", Stream(pluss::make_series({0.0, 1.0, 4.0, 1.0, 2.0, 5.0, 4.0, 5.0, 8.0}))},
  });
  pluss::table::Surface3DPlotOptions options;
  options.trace.line_width = 2.0F;
  data.plot3d().surface("x", "y", "z", pluss::table::GroupOp::Mean, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 4

Each scene preset in turn.

<!-- example: kindle/reference/catalog_plot3d/surface_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 2.0, 2.0, 2.0}))},
      {"y", Stream(pluss::make_series({0.0, 1.0, 2.0, 0.0, 1.0, 2.0, 0.0, 1.0, 2.0}))},
      {"z", Stream(pluss::make_series({0.0, 1.0, 4.0, 1.0, 2.0, 5.0, 4.0, 5.0, 8.0}))},
  });
  const std::vector<std::pair<std::string, pluss::pl::flash::ScenePreset3D>> presets = {{"survey", pluss::pl::flash::ScenePreset3D::Survey}, {"presentation", pluss::pl::flash::ScenePreset3D::Presentation}, {"studio", pluss::pl::flash::ScenePreset3D::Studio}, {"topology", pluss::pl::flash::ScenePreset3D::Topology}};
  for (const auto& [name, preset] : presets) {
    pluss::kindle::CatalogSurface3DPlotOptions options;
    options.surface.scene.preset = preset;
    data.plot3d().surface("x", "y", "z", pluss::table::GroupOp::Mean, options).save_pdf(name + ".pdf");
    std::cout << "saved " << name << ".pdf\n";
  }
  return 0;
}
```

Output

```text
saved survey.pdf
saved presentation.pdf
saved studio.pdf
saved topology.pdf
```
<!-- /example -->

### Example 5

Each camera angle in turn.

<!-- example: kindle/reference/catalog_plot3d/surface_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 2.0, 2.0, 2.0}))},
      {"y", Stream(pluss::make_series({0.0, 1.0, 2.0, 0.0, 1.0, 2.0, 0.0, 1.0, 2.0}))},
      {"z", Stream(pluss::make_series({0.0, 1.0, 4.0, 1.0, 2.0, 5.0, 4.0, 5.0, 8.0}))},
  });
  const std::vector<std::pair<std::string, pluss::pl::flash::CameraPreset3D>> cameras = {{"spatial", pluss::pl::flash::CameraPreset3D::Spatial}, {"top_down", pluss::pl::flash::CameraPreset3D::TopDown}, {"front", pluss::pl::flash::CameraPreset3D::Front}, {"side", pluss::pl::flash::CameraPreset3D::Side}, {"isometric", pluss::pl::flash::CameraPreset3D::Isometric}};
  for (const auto& [name, camera] : cameras) {
    pluss::kindle::CatalogSurface3DPlotOptions options;
    options.surface.scene.camera_preset = camera;
    data.plot3d().surface("x", "y", "z", pluss::table::GroupOp::Mean, options).save_pdf(name + ".pdf");
    std::cout << "saved " << name << ".pdf\n";
  }
  return 0;
}
```

Output

```text
saved spatial.pdf
saved top_down.pdf
saved front.pdf
saved side.pdf
saved isometric.pdf
```
<!-- /example -->

### Example 6

Each theme in turn.

<!-- example: kindle/reference/catalog_plot3d/surface_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 2.0, 2.0, 2.0}))},
      {"y", Stream(pluss::make_series({0.0, 1.0, 2.0, 0.0, 1.0, 2.0, 0.0, 1.0, 2.0}))},
      {"z", Stream(pluss::make_series({0.0, 1.0, 4.0, 1.0, 2.0, 5.0, 4.0, 5.0, 8.0}))},
  });
  const std::vector<std::pair<std::string, pluss::pl::flash::ThemePreset3D>> themes = {{"paper", pluss::pl::flash::ThemePreset3D::Paper}, {"ocean", pluss::pl::flash::ThemePreset3D::Ocean}, {"slate", pluss::pl::flash::ThemePreset3D::Slate}, {"mist", pluss::pl::flash::ThemePreset3D::Mist}};
  for (const auto& [name, theme] : themes) {
    pluss::kindle::CatalogSurface3DPlotOptions options;
    options.surface.scene.theme = theme;
    data.plot3d().surface("x", "y", "z", pluss::table::GroupOp::Mean, options).save_pdf(name + ".pdf");
    std::cout << "saved " << name << ".pdf\n";
  }
  return 0;
}
```

Output

```text
saved paper.pdf
saved ocean.pdf
saved slate.pdf
saved mist.pdf
```
<!-- /example -->

### Example 7

Grid lines, and exact camera angles that win over a preset.

<!-- example: kindle/reference/catalog_plot3d/surface_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 2.0, 2.0, 2.0}))},
      {"y", Stream(pluss::make_series({0.0, 1.0, 2.0, 0.0, 1.0, 2.0, 0.0, 1.0, 2.0}))},
      {"z", Stream(pluss::make_series({0.0, 1.0, 4.0, 1.0, 2.0, 5.0, 4.0, 5.0, 8.0}))},
  });
  pluss::kindle::CatalogSurface3DPlotOptions options;
  options.surface.scene.grid_style = pluss::pl::GridStyle::MajorMinor;
  options.surface.scene.camera = pluss::pl::flash::Camera3DOptions{};
  options.surface.scene.camera->azimuth_deg = 30.0;
  data.plot3d().surface("x", "y", "z", pluss::table::GroupOp::Mean, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 8

The look of the shape: shading, lighting, material, line width and see-through.

<!-- example: kindle/reference/catalog_plot3d/surface_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 2.0, 2.0, 2.0}))},
      {"y", Stream(pluss::make_series({0.0, 1.0, 2.0, 0.0, 1.0, 2.0, 0.0, 1.0, 2.0}))},
      {"z", Stream(pluss::make_series({0.0, 1.0, 4.0, 1.0, 2.0, 5.0, 4.0, 5.0, 8.0}))},
  });
  pluss::kindle::CatalogSurface3DPlotOptions options;
  options.surface.trace.shade = pluss::pl::ShadeMode::Smooth;
  options.surface.trace.lighting = pluss::pl::LightingMode::Gouraud;
  options.surface.trace.material = pluss::pl::MaterialProfile::Shiny;
  options.surface.trace.line_width = 2.0F;
  options.surface.trace.transparent = true;
  data.plot3d().surface("x", "y", "z", pluss::table::GroupOp::Mean, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 9

Every shape preset in turn.

<!-- example: kindle/reference/catalog_plot3d/surface_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 2.0, 2.0, 2.0}))},
      {"y", Stream(pluss::make_series({0.0, 1.0, 2.0, 0.0, 1.0, 2.0, 0.0, 1.0, 2.0}))},
      {"z", Stream(pluss::make_series({0.0, 1.0, 4.0, 1.0, 2.0, 5.0, 4.0, 5.0, 8.0}))},
  });
  const std::vector<std::pair<std::string, pluss::pl::flash::TracePreset3D>> shapes = {{"path", pluss::pl::flash::TracePreset3D::Path}, {"cloud", pluss::pl::flash::TracePreset3D::Cloud}, {"surface", pluss::pl::flash::TracePreset3D::Surface}, {"wireframe", pluss::pl::flash::TracePreset3D::Wireframe}, {"spire", pluss::pl::flash::TracePreset3D::Spire}, {"volume", pluss::pl::flash::TracePreset3D::Volume}};
  for (const auto& [name, shape] : shapes) {
    pluss::kindle::CatalogSurface3DPlotOptions options;
    options.surface.trace.preset = shape;
    data.plot3d().surface("x", "y", "z", pluss::table::GroupOp::Mean, options).save_pdf(name + ".pdf");
    std::cout << "saved " << name << ".pdf\n";
  }
  return 0;
}
```

Output

```text
saved path.pdf
saved cloud.pdf
saved surface.pdf
saved wireframe.pdf
saved spire.pdf
saved volume.pdf
```
<!-- /example -->

### Example 10

A ragged policy decides how keys of different lengths line up; a row without all three keys is left out.

<!-- example: kindle/reference/catalog_plot3d/surface_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"y", Stream(pluss::make_series({2.0, 1.0, 4.0, 3.0}))},
      {"z", Stream(pluss::make_series({1.0, 4.0, 2.0, 6.0, 3.0, 8.0}))},
  });
  pluss::kindle::CatalogSurface3DPlotOptions options;
  options.ragged = pluss::kindle::RaggedPolicy::defaults(pluss::kindle::OpClass::Pairwise);
  data.plot3d().surface("x", "y", "z", pluss::table::GroupOp::Mean, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 11

An error: a key must exist.

<!-- example: kindle/reference/catalog_plot3d/surface_11.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 2.0, 2.0, 2.0}))},
      {"y", Stream(pluss::make_series({0.0, 1.0, 2.0, 0.0, 1.0, 2.0, 0.0, 1.0, 2.0}))},
      {"z", Stream(pluss::make_series({0.0, 1.0, 4.0, 1.0, 2.0, 5.0, 4.0, 5.0, 8.0}))},
  });
  try {
    data.plot3d().surface("x", "y", "zzz").save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "surface: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
surface: Catalog::plot3d().surface: unknown z key 'zzz'
```
<!-- /example -->

### Example 12

An error: a catalog declared without a value cannot be drawn.

<!-- example: kindle/reference/catalog_plot3d/surface_12.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    none.plot3d().surface("x", "y", "z").save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "surface: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
surface: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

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
