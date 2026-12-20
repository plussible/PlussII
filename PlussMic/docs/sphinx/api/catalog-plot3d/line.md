<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0c9d71c7b851 -->

# CatalogPlot3DAccessor::line

[Back to CatalogPlot3DAccessor API Reference](../../catalog_plot3d_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::CatalogPlot3DAccessor::line(std::string_view x_key, std::string_view y_key, std::string_view z_key, const pluss::table::Line3DPlotOptions& options = {}) const
pluss::pl::Studio pluss::kindle::CatalogPlot3DAccessor::line(std::string_view x_key, std::string_view y_key, std::string_view z_key, const pluss::kindle::CatalogLine3DPlotOptions& options) const
```

## What It Does

Draws three keys as a path through space, joining the points in order.

## Parameters

| Parameter | Meaning |
|---|---|
| `x_key / y_key / z_key` | The keys along the three axes. |
| `options` | Drawing settings, or the catalog settings that hold them. |

### Fields of `pluss::kindle::CatalogLine3DPlotOptions` (the drawing fields are those of `pluss::table::Line3DPlotOptions`)

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `scene` | ``pluss::table::Plot3DSceneOptions`` | `defaults` | The look of the whole scene: `preset` (`Survey`, `Presentation`, `Studio`, `Topology`), `theme` (`Paper`, `Ocean`, `Slate`, `Mist`), `camera_preset` (`Spatial`, `TopDown`, `Front`, `Side`, `Isometric`), `camera` (exact angles; wins over the preset), `lighting` (explicit lights), `grid_style` (`None`, `Major`, `MajorMinor`). Unset parts follow the preset. |
| `trace` | ``pluss::table::Plot3DTraceOptions`` | `defaults` | The look of the drawn shape: `preset` (`Path`, `Cloud`, `Surface`, `Wireframe`, `Spire`, `Volume`), `shade` (`Faceted`, `Flat`, `Smooth`), `lighting` (`None`, `Flat`, `Gouraud`), `material` (`Default`, `Dull`, `Shiny`, `Metal`), `line_width`, `transparent`. |
| `align` | ``pluss::table::XYAlignMode`` | `Inner` | How keys of different lengths are paired: `Strict` (the lengths must match), `Inner` (only positions all keys have) or `PadScalar` (shorter keys are padded with `pad_scalar`). |
| `align_by` | ``pluss::table::XYAlignBy`` | `Auto` | Whether entries are paired by `Label`, by `Pos`ition, or `Auto`. |
| `pad_scalar` | ``double`` | `0.0` | The pad value for `PadScalar`. |
| `ragged` | ``std::optional<pluss::mic::Policy::Ragged>`` | `none` | How keys of different lengths line up, as for `Catalog::add`; unset uses the catalog's carried policy. |

## Returns

A `pluss::pl::Studio` holding the figure. Save it with `save_pdf` or display it with `show`.

## Errors

Raises `pluss::Error` when a named key does not exist or is not made of numbers, when keys of different lengths cannot be lined up, or when the catalog was declared without a value.

## Practical Examples

### Example 1

Three keys as a path in space.

<!-- example: kindle/reference/catalog_plot3d/line_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"y", Stream(pluss::make_series({2.0, 1.0, 4.0, 3.0, 6.0, 5.0}))},
      {"z", Stream(pluss::make_series({1.0, 4.0, 2.0, 6.0, 3.0, 8.0}))},
      {"size", Stream(pluss::make_series({5.0, 10.0, 15.0, 20.0, 25.0, 30.0}))},
      {"heat", Stream(pluss::make_series({0.1, 0.4, 0.2, 0.9, 0.5, 0.7}))},
  });
  data.plot3d().line("x", "y", "z").save_pdf("chart.pdf");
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

Drawing settings through the table options.

<!-- example: kindle/reference/catalog_plot3d/line_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"y", Stream(pluss::make_series({2.0, 1.0, 4.0, 3.0, 6.0, 5.0}))},
      {"z", Stream(pluss::make_series({1.0, 4.0, 2.0, 6.0, 3.0, 8.0}))},
      {"size", Stream(pluss::make_series({5.0, 10.0, 15.0, 20.0, 25.0, 30.0}))},
      {"heat", Stream(pluss::make_series({0.1, 0.4, 0.2, 0.9, 0.5, 0.7}))},
  });
  pluss::table::Line3DPlotOptions options;
  options.trace.line_width = 3.0F;
  data.plot3d().line("x", "y", "z", options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 3

The catalog settings.

<!-- example: kindle/reference/catalog_plot3d/line_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"y", Stream(pluss::make_series({2.0, 1.0, 4.0, 3.0, 6.0, 5.0}))},
      {"z", Stream(pluss::make_series({1.0, 4.0, 2.0, 6.0, 3.0, 8.0}))},
      {"size", Stream(pluss::make_series({5.0, 10.0, 15.0, 20.0, 25.0, 30.0}))},
      {"heat", Stream(pluss::make_series({0.1, 0.4, 0.2, 0.9, 0.5, 0.7}))},
  });
  pluss::kindle::CatalogLine3DPlotOptions options;
  options.line.trace.line_width = 3.0F;
  data.plot3d().line("x", "y", "z", options).save_pdf("chart.pdf");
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

<!-- example: kindle/reference/catalog_plot3d/line_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"y", Stream(pluss::make_series({2.0, 1.0, 4.0, 3.0, 6.0, 5.0}))},
      {"z", Stream(pluss::make_series({1.0, 4.0, 2.0, 6.0, 3.0, 8.0}))},
      {"size", Stream(pluss::make_series({5.0, 10.0, 15.0, 20.0, 25.0, 30.0}))},
      {"heat", Stream(pluss::make_series({0.1, 0.4, 0.2, 0.9, 0.5, 0.7}))},
  });
  const std::vector<std::pair<std::string, pluss::pl::flash::ScenePreset3D>> presets = {{"survey", pluss::pl::flash::ScenePreset3D::Survey}, {"presentation", pluss::pl::flash::ScenePreset3D::Presentation}, {"studio", pluss::pl::flash::ScenePreset3D::Studio}, {"topology", pluss::pl::flash::ScenePreset3D::Topology}};
  for (const auto& [name, preset] : presets) {
    pluss::kindle::CatalogLine3DPlotOptions options;
    options.line.scene.preset = preset;
    data.plot3d().line("x", "y", "z", options).save_pdf(name + ".pdf");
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

<!-- example: kindle/reference/catalog_plot3d/line_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"y", Stream(pluss::make_series({2.0, 1.0, 4.0, 3.0, 6.0, 5.0}))},
      {"z", Stream(pluss::make_series({1.0, 4.0, 2.0, 6.0, 3.0, 8.0}))},
      {"size", Stream(pluss::make_series({5.0, 10.0, 15.0, 20.0, 25.0, 30.0}))},
      {"heat", Stream(pluss::make_series({0.1, 0.4, 0.2, 0.9, 0.5, 0.7}))},
  });
  const std::vector<std::pair<std::string, pluss::pl::flash::CameraPreset3D>> cameras = {{"spatial", pluss::pl::flash::CameraPreset3D::Spatial}, {"top_down", pluss::pl::flash::CameraPreset3D::TopDown}, {"front", pluss::pl::flash::CameraPreset3D::Front}, {"side", pluss::pl::flash::CameraPreset3D::Side}, {"isometric", pluss::pl::flash::CameraPreset3D::Isometric}};
  for (const auto& [name, camera] : cameras) {
    pluss::kindle::CatalogLine3DPlotOptions options;
    options.line.scene.camera_preset = camera;
    data.plot3d().line("x", "y", "z", options).save_pdf(name + ".pdf");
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

<!-- example: kindle/reference/catalog_plot3d/line_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"y", Stream(pluss::make_series({2.0, 1.0, 4.0, 3.0, 6.0, 5.0}))},
      {"z", Stream(pluss::make_series({1.0, 4.0, 2.0, 6.0, 3.0, 8.0}))},
      {"size", Stream(pluss::make_series({5.0, 10.0, 15.0, 20.0, 25.0, 30.0}))},
      {"heat", Stream(pluss::make_series({0.1, 0.4, 0.2, 0.9, 0.5, 0.7}))},
  });
  const std::vector<std::pair<std::string, pluss::pl::flash::ThemePreset3D>> themes = {{"paper", pluss::pl::flash::ThemePreset3D::Paper}, {"ocean", pluss::pl::flash::ThemePreset3D::Ocean}, {"slate", pluss::pl::flash::ThemePreset3D::Slate}, {"mist", pluss::pl::flash::ThemePreset3D::Mist}};
  for (const auto& [name, theme] : themes) {
    pluss::kindle::CatalogLine3DPlotOptions options;
    options.line.scene.theme = theme;
    data.plot3d().line("x", "y", "z", options).save_pdf(name + ".pdf");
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

<!-- example: kindle/reference/catalog_plot3d/line_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"y", Stream(pluss::make_series({2.0, 1.0, 4.0, 3.0, 6.0, 5.0}))},
      {"z", Stream(pluss::make_series({1.0, 4.0, 2.0, 6.0, 3.0, 8.0}))},
      {"size", Stream(pluss::make_series({5.0, 10.0, 15.0, 20.0, 25.0, 30.0}))},
      {"heat", Stream(pluss::make_series({0.1, 0.4, 0.2, 0.9, 0.5, 0.7}))},
  });
  pluss::kindle::CatalogLine3DPlotOptions options;
  options.line.scene.grid_style = pluss::pl::GridStyle::MajorMinor;
  options.line.scene.camera = pluss::pl::flash::Camera3DOptions{};
  options.line.scene.camera->azimuth_deg = 30.0;
  data.plot3d().line("x", "y", "z", options).save_pdf("chart.pdf");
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

<!-- example: kindle/reference/catalog_plot3d/line_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"y", Stream(pluss::make_series({2.0, 1.0, 4.0, 3.0, 6.0, 5.0}))},
      {"z", Stream(pluss::make_series({1.0, 4.0, 2.0, 6.0, 3.0, 8.0}))},
      {"size", Stream(pluss::make_series({5.0, 10.0, 15.0, 20.0, 25.0, 30.0}))},
      {"heat", Stream(pluss::make_series({0.1, 0.4, 0.2, 0.9, 0.5, 0.7}))},
  });
  pluss::kindle::CatalogLine3DPlotOptions options;
  options.line.trace.shade = pluss::pl::ShadeMode::Smooth;
  options.line.trace.lighting = pluss::pl::LightingMode::Gouraud;
  options.line.trace.material = pluss::pl::MaterialProfile::Shiny;
  options.line.trace.line_width = 2.0F;
  options.line.trace.transparent = true;
  data.plot3d().line("x", "y", "z", options).save_pdf("chart.pdf");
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

<!-- example: kindle/reference/catalog_plot3d/line_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"y", Stream(pluss::make_series({2.0, 1.0, 4.0, 3.0, 6.0, 5.0}))},
      {"z", Stream(pluss::make_series({1.0, 4.0, 2.0, 6.0, 3.0, 8.0}))},
      {"size", Stream(pluss::make_series({5.0, 10.0, 15.0, 20.0, 25.0, 30.0}))},
      {"heat", Stream(pluss::make_series({0.1, 0.4, 0.2, 0.9, 0.5, 0.7}))},
  });
  const std::vector<std::pair<std::string, pluss::pl::flash::TracePreset3D>> shapes = {{"path", pluss::pl::flash::TracePreset3D::Path}, {"cloud", pluss::pl::flash::TracePreset3D::Cloud}, {"surface", pluss::pl::flash::TracePreset3D::Surface}, {"wireframe", pluss::pl::flash::TracePreset3D::Wireframe}, {"spire", pluss::pl::flash::TracePreset3D::Spire}, {"volume", pluss::pl::flash::TracePreset3D::Volume}};
  for (const auto& [name, shape] : shapes) {
    pluss::kindle::CatalogLine3DPlotOptions options;
    options.line.trace.preset = shape;
    data.plot3d().line("x", "y", "z", options).save_pdf(name + ".pdf");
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

Keys of different lengths: `Inner` keeps the positions all keys have.

<!-- example: kindle/reference/catalog_plot3d/line_10.cpp -->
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
  pluss::kindle::CatalogLine3DPlotOptions options;
  options.align = pluss::table::XYAlignMode::Inner;
  data.plot3d().line("x", "y", "z", options).save_pdf("chart.pdf");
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

`PadScalar` pads the shorter keys with a chosen number.

<!-- example: kindle/reference/catalog_plot3d/line_11.cpp -->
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
  pluss::kindle::CatalogLine3DPlotOptions options;
  options.align = pluss::table::XYAlignMode::PadScalar;
  options.pad_scalar = 0.0;
  data.plot3d().line("x", "y", "z", options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 12

`align_by` pairs entries by position.

<!-- example: kindle/reference/catalog_plot3d/line_12.cpp -->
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
  pluss::kindle::CatalogLine3DPlotOptions options;
  options.align = pluss::table::XYAlignMode::Inner;
  options.align_by = pluss::table::XYAlignBy::Pos;
  data.plot3d().line("x", "y", "z", options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 13

`align_by` pairs entries by label; every key must carry labels.

<!-- example: kindle/reference/catalog_plot3d/line_13.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const pluss::table::Shelf labels(pluss::make_note({"p", "q", "r", "s"}));
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0})).with_label(labels)},
      {"y", Stream(pluss::make_series({2.0, 1.0, 4.0, 3.0})).with_label(labels)},
      {"z", Stream(pluss::make_series({1.0, 4.0, 2.0, 6.0})).with_label(labels)},
  });
  pluss::kindle::CatalogLine3DPlotOptions options;
  options.align = pluss::table::XYAlignMode::Inner;
  options.align_by = pluss::table::XYAlignBy::Label;
  data.plot3d().line("x", "y", "z", options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 14

An error: pairing by label needs labels on every key.

<!-- example: kindle/reference/catalog_plot3d/line_14.cpp -->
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
  pluss::kindle::CatalogLine3DPlotOptions options;
  options.align = pluss::table::XYAlignMode::Inner;
  options.align_by = pluss::table::XYAlignBy::Label;
  try {
    data.plot3d().line("x", "y", "z", options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "label: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
label: Catalog::plot: label alignment requires labels on every plotted key
```
<!-- /example -->

### Example 15

An error: with `Strict` alignment keys of different lengths are refused.

<!-- example: kindle/reference/catalog_plot3d/line_15.cpp -->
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
  pluss::kindle::CatalogLine3DPlotOptions options;
  options.align = pluss::table::XYAlignMode::Strict;
  try {
    data.plot3d().line("x", "y", "z", options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "strict: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
strict: Catalog::plot3d().line: key 'y' lacks rows the others have (domain Exact)
```
<!-- /example -->

### Example 16

A ragged policy that decides how keys of different lengths line up.

<!-- example: kindle/reference/catalog_plot3d/line_16.cpp -->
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
  pluss::kindle::CatalogLine3DPlotOptions options;
  options.ragged = pluss::kindle::RaggedPolicy::defaults(pluss::kindle::OpClass::Pairwise);
  data.plot3d().line("x", "y", "z", options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 17

An error: a key must exist.

<!-- example: kindle/reference/catalog_plot3d/line_17.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"y", Stream(pluss::make_series({2.0, 1.0, 4.0, 3.0, 6.0, 5.0}))},
      {"z", Stream(pluss::make_series({1.0, 4.0, 2.0, 6.0, 3.0, 8.0}))},
      {"size", Stream(pluss::make_series({5.0, 10.0, 15.0, 20.0, 25.0, 30.0}))},
      {"heat", Stream(pluss::make_series({0.1, 0.4, 0.2, 0.9, 0.5, 0.7}))},
  });
  try {
    data.plot3d().line("x", "y", "zzz").save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "line: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
line: Catalog::plot3d().line: unknown z key 'zzz'
```
<!-- /example -->

### Example 18

An error: a catalog declared without a value cannot be drawn.

<!-- example: kindle/reference/catalog_plot3d/line_18.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    none.plot3d().line("x", "y", "z").save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "line: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
line: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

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
