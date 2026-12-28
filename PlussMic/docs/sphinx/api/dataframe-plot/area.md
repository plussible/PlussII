<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 720558d420e5 -->

# DataFramePlotAccessor::area

[Back to DataFramePlotAccessor API Reference](../../dataframe_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio DataFramePlotAccessor::area() const

pluss::pl::Studio DataFramePlotAccessor::area(const AreaPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::area(std::string_view x_feature, const AreaPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::area(pluss::RangeView<std::string_view> y_features, const AreaPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::area(std::initializer_list<std::string_view> y_features, const AreaPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::area(std::string_view y_feature) const

pluss::pl::Studio DataFramePlotAccessor::area(std::string_view x_feature, std::string_view y_feature) const

pluss::pl::Studio DataFramePlotAccessor::area(std::string_view x_feature, std::string_view y_feature, const AreaPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::area(pluss::RangeView<std::string_view> y_features) const

pluss::pl::Studio DataFramePlotAccessor::area(std::initializer_list<std::string_view> y_features) const

pluss::pl::Studio DataFramePlotAccessor::area(std::string_view x_feature, pluss::RangeView<std::string_view> y_features) const

pluss::pl::Studio DataFramePlotAccessor::area(std::string_view x_feature, std::initializer_list<std::string_view> y_features) const

pluss::pl::Studio DataFramePlotAccessor::area(std::string_view x_feature, pluss::RangeView<std::string_view> y_features, const AreaPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::area(std::string_view x_feature, std::initializer_list<std::string_view> y_features, const AreaPlotOptions& options) const
```

## What It Does

Same shape as [`line()`](line.md) — one trace per y-feature over a shared x-axis, same
three overload families, same x-axis-resolution rules — but each trace is filled down to
the baseline instead of drawn as a bare line, and multiple y-features are drawn as
**independently overlapping** filled regions on the same axes (not stacked; for a stacked
composition view, see [`area_stacked()`](area_stacked.md)).

See [`line()`](line.md) for the full explanation of the shared mechanics — this page only
covers what's specific to `area()`.

- Shares every mechanic described on [`line()`](line.md)'s page except the filled trace
  shape and the `AreaPlotOptions`'s lower default `alpha`.
- Multiple y-features overlap rather than stack — see [`area_stacked()`](area_stacked.md)
  for the composition (accumulating) variant.
- At least one y-feature is required.
- Returns a `pluss::pl::Studio` — see [`line()`](line.md)'s important callout for how to
  view or save the result.

## Parameters

**y_feature** / **y_features**

Same as [`line()`](line.md): one or more numeric features, each drawn as its own filled
area trace, overlapping rather than stacked. At least one is required — an empty list
throws `"DataFrame::plot().area: at least one y feature is required"`.

**x_feature** (`std::string_view`)

Same three-step resolution as [`line()`](line.md).

**options** (`AreaPlotOptions`)

### `AreaPlotOptions` fields

| Field | Type | Default |
|---|---|---|
| `alpha` | `double` | `0.88` |
| `line_width` | `double` | `1.3` |
| `y_limit_method` | `std::optional<pluss::pl::LimitMethod>` | empty (the default fit) |
| `x_limit_method` | `std::optional<pluss::pl::LimitMethod>` | `pluss::pl::LimitMethod::Padded` |
| `align` | `XYAlignOptions` | default constructed |

`alpha` defaults noticeably lower than [`line()`](line.md)'s `1.0` — filled regions
default to slightly translucent so overlapping areas from multiple y-features stay
visually distinguishable instead of one fully opaque area hiding another.
`x_limit_method` and `y_limit_method` choose how each axis fits the data, as on
[`LinePlotOptions`](line.md); the y fit is left empty so the filled region keeps its baseline. `align` is
present but inert here — see [`line()`](line.md)'s note on the field.

## Returns

`pluss::pl::Studio`
    A figure with one pane containing one filled area trace per requested y-feature.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A single feature, explicit x-axis.

<!-- example: table/reference/dataframe_plot/area_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"cost",   Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0}))},
  });

  auto chart = sales.plot().area("month", "amount");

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

Two y-features drawn as overlapping (not stacked) filled areas — where they overlap, the default `alpha = 0.88` keeps both visible rather than one fully occluding the other.

<!-- example: table/reference/dataframe_plot/area_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"cost",   Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0}))},
  });
  auto chart = sales.plot().area("month", {"amount", "cost"});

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

The same multi-feature call via a reusable `RangeView`.

<!-- example: table/reference/dataframe_plot/area_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"cost",   Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0}))},
  });
  std::vector<std::string_view> y_names{"amount", "cost"};
  auto chart = sales.plot().area("month", y_names);
  chart.save_pdf("sales_area.pdf");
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

No `x_feature`: falls back to the frame's own row labels, titled `"case"` — see [`line()`](line.md)'s Example 3 for the full explanation.

<!-- example: table/reference/dataframe_plot/area_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"cost",   Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0}))},
  });
  auto chart = sales.plot().area("amount");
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

An explicit `AreaPlotOptions`, raising opacity toward fully opaque and thickening the outline.

<!-- example: table/reference/dataframe_plot/area_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"cost",   Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0}))},
  });
  AreaPlotOptions area_options;
  area_options.alpha = 1.0;
  area_options.line_width = 2.0;

  auto chart = sales.plot().area("month", "amount", area_options);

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

Multiple y-features with an explicit options object.

<!-- example: table/reference/dataframe_plot/area_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  AreaPlotOptions area_options;
  area_options.alpha = 1.0;
  area_options.line_width = 2.0;
  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"cost",   Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0}))},
  });
  auto chart = sales.plot().area("month", {"amount", "cost"}, area_options);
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

<!-- example: table/reference/dataframe_plot/area_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"cost",   Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot().area("month", "amount");
  } catch (const pluss::Error& e) {
    std::cout << "area: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
area: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 8

The axis fits of `area`: the defaults, then `x_limit_method` and `y_limit_method` set to each value.

<!-- example: table/reference/dataframe_plot/area_8.cpp -->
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

  // Nothing set: each axis uses the default fit of this chart.
  const auto plain = readings.plot().area("hour", "level");
  std::cout << "default: x " << name_of(plain.panes().front().x_axis().limit_method)
            << ", y " << name_of(plain.panes().front().y_axis().limit_method) << "\n";

  for (const auto method : {LimitMethod::Tight, LimitMethod::TickAligned, LimitMethod::Padded}) {
    AreaPlotOptions options;
    options.x_limit_method = method;
    options.y_limit_method = method;
    const auto chart = readings.plot().area("hour", "level", options);
    std::cout << name_of(method) << ": x " << name_of(chart.panes().front().x_axis().limit_method)
              << ", y " << name_of(chart.panes().front().y_axis().limit_method) << "\n";
  }
  return 0;
}
```

Output

```text
default: x Padded, y TickAligned
Tight: x Tight, y Tight
TickAligned: x TickAligned, y TickAligned
Padded: x Padded, y Padded
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::area_stacked`](area_stacked.md): the accumulating,
  composition-focused sibling of this method.
- [`DataFramePlotAccessor::line`](line.md): the unfilled counterpart, and the canonical
  explanation of this accessor's shared mechanics.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="andrews_curves.html">
    <span class="label">Previous</span>
    <span class="title">andrews_curves</span>
  </a>
  <a class="next-link" href="area_stacked.html">
    <span class="label">Next</span>
    <span class="title">area_stacked</span>
  </a>
</div>

