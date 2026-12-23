<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3f9665753399 -->

# DataFramePlotAccessor::auto_plot

[Back to DataFramePlotAccessor API Reference](../../dataframe_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio DataFramePlotAccessor::auto_plot(
    pluss::RangeView<std::string_view> features = {}) const

pluss::pl::Studio DataFramePlotAccessor::auto_plot(
    pluss::RangeView<std::string_view> features,
    const AutoPlotOptions& options) const
```

## What It Does

Picks a chart type automatically for the requested (or inferred) numeric features and
delegates to the corresponding method on this same accessor — `auto_plot()` never draws
anything itself; every branch ends by calling straight into `bar()`, `line()`, `scatter()`,
`bar_stacked()`, `area_stacked()`, `scatter_matrix()`, or `corr_heatmap()`. The routing is a
fully deterministic decision tree based on how many numeric features resolve, whether the
frame's row labels are categorical/temporal, how many rows the frame has, whether a
hue-capable feature exists, and whether every selected column is non-negative. It exists for
quick, exploratory looks at a frame without having to pick a chart type by hand — for
anything beyond "show me something reasonable," reach for the specific method directly
instead.

The two-argument overload's `AutoPlotOptions` is currently an empty value (reserved for
future use) — it has no effect on routing or rendering today; both overloads behave
identically.

Feature resolution follows the same rule as [`box()`](box.md): empty (default) `features`
infers every numeric feature in the frame, and an explicitly-passed non-numeric name throws
— see [`box()`](box.md)'s important callout for the exact rule and throw text.

```{important} The decision tree, in order
Given the resolved feature names (`names`) and whether `features` was passed non-empty
(`explicit_features`), the first matching rule below wins:

1. **Exactly one numeric feature.** If the frame's row-label shelf is Note-, Timeline-, or
   TimeIndex-kind ("labeled") **and** the frame has 16 or fewer rows, routes to
   `bar(names.front())`. Otherwise routes to `line(names.front())`.
2. **Exactly two numeric features, and `features` was left empty/default.** If the frame
   has *any* Note/Timeline/TimeIndex-kind feature (checked across the whole frame, not just
   the two selected numeric ones), routes to `scatter(names[0], names[1], hue)` using the
   *first* such feature (in the frame's own column order) as the hue. This rule is skipped
   entirely — even with the same two resolved features — when `features` was passed
   explicitly rather than left empty.
3. **Two or three numeric features, labeled row axis, and every selected column
   non-negative** (non-finite cells treated as `0` for this check only). If the frame has 12
   or fewer rows, routes to `bar_stacked()` over the selected features; otherwise routes to
   `area_stacked()`.
4. **Two, three, or four numeric features, and the frame "prefers an index plot"** — true
   when the row-label shelf is labeled-kind, *or* the frame has more than 24 rows (either
   condition alone is enough). Routes to `line()` with all selected features as `y_features`.
5. **Five or fewer numeric features, and 256 or fewer rows.** Routes to a scatter-matrix
   view equivalent to `scatter_matrix(names)` with default options (`Full` triangle).
6. **Everything else** (more than five features, or too many rows for step 5 to apply).
   Routes to a correlation-heatmap view equivalent to `corr_heatmap(names)` with default
   options.
```

- Every branch delegates to another method on this same accessor — `auto_plot()` performs
  no rendering of its own.
- Rule 2 (hue scatter) only fires when `features` is left at its empty default; an explicit
  two-feature request skips straight past it.
- `AutoPlotOptions` is currently empty and has no effect.
- Empty (default) `features` infers every numeric feature — see [`box()`](box.md)'s
  important callout for the exact rule.
- Returns a `pluss::pl::Studio` — see [`line()`](line.md)'s important callout for how to
  view or save the result.

## Parameters

**features** (`pluss::RangeView<std::string_view>`, default `{}`)

Numeric features to consider. Empty (the default) infers every numeric feature in the
frame — see [`box()`](box.md)'s important callout for the exact rule. Whether this
argument was left empty or passed explicitly also affects routing directly (rule 2
above only fires for the default/empty case).

**options** (`AutoPlotOptions`)
**AutoPlotOptions options:** no configurable fields.

Currently empty; reserved for future routing controls.

## Returns

`pluss::pl::Studio`
    Whatever the routed-to method returns — the figure shape (pane count, trace kind, axis
    labels) depends entirely on which rule fired.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

One numeric feature, labeled (Note-kind) row axis, few rows: routes to `bar()`.

<!-- example: table/reference/dataframe_plot/auto_plot_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto monthly = DataFrame({
      {"revenue", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
  }, Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"})));

  auto chart = monthly.plot().auto_plot();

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

One numeric feature, default (numeric) row axis: routes to `line()`.

<!-- example: table/reference/dataframe_plot/auto_plot_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto trend = DataFrame({
      {"temperature", Shelf(pluss::make_series({18.0, 19.5, 21.0, 20.5, 22.0}))},
  });

  auto chart = trend.plot().auto_plot();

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

Two numeric features (default/empty `features`), with a hue-capable feature elsewhere in the frame: routes to `scatter()` with that feature as hue.

<!-- example: table/reference/dataframe_plot/auto_plot_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto flowers = DataFrame({
      {"sepal_length", Shelf(pluss::make_series({5.1, 6.7, 5.8, 6.3}))},
      {"petal_length", Shelf(pluss::make_series({1.4, 5.2, 5.1, 6.0}))},
      {"species",      Shelf(pluss::make_note({"setosa", "virginica", "virginica", "virginica"}))},
  });

  auto chart = flowers.plot().auto_plot();
  chart.save_pdf("flowers_auto.pdf");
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

The same two numeric features, but requested explicitly: the hue-scatter rule is skipped even though `species` still exists.

<!-- example: table/reference/dataframe_plot/auto_plot_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto flowers = DataFrame({
      {"sepal_length", Shelf(pluss::make_series({5.1, 6.7, 5.8, 6.3}))},
      {"petal_length", Shelf(pluss::make_series({1.4, 5.2, 5.1, 6.0}))},
      {"species",      Shelf(pluss::make_note({"setosa", "virginica", "virginica", "virginica"}))},
  });
  auto chart = flowers.plot().auto_plot({"sepal_length", "petal_length"});
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 4
```
<!-- /example -->

### Example 5

Two non-negative features, labeled row axis, few rows: routes to `bar_stacked()`.

<!-- example: table/reference/dataframe_plot/auto_plot_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto budget = DataFrame({
      {"engineering", Shelf(pluss::make_series({40.0, 45.0, 42.0}))},
      {"sales",       Shelf(pluss::make_series({20.0, 22.0, 25.0}))},
  }, Shelf(pluss::make_note({"Q1", "Q2", "Q3"})));

  auto chart = budget.plot().auto_plot();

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

The same shape but with more than 12 rows: routes to `area_stacked()` instead.

<!-- example: table/reference/dataframe_plot/auto_plot_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  std::vector<double> eng(20, 40.0), sales(20, 20.0);
  auto wide_budget = DataFrame({
      {"engineering", Shelf(pluss::make_series(eng))},
      {"sales",       Shelf(pluss::make_series(sales))},
  }, Shelf(pluss::make_note(std::vector<std::string>(20, "Q"))));

  auto chart = wide_budget.plot().auto_plot();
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

Three numeric features, no labeled axis, more than 24 rows: routes to a multi-feature `line()`.

<!-- example: table/reference/dataframe_plot/auto_plot_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  std::vector<double> a, b, c;
  for (int i = 0; i < 30; ++i) {
    a.push_back(static_cast<double>(i));
    b.push_back(static_cast<double>(i) * 1.5);
    c.push_back(static_cast<double>(i) * -0.5);
  }

  auto series = DataFrame({
      {"a", Shelf(pluss::make_series(a))},
      {"b", Shelf(pluss::make_series(b))},
      {"c", Shelf(pluss::make_series(c))},
  });

  auto chart = series.plot().auto_plot();

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 8

Five numeric features, few rows, no other rule matching first: routes to a scatter-matrix.

<!-- example: table/reference/dataframe_plot/auto_plot_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto metrics = DataFrame({
      {"m1", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"m2", Shelf(pluss::make_series({5.0, 4.0, 3.0, 2.0, 1.0}))},
      {"m3", Shelf(pluss::make_series({2.0, 2.0, 3.0, 3.0, 4.0}))},
      {"m4", Shelf(pluss::make_series({-1.0, 0.0, 1.0, 0.0, -1.0}))},
      {"m5", Shelf(pluss::make_series({10.0, 12.0, 9.0, 14.0, 11.0}))},
  });

  auto chart = metrics.plot().auto_plot();

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 25
```
<!-- /example -->

### Example 9

More than five numeric features: routes to a correlation heatmap.

<!-- example: table/reference/dataframe_plot/auto_plot_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto wide_metrics = DataFrame({
      {"m1", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"m2", Shelf(pluss::make_series({3.0, 2.0, 1.0}))},
      {"m3", Shelf(pluss::make_series({2.0, 3.0, 1.0}))},
      {"m4", Shelf(pluss::make_series({1.0, 1.0, 2.0}))},
      {"m5", Shelf(pluss::make_series({4.0, 3.0, 2.0}))},
      {"m6", Shelf(pluss::make_series({0.0, 1.0, 0.0}))},
  });

  auto chart = wide_metrics.plot().auto_plot();
  chart.save_pdf("wide_metrics_auto.pdf");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 10

A non-numeric feature name in an explicit request throws, same as [`box()`](box.md).

<!-- example: table/reference/dataframe_plot/auto_plot_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = DataFrame({
      {"revenue", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"region",  Shelf(pluss::make_note({"East", "West", "East"}))},
  });

  try {
    auto bad = tagged.plot().auto_plot({"revenue", "region"});
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
DataFrame::plot().auto_plot: feature 'region' is not a numeric Series
```
<!-- /example -->

### Example 11

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_plot/auto_plot_11.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto monthly = DataFrame({
      {"revenue", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
  }, Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"})));
  DataFrame bad;
  try {
    auto chart = bad.plot().auto_plot();
  } catch (const pluss::Error& e) {
    std::cout << "auto_plot: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
auto_plot: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::brief`](brief.md): a fixed textual summary instead of an
  automatically chosen chart type.
- Every method named in the decision tree above (`bar`, `line`, `scatter`, `bar_stacked`,
  `area_stacked`, `scatter_matrix`, `corr_heatmap`): the actual chart-drawing methods
  `auto_plot()` delegates to.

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

