<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e023d7495146 -->

# DataFramePlotAccessor::bar

[Back to DataFramePlotAccessor API Reference](../../dataframe_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio DataFramePlotAccessor::bar() const

pluss::pl::Studio DataFramePlotAccessor::bar(const BarPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::bar(std::string_view x_feature, const BarPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::bar(pluss::RangeView<std::string_view> y_features, const BarPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::bar(std::initializer_list<std::string_view> y_features, const BarPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::bar(std::string_view y_feature) const

pluss::pl::Studio DataFramePlotAccessor::bar(std::string_view x_feature, std::string_view y_feature) const

pluss::pl::Studio DataFramePlotAccessor::bar(std::string_view x_feature, std::string_view y_feature, const BarPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::bar(pluss::RangeView<std::string_view> y_features) const

pluss::pl::Studio DataFramePlotAccessor::bar(std::initializer_list<std::string_view> y_features) const

pluss::pl::Studio DataFramePlotAccessor::bar(std::string_view x_feature, pluss::RangeView<std::string_view> y_features) const

pluss::pl::Studio DataFramePlotAccessor::bar(std::string_view x_feature, std::initializer_list<std::string_view> y_features) const

pluss::pl::Studio DataFramePlotAccessor::bar(std::string_view x_feature, pluss::RangeView<std::string_view> y_features, const BarPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::bar(std::string_view x_feature, std::initializer_list<std::string_view> y_features, const BarPlotOptions& options) const
```

## What It Does

Draws one bar per row for a single y-feature, or **grouped** (side-by-side) bars per row
when several y-features are requested — each feature gets its own narrower bar sharing the
row's axis position, rather than stacking (see [`bar_stacked()`](bar_stacked.md) for the
accumulating variant). Same three overload families and x-axis-resolution rules as
[`line()`](line.md).

See [`line()`](line.md) for the shared x-axis-resolution rules and `Studio`-return / no-`cout`
mechanics.

- One y-feature draws a plain bar series; several draw grouped (not stacked) bars — see
  [`bar_stacked()`](bar_stacked.md) for stacking.
- `horizontal = true` swaps which axis the bars extend along.
- `ci_enabled = true` switches to aggregated mean-plus-confidence-interval bars, grouping
  rows that share an x-axis position; a lone row in a group still bars at its own value with
  a zero-width whisker.
- Returns a `pluss::pl::Studio` — see [`line()`](line.md)'s important callout for how to
  view or save the result.

## Parameters

**y_feature** / **y_features**

One or more numeric features. A single feature draws one bar series; several draw
grouped bars sharing each axis position. At least one is required — an empty list
throws `"DataFrame::plot().bar: at least one y feature is required"`.

**x_feature** (`std::string_view`)

Same three-step resolution as [`line()`](line.md) — falls back to the frame's row
labels (titled `"case"`) if omitted with no default set.

**options** (`BarPlotOptions`)

### `BarPlotOptions` fields

| Field | Type | Default |
|---|---|---|
| `ci_enabled` | `bool` | `false` |
| `ci_level` | `double` | `0.95` |
| `horizontal` | `bool` | `false` |
| `align` | `XYAlignOptions` | default constructed |

`horizontal = true` swaps the chart's orientation: bars extend along the x-axis instead
of the y-axis, and the category axis becomes the vertical one.

    `ci_enabled = true` switches from "one bar per row" to **aggregated** bars: rows sharing
    the same x-axis position (same category label, or same numeric x-value) are grouped,
    each bar's height becomes the **mean** of that group, and a whisker/error-bar trace is
    overlaid showing a normal-approximation confidence interval at `ci_level` (default
    `0.95`, i.e. roughly ±1.96 standard errors). A group with only one row still draws a bar
    (at that row's own value, as its "mean") but its whisker has zero width — there's no
    variance to estimate from a single sample.

    `align` is present but inert here — see [`line()`](line.md)'s note on the field.

## Returns

`pluss::pl::Studio`
    A figure with one pane containing one bar trace per y-feature (grouped side-by-side if
    more than one), plus a whisker trace per y-feature when `ci_enabled = true`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A single feature, explicit categorical x-axis.

<!-- example: table/reference/dataframe_plot/bar_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"amount", Shelf(pluss::make_series({320.0, 180.0, 240.0}))},
  });

  auto chart = sales.plot().bar("city", "amount");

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

Two y-features, grouped (side-by-side) bars sharing each x position.

<!-- example: table/reference/dataframe_plot/bar_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto exams = DataFrame({
      {"student", Shelf(pluss::make_note({"Laurel", "Kojo", "Ama"}))},
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 79.0, 95.0}))},
  });

  auto chart = exams.plot().bar("student", {"midterm", "final"});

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

The same grouped call via a reusable `RangeView`.

<!-- example: table/reference/dataframe_plot/bar_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto exams = DataFrame({
      {"student", Shelf(pluss::make_note({"Laurel", "Kojo", "Ama"}))},
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 79.0, 95.0}))},
  });
  std::vector<std::string_view> y_names{"midterm", "final"};
  auto chart = exams.plot().bar("student", y_names);
  chart.save_pdf("exams.pdf");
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

No `x_feature`: falls back to the frame's own row labels, exactly like every other chart method on this accessor — see [`line()`](line.md)'s Example 3.

<!-- example: table/reference/dataframe_plot/bar_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"amount", Shelf(pluss::make_series({320.0, 180.0, 240.0}))},
  });
  auto chart = sales.plot().bar("amount");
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

`horizontal = true` — bars extend sideways, category axis runs vertically.

<!-- example: table/reference/dataframe_plot/bar_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"amount", Shelf(pluss::make_series({320.0, 180.0, 240.0}))},
  });
  BarPlotOptions horizontal_options;
  horizontal_options.horizontal = true;

  auto chart = sales.plot().bar("city", "amount", horizontal_options);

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

`ci_enabled = true` — rows sharing the same category are aggregated into a mean bar with a confidence-interval whisker.

<!-- example: table/reference/dataframe_plot/bar_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto repeated = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Accra", "Accra", "Tema", "Tema"}))},
      {"amount", Shelf(pluss::make_series({300.0, 320.0, 340.0, 175.0, 185.0}))},
  });

  BarPlotOptions ci_options;
  ci_options.ci_enabled = true;
  ci_options.ci_level = 0.90;

  auto chart = repeated.plot().bar("city", "amount", ci_options);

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

<!-- example: table/reference/dataframe_plot/bar_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"amount", Shelf(pluss::make_series({320.0, 180.0, 240.0}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot().bar("city", "amount");
  } catch (const pluss::Error& e) {
    std::cout << "bar: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bar: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::bar_stacked`](bar_stacked.md): the accumulating counterpart.
- [`DataFramePlotAccessor::line`](line.md): the canonical explanation of this accessor's
  shared mechanics.
- [`DataFramePlotAccessor::box`](box.md) / [`violin`](violin.md): distribution-shape
  summaries, an alternative to `ci_enabled`'s mean-and-interval view.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="auto_plot.html">
    <span class="label">Previous</span>
    <span class="title">auto_plot</span>
  </a>
  <a class="next-link" href="bar_stacked.html">
    <span class="label">Next</span>
    <span class="title">bar_stacked</span>
  </a>
</div>

