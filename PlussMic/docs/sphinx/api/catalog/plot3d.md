<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 04f89da2d9e2 -->

# Catalog::plot3d

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
CatalogPlot3DAccessor pluss::kindle::Catalog::plot3d() const
CatalogPlot3DAccessor pluss::kindle::Catalog::plot3d(const pluss::table::DataFramePlotOptions& options) const
```

## What It Does

Starts a chart in space: points, paths, counts, surfaces and wire grids over three keys.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | Settings shared by every chart, as for `plot`. |

## Returns

A `CatalogPlot3DAccessor`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The accessor for charts in space.

<!-- example: kindle/reference/catalog/plot3d_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0}))},
      {"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}))},
      {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0, 8.0, 1.0, 8.0}))},
  });
  data.plot3d().scatter("x", "a", "b").save_pdf("chart.pdf");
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

With shared settings: the size of the figure.

<!-- example: kindle/reference/catalog/plot3d_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0}))},
      {"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}))},
      {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0, 8.0, 1.0, 8.0}))},
  });
  pluss::table::DataFramePlotOptions options;
  options.width = 8.0;
  options.height = 6.0;
  data.plot3d(options).line("x", "a", "b").save_pdf("chart.pdf");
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

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/plot3d_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    none.plot3d().scatter("x", "a", "b").save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "plot3d: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
plot3d: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="plot.html">
    <span class="label">Previous</span>
    <span class="title">plot</span>
  </a>
  <a class="next-link" href="pow.html">
    <span class="label">Next</span>
    <span class="title">pow</span>
  </a>
</div>
