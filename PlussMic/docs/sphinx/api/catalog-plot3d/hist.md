<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3459ce26b95a -->

# CatalogPlot3DAccessor::hist

[Back to CatalogPlot3DAccessor API Reference](../../catalog_plot3d_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::CatalogPlot3DAccessor::hist(std::string_view x_key, std::string_view y_key, const pluss::table::Hist3DPlotOptions& options = {}) const
pluss::pl::Studio pluss::kindle::CatalogPlot3DAccessor::hist(std::string_view x_key, std::string_view y_key, const pluss::kindle::CatalogHist3DPlotOptions& options) const
```

## What It Does

Counts how often pairs of values of two keys occur and draws the counts in space.

## Parameters

| Parameter | Meaning |
|---|---|
| `x_key / y_key` | The two keys that are counted together. |
| `options` | Drawing settings, or the catalog settings that hold them. |

### Fields of `pluss::kindle::CatalogHist3DPlotOptions` (the drawing fields are those of `pluss::table::Hist3DPlotOptions`)

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `bins_x / bins_y` | ``std::int64_t`` | `26 / 20` | Intervals along each of the two keys. |
| `normalize` | ``bool`` | `false` | True shows shares instead of counts. |
| `smooth / smooth_passes` | ``bool` / `std::int64_t`` | `false / 1` | True blurs the counts, that many times. |
| `as_surface / as_wireframe` | ``bool`` | `false` | Draw the counts as a surface, or as a wire grid, instead of bars. |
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

Counts of pairs of two keys, as bars in space.

<!-- example: kindle/reference/catalog_plot3d/hist_1.cpp -->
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
  data.plot3d().hist("x", "y").save_pdf("chart.pdf");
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

Intervals, shares and smoothing through the table options.

<!-- example: kindle/reference/catalog_plot3d/hist_2.cpp -->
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
  pluss::table::Hist3DPlotOptions options;
  options.bins_x = 6;
  options.bins_y = 6;
  options.normalize = true;
  options.smooth = true;
  options.smooth_passes = 2;
  data.plot3d().hist("x", "y", options).save_pdf("chart.pdf");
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

The counts as a surface.

<!-- example: kindle/reference/catalog_plot3d/hist_3.cpp -->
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
  pluss::kindle::CatalogHist3DPlotOptions options;
  options.hist.as_surface = true;
  data.plot3d().hist("x", "y", options).save_pdf("chart.pdf");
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

The counts as a wire grid.

<!-- example: kindle/reference/catalog_plot3d/hist_4.cpp -->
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
  pluss::kindle::CatalogHist3DPlotOptions options;
  options.hist.as_wireframe = true;
  data.plot3d().hist("x", "y", options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 5

The catalog settings with an own number of intervals.

<!-- example: kindle/reference/catalog_plot3d/hist_5.cpp -->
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
  pluss::kindle::CatalogHist3DPlotOptions options;
  options.hist.bins_x = 8;
  options.hist.bins_y = 8;
  data.plot3d().hist("x", "y", options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 6

Each scene preset in turn.

<!-- example: kindle/reference/catalog_plot3d/hist_6.cpp -->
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
    pluss::kindle::CatalogHist3DPlotOptions options;
    options.hist.scene.preset = preset;
    data.plot3d().hist("x", "y", options).save_pdf(name + ".pdf");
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

### Example 7

Each camera angle in turn.

<!-- example: kindle/reference/catalog_plot3d/hist_7.cpp -->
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
    pluss::kindle::CatalogHist3DPlotOptions options;
    options.hist.scene.camera_preset = camera;
    data.plot3d().hist("x", "y", options).save_pdf(name + ".pdf");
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

### Example 8

Keys of different lengths: `Inner` keeps the positions all keys have.

<!-- example: kindle/reference/catalog_plot3d/hist_8.cpp -->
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
      });
  pluss::kindle::CatalogHist3DPlotOptions options;
  options.align = pluss::table::XYAlignMode::Inner;
  data.plot3d().hist("x", "y", options).save_pdf("chart.pdf");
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

`PadScalar` pads the shorter keys with a chosen number.

<!-- example: kindle/reference/catalog_plot3d/hist_9.cpp -->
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
      });
  pluss::kindle::CatalogHist3DPlotOptions options;
  options.align = pluss::table::XYAlignMode::PadScalar;
  options.pad_scalar = 0.0;
  data.plot3d().hist("x", "y", options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 10

`align_by` pairs entries by position.

<!-- example: kindle/reference/catalog_plot3d/hist_10.cpp -->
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
      });
  pluss::kindle::CatalogHist3DPlotOptions options;
  options.align = pluss::table::XYAlignMode::Inner;
  options.align_by = pluss::table::XYAlignBy::Pos;
  data.plot3d().hist("x", "y", options).save_pdf("chart.pdf");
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

`align_by` pairs entries by label; every key must carry labels.

<!-- example: kindle/reference/catalog_plot3d/hist_11.cpp -->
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
  pluss::kindle::CatalogHist3DPlotOptions options;
  options.align = pluss::table::XYAlignMode::Inner;
  options.align_by = pluss::table::XYAlignBy::Label;
  data.plot3d().hist("x", "y", options).save_pdf("chart.pdf");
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

An error: pairing by label needs labels on every key.

<!-- example: kindle/reference/catalog_plot3d/hist_12.cpp -->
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
      });
  pluss::kindle::CatalogHist3DPlotOptions options;
  options.align = pluss::table::XYAlignMode::Inner;
  options.align_by = pluss::table::XYAlignBy::Label;
  try {
    data.plot3d().hist("x", "y", options).save_pdf("chart.pdf");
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

### Example 13

An error: with `Strict` alignment keys of different lengths are refused.

<!-- example: kindle/reference/catalog_plot3d/hist_13.cpp -->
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
      });
  pluss::kindle::CatalogHist3DPlotOptions options;
  options.align = pluss::table::XYAlignMode::Strict;
  try {
    data.plot3d().hist("x", "y", options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "strict: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
strict: Catalog::plot3d().hist: key 'y' lacks rows the others have (domain Exact)
```
<!-- /example -->

### Example 14

A ragged policy that decides how keys of different lengths line up.

<!-- example: kindle/reference/catalog_plot3d/hist_14.cpp -->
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
  pluss::kindle::CatalogHist3DPlotOptions options;
  options.ragged = pluss::kindle::RaggedPolicy::defaults(pluss::kindle::OpClass::Pairwise);
  data.plot3d().hist("x", "y", options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 15

An error: a key must exist.

<!-- example: kindle/reference/catalog_plot3d/hist_15.cpp -->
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
    data.plot3d().hist("x", "zzz").save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "hist: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
hist: Catalog::plot3d().hist: unknown y key 'zzz'
```
<!-- /example -->

### Example 16

An error: a catalog declared without a value cannot be drawn.

<!-- example: kindle/reference/catalog_plot3d/hist_16.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    none.plot3d().hist("x", "y").save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "hist: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
hist: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

<div class="pluss-inline-prev-next">
  <a class="next-link" href="line.html">
    <span class="label">Next</span>
    <span class="title">line</span>
  </a>
</div>
