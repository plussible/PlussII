<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d24d49e8012a -->

# ShelfPlotAccessor::density

[Back to ShelfPlotAccessor API Reference](../../shelf_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio ShelfPlotAccessor::density(std::int64_t points = 128) const
pluss::pl::Studio ShelfPlotAccessor::density(const DensityPlotOptions& options) const
```

## What It Does

Draws a kernel-density estimate for the bound shelf's values — the single-series
specialization of
[`DataFramePlotAccessor::density`](../../api/dataframe-plot/density.md)'s single-feature
path. Always draws exactly one curve, since a `Shelf` is always one series; there is no
multi-feature overlay form here.

- Always draws exactly one curve — there is no multi-feature overlay form the way the 2D
  accessor's `density()` has.
- `points` is clamped to a minimum of `16` regardless of what's requested.
- Returns a `pluss::pl::Studio` — see [`line()`](line.md) for how to view or save the
  result.

## Parameters

**points** (`std::int64_t`, default `128`)

The number of evaluation points used to draw the curve. Internally clamped to a
minimum of `16`, same as the 2D accessor.

**options** (`DensityPlotOptions`)

The identical options documented on
[`DataFramePlotAccessor::density`](../../api/dataframe-plot/density.md)
(`points`, `alpha`, `line_width`).

## Returns

`pluss::pl::Studio`
    A figure with one pane containing a single kernel-density curve, x-axis labeled
    `"value"`, y-axis labeled `"density"`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Default point count.

<!-- example: table/reference/shelf_plot/density_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}));
  midterm = midterm.name("midterm");

  auto chart = midterm.plot().density();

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

An explicit point count.

<!-- example: table/reference/shelf_plot/density_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}));
  auto chart = midterm.plot().density(256);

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

An explicit `DensityPlotOptions`.

<!-- example: table/reference/shelf_plot/density_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}));
  DensityPlotOptions options;
  options.points = 200;
  options.alpha = 0.7;
  options.line_width = 2.0;

  auto chart = midterm.plot().density(options);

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

<!-- example: table/reference/shelf_plot/density_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}));
  midterm = midterm.name("midterm");
  Shelf bad;
  try {
    auto chart = bad.plot().density();
  } catch (const pluss::Error& e) {
    std::cout << "density: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
density: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::density`](../../api/dataframe-plot/density.md): the method this
  delegates to.
- [`ShelfPlotAccessor::hist`](hist.md): binned frequency counts instead of a smoothed
  curve.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="brief.html">
    <span class="label">Previous</span>
    <span class="title">brief</span>
  </a>
  <a class="next-link" href="hist.html">
    <span class="label">Next</span>
    <span class="title">hist</span>
  </a>
</div>

