<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d0dcc3a82e78 -->

# ArchivePlotAccessor::depth

[Back to ArchivePlotAccessor API Reference](../../archive_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::ArchivePlotAccessor::depth(std::string_view key) const
pluss::pl::Studio pluss::kindle::ArchivePlotAccessor::depth(std::string_view key, const pluss::table::AtlasDepthPlotOptions& options) const
```

## What It Does

Reduces one key to a single number for each catalog and draws those numbers against depth: one point for each catalog, joined into a line, with a band between a lower and an upper statistic around it.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The key to reduce. |
| `options` | An `AtlasDepthPlotOptions`; its fields are listed below. |

### AtlasDepthPlotOptions fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `center` | `AtlasDepthStatistic` | `Mean` | The statistic drawn as the line: `Mean`, `Median`, `Min` or `Max`. |
| `lower` | `std::optional<AtlasDepthStatistic>` | `Min` | The lower edge of the band; empty draws no band. |
| `upper` | `std::optional<AtlasDepthStatistic>` | `Max` | The upper edge of the band; empty draws no band. |
| `show_grid` | `bool` | `true` | Whether grid lines are drawn. |
| `center_trace_width` | `float` | `1.5` | Width of the centre line. |
| `band_trace_width` | `float` | `1.0` | Width of the band edges. |

## Returns

A `pluss::pl::Studio`: call `save_pdf`, `save_svg` or `show` on it; it cannot be printed with `<<`.

## Errors

Raises `pluss::Error` when a key named is not in the archive (the message names the closest key and lists the keys there are), when the archive has no catalogs, and when the archive was declared without a value.

## Practical Examples

### Example 1

The mean of a key at each depth, with a min-to-max band.

<!-- example: kindle/reference/archive_plot/depth_1.cpp -->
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
  data.plot().depth("a").save_svg("depth.svg");
  std::cout << "saved depth.svg\n";
  return 0;
}
```

Output

```text
saved depth.svg
```
<!-- /example -->

![Output of Example 1](img/depth-1.svg)

### Example 2

The depth labels name the points.

<!-- example: kindle/reference/archive_plot/depth_2.cpp -->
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
  },
      Stream(pluss::make_note({"mon", "tue", "wed"})));
  data.plot().depth("a").save_svg("labelled.svg");
  std::cout << "saved labelled.svg\n";
  return 0;
}
```

Output

```text
saved labelled.svg
```
<!-- /example -->

![Output of Example 2](img/depth-2.svg)

### Example 3

The median as the centre line.

<!-- example: kindle/reference/archive_plot/depth_3.cpp -->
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
  pluss::table::AtlasDepthPlotOptions options;
  options.center = pluss::table::AtlasDepthStatistic::Median;
  data.plot().depth("a", options).save_svg("median.svg");
  std::cout << "saved median.svg\n";
  return 0;
}
```

Output

```text
saved median.svg
```
<!-- /example -->

![Output of Example 3](img/depth-3.svg)

### Example 4

No band: leave `lower` and `upper` empty.

<!-- example: kindle/reference/archive_plot/depth_4.cpp -->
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
  pluss::table::AtlasDepthPlotOptions options;
  options.lower = std::nullopt;
  options.upper = std::nullopt;
  data.plot().depth("a", options).save_svg("noband.svg");
  std::cout << "saved noband.svg\n";
  return 0;
}
```

Output

```text
saved noband.svg
```
<!-- /example -->

![Output of Example 4](img/depth-4.svg)

### Example 5

Other statistics for the band, and style.

<!-- example: kindle/reference/archive_plot/depth_5.cpp -->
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
  pluss::table::AtlasDepthPlotOptions options;
  options.lower = pluss::table::AtlasDepthStatistic::Median;
  options.upper = pluss::table::AtlasDepthStatistic::Max;
  options.show_grid = false;
  options.center_trace_width = 3.0F;
  data.plot().depth("a", options).save_svg("styled.svg");
  std::cout << "saved styled.svg\n";
  return 0;
}
```

Output

```text
saved styled.svg
```
<!-- /example -->

![Output of Example 5](img/depth-5.svg)

### Example 6

An error: a key that is not there.

<!-- example: kindle/reference/archive_plot/depth_6.cpp -->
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
    data.plot().depth("price").save_svg("missing.svg");
    std::cout << "saved missing.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
depth: Archive::plot().depth: unknown key 'price'. Available keys = [a, b, c]. Fix the spelling or remove 'price'.
```
<!-- /example -->

### Example 7

An error: an archive declared without a value cannot be drawn.

<!-- example: kindle/reference/archive_plot/depth_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    data.plot().depth("a").save_svg("depth.svg");
    std::cout << "saved depth.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
depth: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`frames`](frames.md): another plot
- [`depth_compare`](depth_compare.md): another plot
- [`depth_facet`](depth_facet.md): another plot
- [`depth_rolling`](depth_rolling.md): another plot
- [`surface`](surface.md): another plot
- [`wireframe`](wireframe.md): another plot
- [`cloud3`](cloud3.md): another plot
- [`triplot`](triplot.md): another plot

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cloud3.html">
    <span class="label">Previous</span>
    <span class="title">cloud3</span>
  </a>
  <a class="next-link" href="depth_compare.html">
    <span class="label">Next</span>
    <span class="title">depth_compare</span>
  </a>
</div>
