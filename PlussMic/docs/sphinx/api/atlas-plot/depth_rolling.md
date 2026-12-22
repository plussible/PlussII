<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d50e582d84ac -->

# AtlasPlotAccessor::depth_rolling

[Back to AtlasPlotAccessor API Reference](../../atlas_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::table::AtlasPlotAccessor::depth_rolling(std::string_view feature) const
pluss::pl::Studio pluss::table::AtlasPlotAccessor::depth_rolling(std::string_view feature, const AtlasDepthRollingPlotOptions& options) const
```

## What It Does

Reduces one feature to a number for each frame, then draws that line together with its rolling average over several frames, to show the trend through the noise.

## Parameters

| Parameter | Meaning |
|---|---|
| `feature` | The feature to reduce. |
| `options` | An `AtlasDepthRollingPlotOptions`; its fields are listed below. |

### AtlasDepthRollingPlotOptions fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `statistic` | `AtlasDepthStatistic` | `Mean` | The number each frame is reduced to. |
| `window` | `std::int64_t` | `3` | How many frames the rolling average covers. |
| `show_raw` | `bool` | `true` | Whether the unsmoothed line is drawn too. |
| `show_grid` | `bool` | `true` | Whether grid lines are drawn. |
| `raw_line_width` | `float` | `1.0` | Width of the unsmoothed line. |
| `rolling_line_width` | `float` | `1.8` | Width of the rolling line. |

## Returns

A `pluss::pl::Studio`: call `save_pdf`, `save_svg` or `show` on it; it cannot be printed with `<<`.

## Errors

Raises `pluss::Error` when a feature named is not in the atlas (the message names the closest feature and lists the features there are), when the atlas has no frames, and when the atlas was declared without a value.

## Practical Examples

### Example 1

The default: a mean over three frames, with the raw line.

<!-- example: table/reference/atlas_plot/depth_rolling_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Shelf(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Shelf(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Shelf(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Shelf(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Shelf(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  });
  data.plot().depth_rolling("a").save_svg("rolling.svg");
  std::cout << "saved rolling.svg\n";
  return 0;
}
```

Output

```text
saved rolling.svg
```
<!-- /example -->

![Output of Example 1](img/depth_rolling-1.svg)

### Example 2

A window of two frames.

<!-- example: table/reference/atlas_plot/depth_rolling_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Shelf(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Shelf(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Shelf(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Shelf(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Shelf(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  });
  pluss::table::AtlasDepthRollingPlotOptions options;
  options.window = 2;
  data.plot().depth_rolling("a", options).save_svg("window.svg");
  std::cout << "saved window.svg\n";
  return 0;
}
```

Output

```text
saved window.svg
```
<!-- /example -->

![Output of Example 2](img/depth_rolling-2.svg)

### Example 3

Only the rolling line: `show_raw` false.

<!-- example: table/reference/atlas_plot/depth_rolling_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Shelf(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Shelf(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Shelf(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Shelf(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Shelf(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  });
  pluss::table::AtlasDepthRollingPlotOptions options;
  options.show_raw = false;
  data.plot().depth_rolling("a", options).save_svg("smooth.svg");
  std::cout << "saved smooth.svg\n";
  return 0;
}
```

Output

```text
saved smooth.svg
```
<!-- /example -->

![Output of Example 3](img/depth_rolling-3.svg)

### Example 4

The maximum of each frame, in thicker lines.

<!-- example: table/reference/atlas_plot/depth_rolling_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Shelf(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Shelf(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Shelf(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Shelf(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Shelf(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  });
  pluss::table::AtlasDepthRollingPlotOptions options;
  options.statistic = pluss::table::AtlasDepthStatistic::Max;
  options.raw_line_width = 2.0F;
  options.rolling_line_width = 3.0F;
  options.show_grid = false;
  data.plot().depth_rolling("a", options).save_svg("max.svg");
  std::cout << "saved max.svg\n";
  return 0;
}
```

Output

```text
saved max.svg
```
<!-- /example -->

![Output of Example 4](img/depth_rolling-4.svg)

### Example 5

An error: a feature that is not there.

<!-- example: table/reference/atlas_plot/depth_rolling_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Shelf(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Shelf(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Shelf(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Shelf(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Shelf(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  });
  try {
    data.plot().depth_rolling("price").save_svg("missing.svg");
    std::cout << "saved missing.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "depth_rolling: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
depth_rolling: Atlas::plot().depth_rolling: missing feature 'price'
```
<!-- /example -->

### Example 6

An error: an atlas declared without a value cannot be drawn.

<!-- example: table/reference/atlas_plot/depth_rolling_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    data.plot().depth_rolling("a").save_svg("rolling.svg");
    std::cout << "saved rolling.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "rolling: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rolling: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`frames`](frames.md): another plot
- [`depth`](depth.md): another plot
- [`depth_compare`](depth_compare.md): another plot
- [`depth_facet`](depth_facet.md): another plot
- [`surface`](surface.md): another plot
- [`wireframe`](wireframe.md): another plot
- [`cloud3`](cloud3.md): another plot
- [`triplot`](triplot.md): another plot

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="depth_facet.html">
    <span class="label">Previous</span>
    <span class="title">depth_facet</span>
  </a>
  <a class="next-link" href="frames.html">
    <span class="label">Next</span>
    <span class="title">frames</span>
  </a>
</div>
