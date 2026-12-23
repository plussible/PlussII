<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 17a3b5aca516 -->

# DataFramePlotAccessor::density

[Back to DataFramePlotAccessor API Reference](../../dataframe_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::table::DataFramePlotAccessor::density() const
pluss::pl::Studio pluss::table::DataFramePlotAccessor::density(const DensityPlotOptions& options) const
pluss::pl::Studio pluss::table::DataFramePlotAccessor::density(std::string_view feature, std::int64_t points = 128) const
pluss::pl::Studio pluss::table::DataFramePlotAccessor::density(pluss::msharp::RangeView::Of<std::string_view> features, std::int64_t points = 128) const
pluss::pl::Studio pluss::table::DataFramePlotAccessor::density(std::initializer_list<std::string_view> features, std::int64_t points = 128) const
pluss::pl::Studio pluss::table::DataFramePlotAccessor::density(std::string_view feature, const DensityPlotOptions& options) const
pluss::pl::Studio pluss::table::DataFramePlotAccessor::density(pluss::msharp::RangeView::Of<std::string_view> features, const DensityPlotOptions& options) const
pluss::pl::Studio pluss::table::DataFramePlotAccessor::density(std::initializer_list<std::string_view> features, const DensityPlotOptions& options) const
```

## What It Does

Draws a kernel-density estimate (a smoothed distribution curve) for one or more numeric
features. Unlike [`hist()`](hist.md), `density()` **always** overlays every requested
feature's curve on a single shared pane, regardless of how many features are requested —
there is no mosaic-grid mode here. A legend is shown automatically whenever more than one
feature is requested.

Follows the same numeric-feature validation as [`box()`](box.md) for its `features`
parameter. Called with no feature at all, `density()` draws every numeric feature of the frame,
or the features chosen by `options.features` or by the options given to `plot(...)`.

- Always overlays every requested feature on one shared pane — never a mosaic, unlike
  [`hist()`](hist.md).
- `points` is clamped to a minimum of `16` regardless of what's requested.
- With no feature named, every numeric feature is drawn (see Example 8), unless a selection
  is set in `options.features`.
- Returns a `pluss::pl::Studio` — see [`line()`](line.md)'s important callout for how to
  view or save the result.

## Parameters

**feature** (`std::string_view`)

A single numeric feature to draw as one density curve.

**features** (`pluss::RangeView<std::string_view>` or `std::initializer_list<std::string_view>`)

Several numeric features, each drawn as its own curve on the shared pane.

**points** (`std::int64_t`, default `128`)

The number of evaluation points used to draw each curve. Internally clamped to a
minimum of `16` regardless of what's passed — `density(feature, 1)` still draws a
16-point curve, not a degenerate one-point line.

**options** (`DensityPlotOptions`; with no feature named, the overload `density(options)` draws every numeric feature or the selection in `options.features`)

### `DensityPlotOptions` fields

| Field | Type | Default |
|---|---|---|
| `points` | `std::int64_t` | `128` |
| `alpha` | `double` | `1.0` |
| `line_width` | `double` | `1.5` |
| `features` | `FeatureSelection` | none | Chooses the features when none is named in the call: `all_features` (every numeric feature), `include_features` and `exclude_features` (names to keep or leave out). |

## Returns

`pluss::pl::Studio`
    A figure with one pane containing one kernel-density curve per requested feature,
    x-axis labeled `"value"`, y-axis labeled `"density"`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A single feature, default point count.

<!-- example: table/reference/dataframe_plot/density_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto exams = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0, 78.0, 88.0}))},
  });

  auto chart = exams.plot().density("midterm");

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 2

A single feature with an explicit point count.

<!-- example: table/reference/dataframe_plot/density_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto exams = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0, 78.0, 88.0}))},
  });
  auto chart = exams.plot().density("midterm", 256);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 3

Two features, overlaid on the same pane, via `initializer_list`.

<!-- example: table/reference/dataframe_plot/density_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto exams = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0, 78.0, 88.0}))},
  });
  auto chart = exams.plot().density({"midterm", "final"});
  chart.save_pdf("both_density.pdf");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 4

The same multi-feature call via a reusable `RangeView`.

<!-- example: table/reference/dataframe_plot/density_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto exams = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0, 78.0, 88.0}))},
  });
  std::vector<std::string_view> names{"midterm", "final"};
  auto chart = exams.plot().density(names);
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 5

An explicit `DensityPlotOptions`.

<!-- example: table/reference/dataframe_plot/density_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto exams = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0, 78.0, 88.0}))},
  });
  DensityPlotOptions density_options;
  density_options.points = 200;
  density_options.alpha = 0.7;
  density_options.line_width = 2.0;

  auto chart = exams.plot().density("midterm", density_options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 6

Multiple features with an explicit options object.

<!-- example: table/reference/dataframe_plot/density_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  DensityPlotOptions density_options;
  density_options.points = 200;
  density_options.alpha = 0.7;
  density_options.line_width = 2.0;
  auto exams = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0, 78.0, 88.0}))},
  });
  auto chart = exams.plot().density({"midterm", "final"}, density_options);
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 7

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_plot/density_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto exams = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0, 78.0, 88.0}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot().density("midterm");
  } catch (const pluss::Error& e) {
    std::cout << "density: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
density: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 8

With no feature named, every numeric feature of the frame is drawn.

<!-- example: table/reference/dataframe_plot/density_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto exams = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0, 78.0, 88.0}))},
  });
  auto chart = exams.plot().density();
  std::cout << "panes: " << chart.panes().size() << ", traces in the first: " << chart.panes().front().trace_count() << "\n";
  return 0;
}
```

Output

```text
panes: 1, traces in the first: 2
```
<!-- /example -->

### Example 9

Options without a feature: a selection in `options.features` leaves a feature out.

<!-- example: table/reference/dataframe_plot/density_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto exams = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0, 78.0, 88.0}))},
  });
  DensityPlotOptions options;
  options.features.exclude_features = {"final"};
  auto chart = exams.plot().density(options);
  std::cout << "panes: " << chart.panes().size() << ", traces in the first: " << chart.panes().front().trace_count() << "\n";
  return 0;
}
```

Output

```text
panes: 1, traces in the first: 1
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::hist`](hist.md): binned frequency counts instead of a smoothed
  curve, with its mosaic-grid layout for multiple features.
- [`DataFramePlotAccessor::box`](box.md) / [`violin`](violin.md): other distribution-shape
  summaries.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="corr_heatmap.html">
    <span class="label">Previous</span>
    <span class="title">corr_heatmap</span>
  </a>
  <a class="next-link" href="heatmap.html">
    <span class="label">Next</span>
    <span class="title">heatmap</span>
  </a>
</div>

