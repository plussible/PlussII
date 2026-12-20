<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 80763bbd9c96 -->

# CatalogPlotAccessor::auto_plot

[Back to CatalogPlotAccessor API Reference](../../catalog_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::auto_plot() const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::auto_plot(const pluss::kindle::CatalogAutoPlotOptions& options) const
```

## What It Does

Chooses a fitting chart for the keys of the catalog and draws it.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | Which keys to consider (`keys`). |

### Fields of `pluss::kindle::CatalogAutoPlotOptions`

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `keys` | ``pluss::kindle::KeySelection`` | `all numeric keys` | Which keys are drawn when none are named: `all_keys`, `include_keys`, `exclude_keys`. |

## Returns

A `pluss::pl::Studio` holding the figure. Save it with `save_pdf` or display it with `show`.

## Errors

Raises `pluss::Error` when a named key does not exist or is not made of numbers, or when the catalog was declared without a value.

## Practical Examples

### Example 1

A chart chosen from the keys.

<!-- example: kindle/reference/catalog_plot/auto_plot_1.cpp -->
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
  data.plot().auto_plot().save_pdf("chart.pdf");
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

Only some keys.

<!-- example: kindle/reference/catalog_plot/auto_plot_2.cpp -->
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
  pluss::kindle::CatalogAutoPlotOptions options;
  options.keys.include_keys = {"a", "b"};
  data.plot().auto_plot(options).save_pdf("chart.pdf");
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

Every key.

<!-- example: kindle/reference/catalog_plot/auto_plot_3.cpp -->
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
  pluss::kindle::CatalogAutoPlotOptions options;
  options.keys.all_keys = true;
  data.plot().auto_plot(options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 4

An error: a key that does not exist.

<!-- example: kindle/reference/catalog_plot/auto_plot_4.cpp -->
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
  pluss::kindle::CatalogAutoPlotOptions options;
  options.keys.include_keys = {"zzz"};
  try {
    data.plot().auto_plot(options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "auto_plot: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
auto_plot: Catalog::plot().auto_plot: include_keys names unknown key 'zzz'. Available keys = [x, a, b]. Fix the spelling or remove 'zzz' from include_keys.
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be drawn.

<!-- example: kindle/reference/catalog_plot/auto_plot_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    none.plot().auto_plot().save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "auto_plot: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
auto_plot: Catalog::plot().auto_plot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="area_stacked.html">
    <span class="label">Previous</span>
    <span class="title">area_stacked</span>
  </a>
  <a class="next-link" href="bar.html">
    <span class="label">Next</span>
    <span class="title">bar</span>
  </a>
</div>
