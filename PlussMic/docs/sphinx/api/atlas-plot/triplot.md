<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e4e062797799 -->

# AtlasPlotAccessor::triplot

[Back to AtlasPlotAccessor API Reference](../../atlas_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::table::AtlasPlotAccessor::triplot() const
pluss::pl::Studio pluss::table::AtlasPlotAccessor::triplot(const pluss::pl::flash::TriplotOptions& options) const
pluss::pl::Studio pluss::table::AtlasPlotAccessor::triplot(const FeatureSelection& features) const
pluss::pl::Studio pluss::table::AtlasPlotAccessor::triplot(const FeatureSelection& features, const pluss::pl::flash::TriplotOptions& options) const
pluss::pl::Studio pluss::table::AtlasPlotAccessor::triplot(pluss::msharp::RangeView::Of<std::string_view> features) const
pluss::pl::Studio pluss::table::AtlasPlotAccessor::triplot(pluss::msharp::RangeView::Of<std::string_view> features, const pluss::pl::flash::TriplotOptions& options) const
```

## What It Does

Pools every case of every frame and draws a grid of panes, one for each pair of features. Each pane has the style set by `kind`; the default draws a scatter cloud.

## Parameters

| Parameter | Meaning |
|---|---|
| `features` | The features to draw; empty means the selection. |
| `options` | A `pluss::pl::flash::TriplotOptions`; its fields are listed below. |

### AtlasTriplotPlotOptions fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `kind` | `TriplotKind` | `Cloud` | The pane style: `Cloud`, `Path`, `Sheet`, `Lattice`, `Spire` or `Ridge`. |
| `labels` | `std::vector<std::string>` | `empty` | Names shown for the features instead of their own. |
| `max_features` | `std::int64_t` | `0` | Draw at most this many features; 0 draws all. |
| `max_panels` | `std::int64_t` | `9` | The largest number of panes. |
| `rows` | `std::int64_t` | `0` | Rows of panes; 0 chooses. |
| `cols` | `std::int64_t` | `0` | Columns of panes; 0 chooses. |
| `max_points` | `std::int64_t` | `2500` | The most points drawn in a pane. |
| `ridge_levels` | `std::int64_t` | `8` | Contour levels of a `Ridge` pane. |
| `show_grid` | `bool` | `true` | Whether grid lines are drawn. |
| `auto_size` | `bool` | `true` | Whether the figure grows to fit its panes. |
| `min_width, min_height` | `double` | `1280, 900` | The smallest figure size. |
| `cell_width, cell_height` | `double` | `360, 300` | The size of one pane. |
| `outer_pad_x, outer_pad_y` | `double` | `100, 100` | The margin around the grid. |
| `grid_gap_x, grid_gap_y` | `double` | `10, 10` | The gap between panes. |
| `features` | `FeatureSelection` | `all numeric features` | `all_features`, `include_features` and `exclude_features` choose which features. |

## Returns

A `pluss::pl::Studio`: call `save_pdf`, `save_svg` or `show` on it; it cannot be printed with `<<`.

## Errors

Raises `pluss::Error` when a feature named is not in the atlas (the message names the closest feature and lists the features there are), when the atlas has no frames, and when the atlas was declared without a value.

## Practical Examples

### Example 1

Every feature against every other.

<!-- example: table/reference/atlas_plot/triplot_1.cpp -->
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
  data.plot().triplot().save_svg("tri.svg");
  std::cout << "saved tri.svg\n";
  return 0;
}
```

Output

```text
saved tri.svg
```
<!-- /example -->

![Output of Example 1](img/triplot-1.svg)

### Example 2

Three features named.

<!-- example: table/reference/atlas_plot/triplot_2.cpp -->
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
  const std::vector<std::string_view> features{"a", "b", "c"};
  data.plot().triplot(features).save_svg("three.svg");
  std::cout << "saved three.svg\n";
  return 0;
}
```

Output

```text
saved three.svg
```
<!-- /example -->

![Output of Example 2](img/triplot-2.svg)

### Example 3

A ridge style.

<!-- example: table/reference/atlas_plot/triplot_3.cpp -->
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
  pluss::pl::flash::TriplotOptions options;
  options.kind = pluss::pl::flash::TriplotKind::Ridge;
  data.plot().triplot(options).save_svg("ridge.svg");
  std::cout << "saved ridge.svg\n";
  return 0;
}
```

Output

```text
saved ridge.svg
```
<!-- /example -->

![Output of Example 3](img/triplot-3.svg)

### Example 4

A path style, with `max_points` to thin the points.

<!-- example: table/reference/atlas_plot/triplot_4.cpp -->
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
  pluss::pl::flash::TriplotOptions options;
  options.kind = pluss::pl::flash::TriplotKind::Path;
  options.max_points = 4;
  data.plot().triplot(options).save_svg("path.svg");
  std::cout << "saved path.svg\n";
  return 0;
}
```

Output

```text
saved path.svg
```
<!-- /example -->

![Output of Example 4](img/triplot-4.svg)

### Example 5

Features and options together; a grid in two columns.

<!-- example: table/reference/atlas_plot/triplot_5.cpp -->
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
  const std::vector<std::string_view> features{"a", "b", "c"};
  pluss::pl::flash::TriplotOptions options;
  options.cols = 2;
  options.show_grid = false;
  data.plot().triplot(features, options).save_svg("cols.svg");
  std::cout << "saved cols.svg\n";
  return 0;
}
```

Output

```text
saved cols.svg
```
<!-- /example -->

![Output of Example 5](img/triplot-5.svg)

### Example 6

Features named in the options, at most three features.

<!-- example: table/reference/atlas_plot/triplot_6.cpp -->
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
  pluss::pl::flash::TriplotOptions options;
  options.feature_names = {"a", "b", "c"};
  options.max_features = 3;
  data.plot().triplot(options).save_svg("selected.svg");
  std::cout << "saved selected.svg\n";
  return 0;
}
```

Output

```text
saved selected.svg
```
<!-- /example -->

![Output of Example 6](img/triplot-6.svg)

### Example 7

An error: a feature that is not there.

<!-- example: table/reference/atlas_plot/triplot_7.cpp -->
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
    data.plot().triplot(features).save_svg("missing.svg");
    std::cout << "saved missing.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "triplot: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
triplot: Atlas::plot().triplot: unknown feature 'price'. Available features = [a, b, c]. Fix the spelling or remove 'price'.
```
<!-- /example -->

### Example 8

An error: an atlas declared without a value cannot be drawn.

<!-- example: table/reference/atlas_plot/triplot_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    data.plot().triplot().save_svg("tri.svg");
    std::cout << "saved tri.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "tri: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tri: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`frames`](frames.md): another plot
- [`depth`](depth.md): another plot
- [`depth_compare`](depth_compare.md): another plot
- [`depth_facet`](depth_facet.md): another plot
- [`depth_rolling`](depth_rolling.md): another plot
- [`surface`](surface.md): another plot
- [`wireframe`](wireframe.md): another plot
- [`cloud3`](cloud3.md): another plot

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="surface.html">
    <span class="label">Previous</span>
    <span class="title">surface</span>
  </a>
  <a class="next-link" href="wireframe.html">
    <span class="label">Next</span>
    <span class="title">wireframe</span>
  </a>
</div>
