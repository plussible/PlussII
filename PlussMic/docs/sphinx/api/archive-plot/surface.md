<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0295154c89cd -->

# ArchivePlotAccessor::surface

[Back to ArchivePlotAccessor API Reference](../../archive_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::ArchivePlotAccessor::surface(std::string_view key) const
pluss::pl::Studio pluss::kindle::ArchivePlotAccessor::surface(std::string_view key, const pluss::table::Surface3DPlotOptions& options) const
```

## What It Does

Draws one key as a 3D surface: its value at every record, in every catalog, forms a filled sheet over record position and depth.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The key to draw. |
| `options` | A `Surface3DPlotOptions` with `scene` (camera and axes) and `trace` (colour, shading, line width) settings. |

## Returns

A `pluss::pl::Studio`: call `save_pdf`, `save_svg` or `show` on it; it cannot be printed with `<<`.

## Errors

Raises `pluss::Error` when a key named is not in the archive (the message names the closest key and lists the keys there are), when the archive has no catalogs, and when the archive was declared without a value.

## Practical Examples

### Example 1

A key as a surface.

<!-- example: kindle/reference/archive_plot/surface_1.cpp -->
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
  data.plot().surface("a").save_svg("surface.svg");
  std::cout << "saved surface.svg\n";
  return 0;
}
```

Output

```text
saved surface.svg
```
<!-- /example -->

![Output of Example 1](img/surface-1.svg)

### Example 2

The depth labels, when set, name the depth axis.

<!-- example: kindle/reference/archive_plot/surface_2.cpp -->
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
  data.plot().surface("b").save_svg("labelled.svg");
  std::cout << "saved labelled.svg\n";
  return 0;
}
```

Output

```text
saved labelled.svg
```
<!-- /example -->

![Output of Example 2](img/surface-2.svg)

### Example 3

With options: a slimmer trace line.

<!-- example: kindle/reference/archive_plot/surface_3.cpp -->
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
  pluss::table::Surface3DPlotOptions options;
  options.trace.line_width = 0.5F;
  data.plot().surface("a", options).save_svg("styled.svg");
  std::cout << "saved styled.svg\n";
  return 0;
}
```

Output

```text
saved styled.svg
```
<!-- /example -->

![Output of Example 3](img/surface-3.svg)

### Example 4

An error: a key that is not there.

<!-- example: kindle/reference/archive_plot/surface_4.cpp -->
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
    data.plot().surface("price").save_svg("missing.svg");
    std::cout << "saved missing.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "surface: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
surface: Archive::plot().surface: unknown key 'price'. Available keys = [a, b, c]. Fix the spelling or remove 'price'.
```
<!-- /example -->

### Example 5

An error: an archive declared without a value cannot be drawn.

<!-- example: kindle/reference/archive_plot/surface_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    data.plot().surface("a").save_svg("surface.svg");
    std::cout << "saved surface.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "surface: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
surface: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`frames`](frames.md): another plot
- [`depth`](depth.md): another plot
- [`depth_compare`](depth_compare.md): another plot
- [`depth_facet`](depth_facet.md): another plot
- [`depth_rolling`](depth_rolling.md): another plot
- [`wireframe`](wireframe.md): another plot
- [`cloud3`](cloud3.md): another plot
- [`triplot`](triplot.md): another plot

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="frames.html">
    <span class="label">Previous</span>
    <span class="title">frames</span>
  </a>
  <a class="next-link" href="triplot.html">
    <span class="label">Next</span>
    <span class="title">triplot</span>
  </a>
</div>
