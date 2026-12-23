<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 62cfa1bb62d4 -->

# ShelfPlotAccessor::step

[Back to ShelfPlotAccessor API Reference](../../shelf_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio ShelfPlotAccessor::step() const
pluss::pl::Studio ShelfPlotAccessor::step(const Shelf& x) const
pluss::pl::Studio ShelfPlotAccessor::step(const StepPlotOptions& options) const
pluss::pl::Studio ShelfPlotAccessor::step(const Shelf& x, const StepPlotOptions& options) const
```

## What It Does

Identical in shape to [`line()`](line.md) — the bound shelf's values drawn against an
optional companion `x` shelf, wrapped into the same one- or two-column `DataFrame` and
delegated to [`DataFramePlotAccessor::step`](../../api/dataframe-plot/step.md) — but each
trace is drawn as a step function (horizontal-then-vertical jumps between points) instead
of straight line segments. See [`line()`](line.md) for the full naming and row-label
inheritance rules shared by every method on this accessor.

- Shares every mechanic described on [`line()`](line.md)'s page except the step-vs-line
  trace shape.
- A companion `x` shelf must match the bound shelf's size, or the call throws.
- Returns a `pluss::pl::Studio` — see [`line()`](line.md) for how to view or save the
  result.

## Parameters

**x** (`const Shelf&`, optional)

Same as [`line()`](line.md)'s `x` — a companion shelf used as the x-axis, must match
the bound shelf's size or the call throws `"Shelf::plot: shelf size mismatch"`.
Omitted falls back to the wrapped frame's own row labels.

**options** (`StepPlotOptions`)

The identical options documented on
[`DataFramePlotAccessor::step`](../../api/dataframe-plot/step.md) (`alpha`,
`line_width`, `align`). `align` is inert here — a mismatched-size `x` throws
unconditionally before it could ever apply, same as [`line()`](line.md).

## Returns

`pluss::pl::Studio`
    A figure with one pane containing a single step trace of the bound shelf's values.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

No companion shelf: falls back to a plain case index.

<!-- example: table/reference/shelf_plot/step_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto price = Shelf(pluss::make_series({9.99, 19.99, 39.99, 79.99}));
  price = price.name("price");

  auto chart = price.plot().step();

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

An explicit companion shelf as the x-axis.

<!-- example: table/reference/shelf_plot/step_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto price = Shelf(pluss::make_series({9.99, 19.99, 39.99, 79.99}));
  auto tier = Shelf(pluss::make_note({"Bronze", "Silver", "Gold", "Platinum"}));
  tier = tier.name("tier");

  auto chart = price.plot().step(tier);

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

An explicit `StepPlotOptions`.

<!-- example: table/reference/shelf_plot/step_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto price = Shelf(pluss::make_series({9.99, 19.99, 39.99, 79.99}));
  auto tier = Shelf(pluss::make_note({"Bronze", "Silver", "Gold", "Platinum"}));
  StepPlotOptions options;
  options.alpha = 0.8;
  options.line_width = 2.0;

  auto chart = price.plot().step(tier, options);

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

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_plot/step_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto price = Shelf(pluss::make_series({9.99, 19.99, 39.99, 79.99}));
  price = price.name("price");
  Shelf bad;
  try {
    auto chart = bad.plot().step();
  } catch (const pluss::Error& e) {
    std::cout << "step: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
step: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ShelfPlotAccessor::line`](line.md): the straight-line-segment counterpart, and the
  canonical explanation of this accessor's naming and row-label mechanics.
- [`DataFramePlotAccessor::step`](../../api/dataframe-plot/step.md): the method this
  delegates to.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="scatter.html">
    <span class="label">Previous</span>
    <span class="title">scatter</span>
  </a>
  <a class="next-link" href="violin.html">
    <span class="label">Next</span>
    <span class="title">violin</span>
  </a>
</div>

