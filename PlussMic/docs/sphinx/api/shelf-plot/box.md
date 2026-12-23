<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1d4c43c2e648 -->

# ShelfPlotAccessor::box

[Back to ShelfPlotAccessor API Reference](../../shelf_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio ShelfPlotAccessor::box(const BoxPlotOptions& options = {}) const
```

## What It Does

Draws a single box-and-whisker distribution summary for the bound shelf's values — the
single-series specialization of
[`DataFramePlotAccessor::box`](../../api/dataframe-plot/box.md). Unlike the 2D accessor's
`box()`, which can summarize several features side by side in one pane, this overload
always draws exactly one box, since a `Shelf` is always exactly one series; there is no
`features` parameter and no "infer every numeric feature" rule to speak of here.

- Always draws exactly one box — there is no multi-feature form the way the 2D accessor's
  `box()` has.
- Non-finite values are dropped before the box statistics are computed, same as
  [`DataFramePlotAccessor::box`](../../api/dataframe-plot/box.md).
- Returns a `pluss::pl::Studio` — see [`line()`](line.md) for how to view or save the
  result.

## Parameters

**options** (`BoxPlotOptions`)

The identical options documented on
[`DataFramePlotAccessor::box`](../../api/dataframe-plot/box.md) (`alpha`,
`line_width`).

## Returns

`pluss::pl::Studio`
    A figure with one pane containing a single box, x-axis tick labeled with the bound
    shelf's `name()` (or the fallback `"value"`).

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Default options.

<!-- example: table/reference/shelf_plot/box_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}));
  midterm = midterm.name("midterm");

  auto chart = midterm.plot().box();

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

An explicit `BoxPlotOptions`.

<!-- example: table/reference/shelf_plot/box_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}));
  BoxPlotOptions options;
  options.alpha = 0.8;
  options.line_width = 1.6;

  auto chart = midterm.plot().box(options);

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

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_plot/box_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}));
  midterm = midterm.name("midterm");
  Shelf bad;
  try {
    auto chart = bad.plot().box();
  } catch (const pluss::Error& e) {
    std::cout << "box: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
box: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::box`](../../api/dataframe-plot/box.md): the multi-feature
  method this delegates to (with a single feature bound in).
- [`ShelfPlotAccessor::violin`](violin.md): full distribution shape instead of just
  quartiles and whiskers, including a value-vs-group overload this method doesn't have.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bootstrap.html">
    <span class="label">Previous</span>
    <span class="title">bootstrap</span>
  </a>
  <a class="next-link" href="brief.html">
    <span class="label">Next</span>
    <span class="title">brief</span>
  </a>
</div>

