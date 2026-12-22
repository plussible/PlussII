<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 72c3fbb015ee -->

# AtlasPlotAccessor::depth_compare

[Back to AtlasPlotAccessor API Reference](../../atlas_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::table::AtlasPlotAccessor::depth_compare(pluss::msharp::RangeView::Of<std::string_view> features = {}) const
pluss::pl::Studio pluss::table::AtlasPlotAccessor::depth_compare(pluss::msharp::RangeView::Of<std::string_view> features, const AtlasDepthComparePlotOptions& options) const
```

## What It Does

Draws several features together, each reduced to one number for each frame and drawn against depth as a line of its own on one pane. With no features named it uses the features the plot selection chooses (see [`Atlas::plot`](../atlas/plot.md)); with none selected, every numeric feature.

## Parameters

| Parameter | Meaning |
|---|---|
| `features` | The features to draw; empty means the selection. |
| `options` | An `AtlasDepthComparePlotOptions`; its fields are listed below. |

### AtlasDepthComparePlotOptions fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `statistic` | `AtlasDepthStatistic` | `Mean` | The number each frame is reduced to: `Mean`, `Median`, `Min` or `Max`. |
| `show_grid` | `bool` | `true` | Whether grid lines are drawn. |
| `line_width` | `float` | `1.5` | Width of each line. |
| `max_features` | `std::int64_t` | `0` | Draw at most this many features; 0 draws all. |
| `features` | `FeatureSelection` | `all numeric features` | `all_features`, `include_features` and `exclude_features` choose which features. |

## Returns

A `pluss::pl::Studio`: call `save_pdf`, `save_svg` or `show` on it; it cannot be printed with `<<`.

## Errors

Raises `pluss::Error` when a feature named is not in the atlas (the message names the closest feature and lists the features there are), when the atlas has no frames, and when the atlas was declared without a value.

## Practical Examples

### Example 1

Every feature at once.

<!-- example: table/reference/atlas_plot/depth_compare_1.cpp -->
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
  data.plot().depth_compare().save_svg("all.svg");
  std::cout << "saved all.svg\n";
  return 0;
}
```

Output

```text
saved all.svg
```
<!-- /example -->

![Output of Example 1](img/depth_compare-1.svg)

### Example 2

Three features named.

<!-- example: table/reference/atlas_plot/depth_compare_2.cpp -->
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
  data.plot().depth_compare(features).save_svg("two.svg");
  std::cout << "saved two.svg\n";
  return 0;
}
```

Output

```text
saved two.svg
```
<!-- /example -->

![Output of Example 2](img/depth_compare-2.svg)

### Example 3

The maximum instead of the mean.

<!-- example: table/reference/atlas_plot/depth_compare_3.cpp -->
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
  pluss::table::AtlasDepthComparePlotOptions options;
  const std::vector<std::string_view> all;
  options.statistic = pluss::table::AtlasDepthStatistic::Max;
  data.plot().depth_compare(all, options).save_svg("max.svg");
  std::cout << "saved max.svg\n";
  return 0;
}
```

Output

```text
saved max.svg
```
<!-- /example -->

![Output of Example 3](img/depth_compare-3.svg)

### Example 4

Features with options: a thicker line and no grid.

<!-- example: table/reference/atlas_plot/depth_compare_4.cpp -->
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
  const std::vector<std::string_view> features{"a", "c"};
  pluss::table::AtlasDepthComparePlotOptions options;
  options.line_width = 3.0F;
  options.show_grid = false;
  data.plot().depth_compare(features, options).save_svg("styled.svg");
  std::cout << "saved styled.svg\n";
  return 0;
}
```

Output

```text
saved styled.svg
```
<!-- /example -->

![Output of Example 4](img/depth_compare-4.svg)

### Example 5

Features chosen by the selection in the options.

<!-- example: table/reference/atlas_plot/depth_compare_5.cpp -->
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
  pluss::table::AtlasDepthComparePlotOptions options;
  const std::vector<std::string_view> all;
  options.features.include_features = {"b", "c"};
  data.plot().depth_compare(all, options).save_svg("selected.svg");
  std::cout << "saved selected.svg\n";
  return 0;
}
```

Output

```text
saved selected.svg
```
<!-- /example -->

![Output of Example 5](img/depth_compare-5.svg)

### Example 6

At most two features with `max_features`.

<!-- example: table/reference/atlas_plot/depth_compare_6.cpp -->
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
  pluss::table::AtlasDepthComparePlotOptions options;
  const std::vector<std::string_view> all;
  options.max_features = 2;
  data.plot().depth_compare(all, options).save_svg("capped.svg");
  std::cout << "saved capped.svg\n";
  return 0;
}
```

Output

```text
saved capped.svg
```
<!-- /example -->

![Output of Example 6](img/depth_compare-6.svg)

### Example 7

An error: a feature that is not there.

<!-- example: table/reference/atlas_plot/depth_compare_7.cpp -->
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
    data.plot().depth_compare(features).save_svg("missing.svg");
    std::cout << "saved missing.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "depth_compare: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
depth_compare: Atlas::plot().depth_compare: unknown feature 'price'. Available features = [a, b, c]. Fix the spelling or remove 'price'.
```
<!-- /example -->

### Example 8

An error: an atlas declared without a value cannot be drawn.

<!-- example: table/reference/atlas_plot/depth_compare_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    data.plot().depth_compare().save_svg("compare.svg");
    std::cout << "saved compare.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "compare: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
compare: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`frames`](frames.md): another plot
- [`depth`](depth.md): another plot
- [`depth_facet`](depth_facet.md): another plot
- [`depth_rolling`](depth_rolling.md): another plot
- [`surface`](surface.md): another plot
- [`wireframe`](wireframe.md): another plot
- [`cloud3`](cloud3.md): another plot
- [`triplot`](triplot.md): another plot

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="depth.html">
    <span class="label">Previous</span>
    <span class="title">depth</span>
  </a>
  <a class="next-link" href="depth_facet.html">
    <span class="label">Next</span>
    <span class="title">depth_facet</span>
  </a>
</div>
