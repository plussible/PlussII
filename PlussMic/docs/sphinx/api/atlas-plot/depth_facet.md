<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 25519d9a1155 -->

# AtlasPlotAccessor::depth_facet

[Back to AtlasPlotAccessor API Reference](../../atlas_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::table::AtlasPlotAccessor::depth_facet(pluss::msharp::RangeView::Of<std::string_view> features = {}) const
pluss::pl::Studio pluss::table::AtlasPlotAccessor::depth_facet(pluss::msharp::RangeView::Of<std::string_view> features, const AtlasDepthFacetPlotOptions& options) const
```

## What It Does

Draws several features as [`depth_compare`](depth_compare.md) does, but each feature on a pane of its own, so features of very different size can be read on their own scale.

## Parameters

| Parameter | Meaning |
|---|---|
| `features` | The features to draw; empty means the selection. |
| `options` | An `AtlasDepthFacetPlotOptions`; its fields are listed below. |

### AtlasDepthFacetPlotOptions fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `statistic` | `AtlasDepthStatistic` | `Mean` | The number each frame is reduced to. |
| `show_grid` | `bool` | `true` | Whether grid lines are drawn. |
| `rows` | `std::int64_t` | `0` | Rows of panes; 0 chooses. |
| `cols` | `std::int64_t` | `0` | Columns of panes; 0 chooses. |
| `grid_gap_x` | `double` | `16.0` | Horizontal gap between panes. |
| `grid_gap_y` | `double` | `16.0` | Vertical gap between panes. |
| `max_features` | `std::int64_t` | `0` | Draw at most this many features; 0 draws all. |
| `features` | `FeatureSelection` | `all numeric features` | `all_features`, `include_features` and `exclude_features` choose which features. |

## Returns

A `pluss::pl::Studio`: call `save_pdf`, `save_svg` or `show` on it; it cannot be printed with `<<`.

## Errors

Raises `pluss::Error` when a feature named is not in the atlas (the message names the closest feature and lists the features there are), when the atlas has no frames, and when the atlas was declared without a value.

## Practical Examples

### Example 1

Every feature, a pane each.

<!-- example: table/reference/atlas_plot/depth_facet_1.cpp -->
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
  data.plot().depth_facet().save_svg("all.svg");
  std::cout << "saved all.svg\n";
  return 0;
}
```

Output

```text
saved all.svg
```
<!-- /example -->

![Output of Example 1](img/depth_facet-1.svg)

### Example 2

Three features named.

<!-- example: table/reference/atlas_plot/depth_facet_2.cpp -->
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
  const std::vector<std::string_view> features{"a", "b"};
  data.plot().depth_facet(features).save_svg("two.svg");
  std::cout << "saved two.svg\n";
  return 0;
}
```

Output

```text
saved two.svg
```
<!-- /example -->

![Output of Example 2](img/depth_facet-2.svg)

### Example 3

The minimum instead of the mean.

<!-- example: table/reference/atlas_plot/depth_facet_3.cpp -->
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
  pluss::table::AtlasDepthFacetPlotOptions options;
  const std::vector<std::string_view> all;
  options.statistic = pluss::table::AtlasDepthStatistic::Min;
  data.plot().depth_facet(all, options).save_svg("min.svg");
  std::cout << "saved min.svg\n";
  return 0;
}
```

Output

```text
saved min.svg
```
<!-- /example -->

![Output of Example 3](img/depth_facet-3.svg)

### Example 4

A grid of one row.

<!-- example: table/reference/atlas_plot/depth_facet_4.cpp -->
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
  pluss::table::AtlasDepthFacetPlotOptions options;
  const std::vector<std::string_view> all;
  options.rows = 1;
  options.cols = 3;
  data.plot().depth_facet(all, options).save_svg("row.svg");
  std::cout << "saved row.svg\n";
  return 0;
}
```

Output

```text
saved row.svg
```
<!-- /example -->

![Output of Example 4](img/depth_facet-4.svg)

### Example 5

Features with options: wider gaps and no grid.

<!-- example: table/reference/atlas_plot/depth_facet_5.cpp -->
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
  const std::vector<std::string_view> features{"a", "b"};
  pluss::table::AtlasDepthFacetPlotOptions options;
  options.grid_gap_x = 40.0;
  options.grid_gap_y = 40.0;
  options.show_grid = false;
  data.plot().depth_facet(features, options).save_svg("gaps.svg");
  std::cout << "saved gaps.svg\n";
  return 0;
}
```

Output

```text
saved gaps.svg
```
<!-- /example -->

![Output of Example 5](img/depth_facet-5.svg)

### Example 6

At most two features with `max_features`, chosen by a selection.

<!-- example: table/reference/atlas_plot/depth_facet_6.cpp -->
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
  pluss::table::AtlasDepthFacetPlotOptions options;
  const std::vector<std::string_view> all;
  options.max_features = 2;
  options.features.exclude_features = {"c"};
  data.plot().depth_facet(all, options).save_svg("capped.svg");
  std::cout << "saved capped.svg\n";
  return 0;
}
```

Output

```text
saved capped.svg
```
<!-- /example -->

![Output of Example 6](img/depth_facet-6.svg)

### Example 7

An error: a feature that is not there.

<!-- example: table/reference/atlas_plot/depth_facet_7.cpp -->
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
  const std::vector<std::string_view> features{"price"};
  try {
    data.plot().depth_facet(features).save_svg("missing.svg");
    std::cout << "saved missing.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "depth_facet: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
depth_facet: Atlas::plot().depth_facet: unknown feature 'price'. Available features = [a, b, c]. Fix the spelling or remove 'price'.
```
<!-- /example -->

### Example 8

An error: an atlas declared without a value cannot be drawn.

<!-- example: table/reference/atlas_plot/depth_facet_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    data.plot().depth_facet().save_svg("facet.svg");
    std::cout << "saved facet.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "facet: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
facet: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`frames`](frames.md): another plot
- [`depth`](depth.md): another plot
- [`depth_compare`](depth_compare.md): another plot
- [`depth_rolling`](depth_rolling.md): another plot
- [`surface`](surface.md): another plot
- [`wireframe`](wireframe.md): another plot
- [`cloud3`](cloud3.md): another plot
- [`triplot`](triplot.md): another plot

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="depth_compare.html">
    <span class="label">Previous</span>
    <span class="title">depth_compare</span>
  </a>
  <a class="next-link" href="depth_rolling.html">
    <span class="label">Next</span>
    <span class="title">depth_rolling</span>
  </a>
</div>
