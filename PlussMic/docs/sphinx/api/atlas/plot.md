<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fd312dcc243a -->

# Atlas::plot

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::AtlasPlotAccessor pluss::table::Atlas::plot() const
pluss::table::AtlasPlotAccessor pluss::table::Atlas::plot(const AtlasPlotOptions& options) const
```

## What It Does

Returns the accessor that draws the atlas: frames, surfaces, depth comparisons, facets and the other plots listed on [`AtlasPlotAccessor`](../../atlas_plot_accessor_api_reference). The second form sets the options of every plot at once.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | An `AtlasPlotOptions` with the settings of every plot; its fields are on [`AtlasPlotAccessor`](../../atlas_plot_accessor_api_reference). |

## Returns

An `AtlasPlotAccessor`.

## Errors

Raises `pluss::Error` when the plots are drawn from an atlas with no frames.

## Practical Examples

### Example 1

A depth plot of one feature.

<!-- example: table/reference/atlas/plot_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  const auto figure = data.plot().depth("score");
  figure.save_pdf("depth.pdf");
  std::cout << "saved depth.pdf\n";
  return 0;
}
```

Output

```text
saved depth.pdf
```
<!-- /example -->

### Example 2

All the options at once.

<!-- example: table/reference/atlas/plot_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  pluss::table::AtlasPlotOptions options;
  options.depth_compare.statistic = pluss::table::AtlasDepthStatistic::Max;
  const auto figure = data.plot(options).depth_compare();
  figure.save_pdf("max.pdf");
  std::cout << "saved max.pdf\n";
  return 0;
}
```

Output

```text
saved max.pdf
```
<!-- /example -->

### Example 3

Surfaces over depth and cases.

<!-- example: table/reference/atlas/plot_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  const auto figure = data.plot().surface("score");
  figure.save_pdf("surface.pdf");
  std::cout << "saved surface.pdf\n";
  return 0;
}
```

Output

```text
saved surface.pdf
```
<!-- /example -->

### Example 4

An error: an atlas with no frames has nothing to draw.

<!-- example: table/reference/atlas/plot_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;
using pluss::table::DataFrame;

int main() {
  const auto data = Atlas(std::vector<DataFrame>{});
  try {
    data.plot().depth("score");
  } catch (const pluss::Error& e) {
    std::cout << "plot: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
plot: Atlas::plot().depth: atlas has no frames
```
<!-- /example -->

## See Also

- [`ts`](ts.md): time-series operations

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="notnull.html">
    <span class="label">Previous</span>
    <span class="title">notnull</span>
  </a>
  <a class="next-link" href="relabel_depth.html">
    <span class="label">Next</span>
    <span class="title">relabel_depth</span>
  </a>
</div>
