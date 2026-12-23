<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 117e06756190 -->

# DataFrame::plot

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFramePlotAccessor DataFrame::plot() const
DataFramePlotAccessor DataFrame::plot(const DataFramePlotOptions& options) const
```

## What It Does

Enters the 2D charting accessor bound to the current frame — line, step, area,
scatter, bar, histogram, box, violin, heatmap, and more, one chart kind per method.
`plot()` itself draws nothing; it just binds the frame (and, optionally, shared
chart-wide defaults like a default x-feature or hue-feature) and hands back an
accessor whose methods each return a `pluss::pl::Studio` — a chart/figure object from
the `PlussPl` plotting library, which owns its own reference documentation (rendering
backends, themes, saving to PNG/SVG, and so on). This page previews entry into the
accessor; it does not re-document `Studio` or every chart kind.

Every one of the accessor's 23 chart methods has its own dedicated, example-rich
reference page — start at the
[DataFramePlotAccessor API Reference](../../dataframe_plot_api_reference) and use its
left sidebar to jump straight to any method (`line`, `bar`, `scatter`, `hist`, `box`,
`heatmap`, `auto_plot`, and more).

- `plot()` never touches or copies the frame's data beyond what the requested chart
  needs to draw — it is a lightweight accessor, not a materialized copy.
- Every chart method returns a `pluss::pl::Studio`; that type's own methods (theming,
  sizing, legends, exporting) are documented in `PlussPl`'s reference, not here.
- Use [`plot3d()`](plot3d.md) instead for genuinely three-dimensional charts (3D
  scatter, 3D line); `plot()` covers only 2D chart kinds.

## Parameters

**options** (`const DataFramePlotOptions&`, optional)

Chart-wide defaults shared across every plot drawn from the returned accessor —
a default x-feature, a default hue-feature, a feature selection (`all_features`,
`include_features`, `exclude_features`), tick/label rotation, figure size, tight
layout, and more. Omit it to use the accessor's built-in defaults.

## Returns

`DataFramePlotAccessor`
    An accessor bound to the current frame (and, if given, `options`). Each of its
    methods (`.line()`, `.scatter()`, `.bar()`, `.hist()`, and so on) builds and
    returns a `pluss::pl::Studio` figure, ready to further customize or save.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Enter the plotting accessor and draw a line chart with default options.

<!-- example: table/reference/dataframe/plot_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  using namespace pluss::table;

  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
  });

  auto chart = sales.plot().line("month", "amount");
  chart.save_png("monthly_sales.png");
  std::cout << "panes: " << chart.panes().size() << ", traces in the first: " << chart.panes().front().trace_count() << "\n";
  return 0;
}
```

Output

```text
panes: 1, traces in the first: 1
```
<!-- /example -->

### Example 2

Share chart-wide options (a default x-feature) across every chart drawn from one accessor.

<!-- example: table/reference/dataframe/plot_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
  });
  DataFramePlotOptions options;
  options.default_x_feature = "month";

  auto accessor = sales.plot(options);
  auto chart = accessor.line("amount");  // uses "month" as x automatically
  std::cout << "panes: " << chart.panes().size() << ", traces in the first: " << chart.panes().front().trace_count() << "\n";
  return 0;
}
```

Output

```text
panes: 1, traces in the first: 1
```
<!-- /example -->

### Example 3

Choose the features once, for every plot made from the accessor.

<!-- example: table/reference/dataframe/plot_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto traffic = DataFrame({
      {"web",    Shelf(pluss::make_series({120.0, 135.0, 128.0, 160.0, 171.0, 150.0, 142.0, 168.0}))},
      {"mobile", Shelf(pluss::make_series({80.0, 95.0, 110.0, 130.0, 150.0, 120.0, 100.0, 140.0}))},
      {"email",  Shelf(pluss::make_series({40.0, 38.0, 45.0, 41.0, 50.0, 44.0, 39.0, 47.0}))},
  });

  auto plot = traffic.plot({.include_features = {"web", "email"}});
  auto lines = plot.line();   // web and email on one axes, against the row labels
  auto hists = plot.hist();   // one histogram each for web and email
  auto boxes = plot.box();    // one box each for web and email
  std::cout << "panes: " << boxes.panes().size() << ", traces in the first: " << boxes.panes().front().trace_count() << "\n";
  return 0;
}
```

Output

```text
panes: 1, traces in the first: 1
```
<!-- /example -->

### Example 4

Precedence: names in the call, then the plot's own selection, then the accessor's selection, then every numeric feature.

<!-- example: table/reference/dataframe/plot_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
  });
  auto traffic = DataFrame({
      {"web",    Shelf(pluss::make_series({120.0, 135.0, 128.0, 160.0, 171.0, 150.0, 142.0, 168.0}))},
      {"mobile", Shelf(pluss::make_series({80.0, 95.0, 110.0, 130.0, 150.0, 120.0, 100.0, 140.0}))},
      {"email",  Shelf(pluss::make_series({40.0, 38.0, 45.0, 41.0, 50.0, 44.0, 39.0, 47.0}))},
  });
  auto plot = traffic.plot({.include_features = {"web", "email"}});
  auto lines = [](const pluss::pl::Studio& fig) { return fig.panes().front().trace_count(); };
  std::cout << "accessor selection (web, email):        " << lines(plot.line()) << " traces\n";
  std::cout << "per-plot include_features = {mobile}:   "
            << lines(plot.line({.features = {.include_features = {"mobile"}}})) << " trace\n";
  std::cout << "names in the call, line(\"web\", \"mobile\"): " << lines(plot.line("web", "mobile")) << " trace\n";
  std::cout << "plain traffic.plot().line():            " << lines(traffic.plot().line()) << " traces\n";
  return 0;
}
```

Output

```text
accessor selection (web, email):        2 traces
per-plot include_features = {mobile}:   1 trace
names in the call, line("web", "mobile"): 1 trace
plain traffic.plot().line():            3 traces
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/plot_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

    auto sales = DataFrame({
        {"month",  Shelf(pluss::make_series({1, 2, 3, 4}))},
        {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
    });
  DataFrame bad;
  try {
      auto chart = bad.plot().line("month", "amount");
  } catch (const pluss::Error& e) {
    std::cout << "plot: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
plot: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::plot3d`](plot3d.md): the 3D counterpart to this accessor.
- [`DataFrame::sql`](sql.md), [`DataFrame::ts`](ts.md): other dedicated accessors
  entered the same way, previewed on their own pages.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="place.html">
    <span class="label">Previous</span>
    <span class="title">place</span>
  </a>
  <a class="next-link" href="plot3d.html">
    <span class="label">Next</span>
    <span class="title">plot3d</span>
  </a>
</div>

