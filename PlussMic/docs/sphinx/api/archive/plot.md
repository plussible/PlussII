<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4bafcda5abfd -->

# Archive::plot

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::ArchivePlotAccessor pluss::kindle::Archive::plot() const
pluss::kindle::ArchivePlotAccessor pluss::kindle::Archive::plot(const pluss::kindle::KeySelection& keys) const
pluss::kindle::ArchivePlotAccessor pluss::kindle::Archive::plot(const pluss::kindle::ArchivePlotOptions& options) const
```

## What It Does

Returns the accessor that draws the archive: frames, surfaces, depth comparisons, facets and the other plots listed on [`ArchivePlotAccessor`](../../archive_plot_accessor_api_reference). The overloads set which keys a key-selecting plot uses, or all the options at once.

## Parameters

| Parameter | Meaning |
|---|---|
| `keys` | A `KeySelection`: `all_keys`, `include_keys`, `exclude_keys`. |
| `options` | An `ArchivePlotOptions` with the settings of every plot; its fields are on [`ArchivePlotAccessor`](../../archive_plot_accessor_api_reference). |

## Returns

An `ArchivePlotAccessor`.

## Errors

Raises `pluss::Error` when a selected key is not in the archive; the plots raise when the archive has no catalogs.

## Practical Examples

### Example 1

A depth plot of one key.

<!-- example: kindle/reference/archive/plot_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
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

Select keys once for every plot that selects keys.

<!-- example: kindle/reference/archive/plot_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  pluss::kindle::KeySelection keys;
  keys.include_keys = {"score"};
  const auto figure = data.plot(keys).depth_compare();
  figure.save_pdf("compare.pdf");
  std::cout << "saved compare.pdf\n";
  return 0;
}
```

Output

```text
saved compare.pdf
```
<!-- /example -->

### Example 3

All the options at once.

<!-- example: kindle/reference/archive/plot_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  pluss::kindle::ArchivePlotOptions options;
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

### Example 4

An error: an archive with no catalogs has nothing to draw.

<!-- example: kindle/reference/archive/plot_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;

int main() {
  const auto data = Archive(std::vector<Catalog>{});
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
plot: Archive::plot().depth: the archive has no catalogs to draw
```
<!-- /example -->

## See Also

- [`keys`](keys.md): select keys for every plot

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nrecords.html">
    <span class="label">Previous</span>
    <span class="title">nrecords</span>
  </a>
  <a class="next-link" href="rename.html">
    <span class="label">Next</span>
    <span class="title">rename</span>
  </a>
</div>
