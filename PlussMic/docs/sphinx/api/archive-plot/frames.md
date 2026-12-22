<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0ec5edf0f2bc -->

# ArchivePlotAccessor::frames

[Back to ArchivePlotAccessor API Reference](../../archive_plot_accessor_api_reference)

## Signature

```cpp
pluss::kindle::CatalogPlotAccessor pluss::kindle::ArchivePlotAccessor::frames(std::int64_t frame_index = 0) const
pluss::pl::Studio pluss::kindle::ArchivePlotAccessor::frames(pluss::msharp::RangeView::Int frame_indices, std::string_view y_key) const
pluss::pl::Studio pluss::kindle::ArchivePlotAccessor::frames(pluss::msharp::RangeView::Int frame_indices, std::string_view y_key, const pluss::table::AtlasFramesPlotOptions& options) const
pluss::pl::Studio pluss::kindle::ArchivePlotAccessor::frames(pluss::msharp::RangeView::Int frame_indices, std::string_view x_key, std::string_view y_key) const
pluss::pl::Studio pluss::kindle::ArchivePlotAccessor::frames(pluss::msharp::RangeView::Int frame_indices, std::string_view x_key, std::string_view y_key, const pluss::table::AtlasFramesPlotOptions& options) const
```

## What It Does

Draws catalogs of the stack. With a single index it returns the [`CatalogPlotAccessor`](../../catalog_plot_accessor_api_reference) of that one catalog, so every plot of a catalog is available on it. With several indices it draws one key (or one key against another) of those catalogs together, overlaid or faceted.

## Parameters

| Parameter | Meaning |
|---|---|
| `frame_index` | The catalog to draw, for the single-index form (default 0). |
| `frame_indices` | The catalogs to draw together. |
| `x_key` | The key for the horizontal axis; without it the record labels are used. |
| `y_key` | The key for the vertical axis. |
| `options` | An `AtlasFramesPlotOptions`; its fields are listed below. |

### AtlasFramesPlotOptions fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `mode` | `AtlasFrameSelectionMode` | `Overlay` | `Overlay` draws the catalogs on one pane; `Facet` gives each its own pane. |
| `show_grid` | `bool` | `true` | Whether grid lines are drawn. |
| `rows` | `std::int64_t` | `0` | Rows of panes for `Facet`; 0 chooses. |
| `cols` | `std::int64_t` | `0` | Columns of panes for `Facet`; 0 chooses. |
| `grid_gap_x` | `double` | `16.0` | Horizontal gap between panes. |
| `grid_gap_y` | `double` | `16.0` | Vertical gap between panes. |
| `line_width` | `float` | `1.5` | Width of the lines. |

## Returns

A `CatalogPlotAccessor` for the single-index form; a `pluss::pl::Studio` for the forms with several indices.

## Errors

Raises `pluss::Error` when a key named is not in the archive (the message names the closest key and lists the keys there are), when the archive has no catalogs, and when the archive was declared without a value. A catalog index outside the stack raises too.

## Practical Examples

### Example 1

One catalog, as a catalog plot.

<!-- example: kindle/reference/archive_plot/frames_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Stream(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Stream(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Stream(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  });
  data.plot().frames(1).line().save_svg("frame.svg");
  std::cout << "saved frame.svg\n";
  return 0;
}
```

Output

```text
saved frame.svg
```
<!-- /example -->

![Output of Example 1](img/frames-1.svg)

### Example 2

The default is the first catalog.

<!-- example: kindle/reference/archive_plot/frames_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Stream(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Stream(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Stream(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  });
  data.plot().frames().line().save_svg("first.svg");
  std::cout << "saved first.svg\n";
  return 0;
}
```

Output

```text
saved first.svg
```
<!-- /example -->

![Output of Example 2](img/frames-2.svg)

### Example 3

Several catalogs, one key against the record labels.

<!-- example: kindle/reference/archive_plot/frames_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Stream(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Stream(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Stream(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  });
  data.plot().frames({0, 2}, "a").save_svg("overlay.svg");
  std::cout << "saved overlay.svg\n";
  return 0;
}
```

Output

```text
saved overlay.svg
```
<!-- /example -->

![Output of Example 3](img/frames-3.svg)

### Example 4

Several catalogs, one key against another.

<!-- example: kindle/reference/archive_plot/frames_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Stream(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Stream(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Stream(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  });
  data.plot().frames({0, 1, 2}, "a", "b").save_svg("xy.svg");
  std::cout << "saved xy.svg\n";
  return 0;
}
```

Output

```text
saved xy.svg
```
<!-- /example -->

![Output of Example 4](img/frames-4.svg)

### Example 5

Facets, one pane for each catalog (`mode` Facet).

<!-- example: kindle/reference/archive_plot/frames_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Stream(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Stream(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Stream(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  });
  pluss::table::AtlasFramesPlotOptions options;
  options.mode = pluss::table::AtlasFrameSelectionMode::Facet;
  data.plot().frames({0, 1, 2}, "a", options).save_svg("facets.svg");
  std::cout << "saved facets.svg\n";
  return 0;
}
```

Output

```text
saved facets.svg
```
<!-- /example -->

![Output of Example 5](img/frames-5.svg)

### Example 6

Options with an x and a y key.

<!-- example: kindle/reference/archive_plot/frames_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Stream(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Stream(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Stream(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  });
  pluss::table::AtlasFramesPlotOptions options;
  options.show_grid = false;
  options.line_width = 3.0F;
  data.plot().frames({0, 1}, "a", "b", options).save_svg("styled.svg");
  std::cout << "saved styled.svg\n";
  return 0;
}
```

Output

```text
saved styled.svg
```
<!-- /example -->

![Output of Example 6](img/frames-6.svg)

### Example 7

An error: a key that is not there.

<!-- example: kindle/reference/archive_plot/frames_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Stream(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Stream(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Stream(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  });
  try {
    data.plot().frames({0, 1}, "price").save_svg("missing.svg");
    std::cout << "saved missing.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "frames: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
frames: Archive::plot().frames: unknown key 'price'. Available keys = [a, b, c]. Fix the spelling or remove 'price'.
```
<!-- /example -->

### Example 8

An error: an archive declared without a value cannot be drawn.

<!-- example: kindle/reference/archive_plot/frames_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    data.plot().frames({0}, "a").save_svg("frames.svg");
    std::cout << "saved frames.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "frames: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
frames: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`depth`](depth.md): another plot
- [`depth_compare`](depth_compare.md): another plot
- [`depth_facet`](depth_facet.md): another plot
- [`depth_rolling`](depth_rolling.md): another plot
- [`surface`](surface.md): another plot
- [`wireframe`](wireframe.md): another plot
- [`cloud3`](cloud3.md): another plot
- [`triplot`](triplot.md): another plot

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="depth_rolling.html">
    <span class="label">Previous</span>
    <span class="title">depth_rolling</span>
  </a>
  <a class="next-link" href="surface.html">
    <span class="label">Next</span>
    <span class="title">surface</span>
  </a>
</div>
