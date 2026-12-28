<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 844b5a3502c8 -->

# DataFramePlotAccessor::scatter

[Back to DataFramePlotAccessor API Reference](../../dataframe_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio DataFramePlotAccessor::scatter(std::string_view x_feature,
                                                  std::string_view y_feature,
                                                  std::optional<std::string_view> hue_feature = std::nullopt) const

pluss::pl::Studio DataFramePlotAccessor::scatter(std::string_view x_feature,
                                                  std::string_view y_feature,
                                                  std::optional<std::string_view> hue_feature,
                                                  const ScatterPlotOptions& options) const
```

## What It Does

Draws one point per row at `(x_feature, y_feature)`, optionally split into separate,
distinctly colored/labeled point groups by a categorical `hue_feature`. Unlike
[`line()`](line.md)/[`step()`](step.md)/[`area()`](area.md)/[`bar()`](bar.md), `scatter()`
takes **both x and y as required, plain (non-optional) arguments** — there is no "fall back
to the frame's row labels" behavior here, since a scatter plot needs two independent
numeric axes, not one axis plus a case index.

See [`line()`](line.md) for the `Studio`-return / no-`cout` mechanics shared by this whole
accessor.

```{important} hue_feature has its own default-resolution and a stricter type requirement
`hue_feature` resolves the same way `x_feature` does elsewhere on this accessor: an
explicit argument wins, otherwise `options.default_hue_feature` (set via
`df.plot(options)`) is used if present, otherwise there's no hue at all and every point is
drawn as one plain trace. Unlike `andrews_curves()`/`parallel()`/`radviz()`'s
`class_feature` (which accepts any feature and converts it to text), a resolved
`hue_feature` here **must** already be Note-, Timeline-, or TimeIndex-kind — a plain
numeric `Series` hue feature throws `"DataFrame::plot().scatter: hue feature '<name>' must
be note-like or time-like"`. If you want to color by a numeric value, bucket or cast it to
text first (e.g. with `bucketize()` or `note()`-family conversions).
```

- `x_feature`/`y_feature` are required, non-optional arguments — there is no row-label
  fallback the way `line()`/`bar()`/etc. have for a single axis.
- `hue_feature` resolves through `options.default_hue_feature` the same way `x_feature`
  resolves through `default_x_feature` elsewhere, but a resolved hue feature must be
  Note-, Timeline-, or TimeIndex-kind or the call throws — see the important callout above.
- Hue groups are ordered by first appearance in the data, not sorted.
- `fit_line = true` fits and draws a line of best fit directly on top of the point cloud —
  one per hue group when `hue_feature` is set, each color-matched to its own group. For
  fit shapes beyond a polynomial least-squares fit (robust regression, LOWESS, a
  bootstrap confidence interval), see the note above and Example 9 for `PlussPl`'s
  `flash::regplot`/`flash::lmplot` instead.
- Returns a `pluss::pl::Studio` — see [`line()`](line.md)'s important callout for how to
  view or save the result.

## Parameters

**x_feature** (`std::string_view`, required)

The feature for the horizontal axis. Always numeric-plotted (see `require_plot_size`
validation) — not resolved from `default_x_feature` the way other chart methods'
optional `x_feature` is.

**y_feature** (`std::string_view`, required)

The feature for the vertical axis.

**hue_feature** (`std::optional<std::string_view>`, default `std::nullopt`)

Optional categorical feature to split points into separate colored/labeled groups. See
the important callout above for its resolution and type requirements.

**options** (`ScatterPlotOptions`)

### `ScatterPlotOptions` fields

| Field | Type | Default |
|---|---|---|
| `alpha` | `double` | `0.92` |
| `line_width` | `double` | `1.1` |
| `y_limit_method` | `std::optional<pluss::pl::LimitMethod>` | `pluss::pl::LimitMethod::Padded` |
| `x_limit_method` | `std::optional<pluss::pl::LimitMethod>` | `pluss::pl::LimitMethod::Padded` |
| `fit_line` | `bool` | `false` |
| `fit_order` | `std::int64_t` | `1` |
| `fit_ci` | `bool` | `false` |
| `fit_confidence_level` | `double` | `0.95` |

`x_limit_method` and `y_limit_method` choose how each axis fits the data, as on
[`LinePlotOptions`](line.md): `Padded` keeps the markers off the axes, `Tight` ends at the data.

`line_width` here affects marker outline stroke width rather than a connecting line,
since scatter points aren't connected. `fit_line = true` overlays a line of best fit
on top of the point cloud (or, with `hue_feature`, one color-matched fit line per hue
group) — see the important callout below and Examples 6–8. `fit_order` sets the
polynomial degree of that fit (`1` for a straight line, the default; higher values fit
a curve). `fit_ci = true` additionally draws a shaded confidence band around the fit,
sized by `fit_confidence_level`. All four `fit_*` fields are ignored when `fit_line`
is `false`.

## Returns

`pluss::pl::Studio`
    A figure with one pane: a single point trace with no hue, or one point trace per
    distinct hue value (each its own color, with a legend) when `hue_feature` resolves to
    something.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Plain scatter, no hue.

<!-- example: table/reference/dataframe_plot/scatter_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto students = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}))},
      {"cohort",  Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}))},
  });

  auto chart = students.plot().scatter("midterm", "final");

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

With a categorical hue feature: points split into one trace per distinct cohort value, each its own color.

<!-- example: table/reference/dataframe_plot/scatter_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto students = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}))},
      {"cohort",  Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}))},
  });
  auto chart = students.plot().scatter("midterm", "final", "cohort");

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

A shared `default_hue_feature`, set once on the accessor and reused across calls, mirroring [`line()`](line.md)'s `default_x_feature` pattern.

<!-- example: table/reference/dataframe_plot/scatter_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto students = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}))},
      {"cohort",  Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}))},
  });
  DataFramePlotOptions options;
  options.default_hue_feature = "cohort";

  auto plot = students.plot(options);
  auto chart1 = plot.scatter("midterm", "final");                 // hue defaults to "cohort"
  auto chart2 = plot.scatter("midterm", "final", std::nullopt);   // std::nullopt explicitly suppresses hue
  std::cout << "panes: " << chart2.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 4

The type-requirement throw: a purely numeric hue feature is rejected.

<!-- example: table/reference/dataframe_plot/scatter_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto students = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}))},
      {"cohort",  Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}))},
  });
  try {
    auto bad = students.plot().scatter("midterm", "final", "final");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
DataFrame::plot().scatter: hue feature 'final' must be note-like or time-like
```
<!-- /example -->

### Example 5

An explicit `ScatterPlotOptions`.

<!-- example: table/reference/dataframe_plot/scatter_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto students = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}))},
      {"cohort",  Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}))},
  });
  ScatterPlotOptions scatter_options;
  scatter_options.alpha = 0.6;
  scatter_options.line_width = 1.5;

  auto chart = students.plot().scatter("midterm", "final", "cohort", scatter_options);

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

`fit_line = true`, no hue: a single line of best fit through every point.

<!-- example: table/reference/dataframe_plot/scatter_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto students = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}))},
      {"cohort",  Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}))},
  });
  ScatterPlotOptions fit_options;
  fit_options.fit_line = true;

  auto chart = students.plot().scatter("midterm", "final", std::nullopt, fit_options);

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

`fit_line = true` together with `hue_feature`: one fit line per hue group, each color-matched to its own group's points.

<!-- example: table/reference/dataframe_plot/scatter_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto students = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}))},
      {"cohort",  Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}))},
  });
  ScatterPlotOptions fit_options;
  fit_options.fit_line = true;

  auto chart = students.plot().scatter("midterm", "final", "cohort", fit_options);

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

`fit_ci = true`: a shaded confidence band around the fit.

<!-- example: table/reference/dataframe_plot/scatter_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto students = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}))},
      {"cohort",  Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}))},
  });
  ScatterPlotOptions fit_options;
  fit_options.fit_line = true;
  fit_options.fit_ci = true;

  auto chart = students.plot().scatter("midterm", "final", std::nullopt, fit_options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 9

Reaching past `fit_line` for `PlussPl`'s `flash::regplot` directly, when a fit shape `ScatterPlotOptions` doesn't expose is needed.

<!-- example: table/reference/dataframe_plot/scatter_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto students = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}))},
      {"cohort",  Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}))},
  });

  pluss::Series midterm_series = students.features("midterm").value();
  pluss::Series final_series = students.features("final").value();

  auto fig = pluss::pl::studio("scores_fit");
  auto& pane = fig.pane2();
  pane.x_label("midterm").y_label("final");
  pluss::pl::flash::regplot(pane, midterm_series, final_series);

  std::cout << "traces: " << pane.trace_count() << "\n";
  return 0;
}
```

Output

```text
traces: 2
```
<!-- /example -->

### Example 10

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_plot/scatter_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto students = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}))},
      {"cohort",  Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot().scatter("midterm", "final");
  } catch (const pluss::Error& e) {
    std::cout << "scatter: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scatter: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 11

The axis fits of `scatter`: the defaults, then `x_limit_method` and `y_limit_method` set to each value.

<!-- example: table/reference/dataframe_plot/scatter_11.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <string>

namespace {
std::string name_of(pluss::pl::LimitMethod method) {
  switch (method) {
    case pluss::pl::LimitMethod::Tight: return "Tight";
    case pluss::pl::LimitMethod::Padded: return "Padded";
    case pluss::pl::LimitMethod::TickAligned: return "TickAligned";
  }
  return "?";
}
}  // namespace

int main() {
  using namespace pluss::table;
  using pluss::pl::LimitMethod;

  auto readings = DataFrame({
      {"hour",  Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"level", Shelf(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0}))},
  });

  const auto plain = readings.plot().scatter("hour", "level");
  std::cout << "default: x " << name_of(plain.panes().front().x_axis().limit_method)
            << ", y " << name_of(plain.panes().front().y_axis().limit_method) << "\n";

  for (const auto method : {LimitMethod::Tight, LimitMethod::TickAligned, LimitMethod::Padded}) {
    ScatterPlotOptions options;
    options.x_limit_method = method;
    options.y_limit_method = method;
    const auto chart = readings.plot().scatter("hour", "level", std::nullopt, options);
    std::cout << name_of(method) << ": x " << name_of(chart.panes().front().x_axis().limit_method)
              << ", y " << name_of(chart.panes().front().y_axis().limit_method) << "\n";
  }
  return 0;
}
```

Output

```text
default: x Padded, y Padded
Tight: x Tight, y Tight
TickAligned: x TickAligned, y TickAligned
Padded: x Padded, y Padded
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::line`](line.md): the canonical explanation of this accessor's
  shared mechanics.
- [`DataFramePlotAccessor::scatter_matrix`](scatter_matrix.md): every pairwise combination
  of several numeric features at once, instead of one chosen x/y pair — its
  `ScatterMatrixPlotOptions::pair.kind = pluss::pl::flash::PairPlotKind::Reg` uses the same
  `flash::regplot` machinery this method's own `fit_line` option is built on, to overlay
  fitted lines on every off-diagonal cell at once.
- [`DataFramePlotAccessor::bar`](bar.md): a single numeric feature against a shared axis,
  drawn as bars rather than points.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="radviz.html">
    <span class="label">Previous</span>
    <span class="title">radviz</span>
  </a>
  <a class="next-link" href="scatter_matrix.html">
    <span class="label">Next</span>
    <span class="title">scatter_matrix</span>
  </a>
</div>

