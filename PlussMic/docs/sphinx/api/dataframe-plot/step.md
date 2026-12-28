<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fa6ef339ae7e -->

# DataFramePlotAccessor::step

[Back to DataFramePlotAccessor API Reference](../../dataframe_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio DataFramePlotAccessor::step() const

pluss::pl::Studio DataFramePlotAccessor::step(const StepPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::step(std::string_view x_feature, const StepPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::step(pluss::RangeView<std::string_view> y_features, const StepPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::step(std::initializer_list<std::string_view> y_features, const StepPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::step(std::string_view y_feature) const

pluss::pl::Studio DataFramePlotAccessor::step(std::string_view x_feature, std::string_view y_feature) const

pluss::pl::Studio DataFramePlotAccessor::step(std::string_view x_feature, std::string_view y_feature, const StepPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::step(pluss::RangeView<std::string_view> y_features) const

pluss::pl::Studio DataFramePlotAccessor::step(std::initializer_list<std::string_view> y_features) const

pluss::pl::Studio DataFramePlotAccessor::step(std::string_view x_feature, pluss::RangeView<std::string_view> y_features) const

pluss::pl::Studio DataFramePlotAccessor::step(std::string_view x_feature, std::initializer_list<std::string_view> y_features) const

pluss::pl::Studio DataFramePlotAccessor::step(std::string_view x_feature, pluss::RangeView<std::string_view> y_features, const StepPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::step(std::string_view x_feature, std::initializer_list<std::string_view> y_features, const StepPlotOptions& options) const
```

## What It Does

Identical in shape to [`line()`](line.md) — one trace per y-feature over a shared x-axis,
same three overload families (single feature, `RangeView`, `initializer_list`), same
x-axis-resolution rules (explicit argument, then `options.default_x_feature`, then the
frame's own row labels titled `"case"`) — but each trace is drawn as a **step function**
(horizontal-then-vertical jumps between points) instead of straight line segments between
consecutive points. This is the natural chart for a value that stays constant between
discrete changes (a price that only updates at known events, a rate that steps between
tiers) rather than one that continuously interpolates.

See [`line()`](line.md) for the full explanation of the shared mechanics (the
`Studio`-return / no-`cout` behavior, and the three-step x-axis resolution) — this page
only covers what's specific to `step()`.

- Shares every mechanic described on [`line()`](line.md)'s page except the step-vs-line
  trace shape and the smaller `StepPlotOptions` (no `y_limit_method`).
- At least one y-feature is required.
- Returns a `pluss::pl::Studio` — nothing is printed; see [`line()`](line.md)'s important
  callout for how to view or save the result.

## Parameters

**y_feature** / **y_features** (`std::string_view` / `pluss::RangeView<std::string_view>` /
`std::initializer_list<std::string_view>`)

Same as [`line()`](line.md): one or more numeric features, each drawn as its own step
trace. At least one is required — an empty list throws `"DataFrame::plot().step: at
least one y feature is required"`.

**x_feature** (`std::string_view`)

Same three-step resolution as [`line()`](line.md).

**options** (`StepPlotOptions`)

### `StepPlotOptions` fields

| Field | Type | Default |
|---|---|---|
| `alpha` | `double` | `1.0` |
| `line_width` | `double` | `1.5` |
| `y_limit_method` | `std::optional<pluss::pl::LimitMethod>` | `pluss::pl::LimitMethod::Padded` |
| `x_limit_method` | `std::optional<pluss::pl::LimitMethod>` | `pluss::pl::LimitMethod::Padded` |
| `align` | `XYAlignOptions` | default constructed |

`y_limit_method` and `x_limit_method` choose how each axis fits the data, exactly as on
[`LinePlotOptions`](line.md): `Padded` leaves a small margin, `Tight` ends at the data, and
`TickAligned` rounds out to the tick boundaries. `align` is present but inert here — see
[`line()`](line.md)'s note on the field.

## Returns

`pluss::pl::Studio`
    A figure with one pane containing one step trace per requested y-feature.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A single feature, explicit x-axis.

<!-- example: table/reference/dataframe_plot/step_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto rates = DataFrame({
      {"tier",   Shelf(pluss::make_note({"Bronze", "Silver", "Gold", "Platinum"}))},
      {"price",  Shelf(pluss::make_series({9.99, 19.99, 39.99, 79.99}))},
      {"limit",  Shelf(pluss::make_series({5.0, 25.0, 100.0, 500.0}))},
  });

  auto chart = rates.plot().step("tier", "price");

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

Multiple y-features via `initializer_list`, sharing one x-axis.

<!-- example: table/reference/dataframe_plot/step_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto rates = DataFrame({
      {"tier",   Shelf(pluss::make_note({"Bronze", "Silver", "Gold", "Platinum"}))},
      {"price",  Shelf(pluss::make_series({9.99, 19.99, 39.99, 79.99}))},
      {"limit",  Shelf(pluss::make_series({5.0, 25.0, 100.0, 500.0}))},
  });
  auto chart = rates.plot().step("tier", {"price", "limit"});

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

<!-- example: table/reference/dataframe_plot/step_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto rates = DataFrame({
      {"tier",   Shelf(pluss::make_note({"Bronze", "Silver", "Gold", "Platinum"}))},
      {"price",  Shelf(pluss::make_series({9.99, 19.99, 39.99, 79.99}))},
      {"limit",  Shelf(pluss::make_series({5.0, 25.0, 100.0, 500.0}))},
  });
  std::vector<std::string_view> y_names{"price", "limit"};
  auto chart = rates.plot().step("tier", y_names);
  chart.save_pdf("tiers.pdf");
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

No `x_feature`: falls back to the frame's row labels, exactly as [`line()`](line.md)'s Example 3 demonstrates.

<!-- example: table/reference/dataframe_plot/step_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto rates = DataFrame({
      {"tier",   Shelf(pluss::make_note({"Bronze", "Silver", "Gold", "Platinum"}))},
      {"price",  Shelf(pluss::make_series({9.99, 19.99, 39.99, 79.99}))},
      {"limit",  Shelf(pluss::make_series({5.0, 25.0, 100.0, 500.0}))},
  });
  auto chart = rates.plot().step("price");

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

An explicit `StepPlotOptions`.

<!-- example: table/reference/dataframe_plot/step_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto rates = DataFrame({
      {"tier",   Shelf(pluss::make_note({"Bronze", "Silver", "Gold", "Platinum"}))},
      {"price",  Shelf(pluss::make_series({9.99, 19.99, 39.99, 79.99}))},
      {"limit",  Shelf(pluss::make_series({5.0, 25.0, 100.0, 500.0}))},
  });
  StepPlotOptions step_options;
  step_options.alpha = 0.8;
  step_options.line_width = 2.0;

  auto chart = rates.plot().step("tier", "price", step_options);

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

<!-- example: table/reference/dataframe_plot/step_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  StepPlotOptions step_options;
  step_options.alpha = 0.8;
  step_options.line_width = 2.0;
  auto rates = DataFrame({
      {"tier",   Shelf(pluss::make_note({"Bronze", "Silver", "Gold", "Platinum"}))},
      {"price",  Shelf(pluss::make_series({9.99, 19.99, 39.99, 79.99}))},
      {"limit",  Shelf(pluss::make_series({5.0, 25.0, 100.0, 500.0}))},
  });
  auto chart = rates.plot().step("tier", {"price", "limit"}, step_options);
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

<!-- example: table/reference/dataframe_plot/step_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto rates = DataFrame({
      {"tier",   Shelf(pluss::make_note({"Bronze", "Silver", "Gold", "Platinum"}))},
      {"price",  Shelf(pluss::make_series({9.99, 19.99, 39.99, 79.99}))},
      {"limit",  Shelf(pluss::make_series({5.0, 25.0, 100.0, 500.0}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot().step("tier", "price");
  } catch (const pluss::Error& e) {
    std::cout << "step: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
step: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 8

The axis fits of `step`: the defaults, then `x_limit_method` and `y_limit_method` set to each value.

<!-- example: table/reference/dataframe_plot/step_8.cpp -->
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
  const auto plain = readings.plot().step("hour", "level");
  std::cout << "default: x " << name_of(plain.panes().front().x_axis().limit_method)
            << ", y " << name_of(plain.panes().front().y_axis().limit_method) << "\n";

  for (const auto method : {LimitMethod::Tight, LimitMethod::TickAligned, LimitMethod::Padded}) {
    StepPlotOptions options;
    options.x_limit_method = method;
    options.y_limit_method = method;
    const auto chart = readings.plot().step("hour", "level", options);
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

- [`DataFramePlotAccessor::line`](line.md): the straight-line-segment counterpart, and the
  canonical explanation of this accessor's shared x-axis and `Studio`-return mechanics.
- [`DataFramePlotAccessor::area`](area.md): a filled variant of the same shape.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="scatter_matrix.html">
    <span class="label">Previous</span>
    <span class="title">scatter_matrix</span>
  </a>
  <a class="next-link" href="violin.html">
    <span class="label">Next</span>
    <span class="title">violin</span>
  </a>
</div>

