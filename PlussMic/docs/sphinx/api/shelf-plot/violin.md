<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3447d9738d5c -->

# ShelfPlotAccessor::violin

[Back to ShelfPlotAccessor API Reference](../../shelf_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio ShelfPlotAccessor::violin(const ViolinPlotOptions& options = {}) const
pluss::pl::Studio ShelfPlotAccessor::violin(const Shelf& group) const
pluss::pl::Studio ShelfPlotAccessor::violin(const Shelf& group, const ViolinPlotOptions& options) const
```

## What It Does

Two modes, chosen by which overload is called:

- **Single-violin mode** (`violin(options)`): draws one violin for the bound shelf's own
  distribution — the single-series specialization of
  [`DataFramePlotAccessor::violin`](../../api/dataframe-plot/violin.md)'s feature-list
  mode, always with exactly one feature (there is no multi-feature form here, since a
  `Shelf` is always one series).
- **Value/group mode** (`violin(group[, options])`): splits the bound shelf's values into
  one violin per distinct value of a companion `group` shelf — the single-series
  specialization of the 2D accessor's `violin(value_feature, group_feature[, options])`
  overload.

```{important} group accepts a numeric Shelf too, unlike scatter()'s hue
Exactly like [`DataFramePlotAccessor::violin`](../../api/dataframe-plot/violin.md)'s
value/group mode, a numeric `group` shelf isn't rejected — its raw distinct values become
violin group positions directly, rather than being cast to text. See that page's important
callout for why this is rarely what's wanted unless the numeric column really is a
small-cardinality code.
```

- Single-violin mode always draws exactly one violin — there is no multi-feature form the
  way the 2D accessor's feature-list mode has.
- Value/group mode accepts a numeric `group` shelf, unlike
  [`ShelfPlotAccessor::scatter`](scatter.md)'s stricter `hue` — see the important callout
  above.
- Returns a `pluss::pl::Studio` — see [`line()`](line.md) for how to view or save the
  result.

## Parameters

**group** (`const Shelf&`, value/group mode)

The companion shelf defining violin groups — text-like or numeric, see the important
callout above. Must match the bound shelf's size, or the call throws
`"Shelf::plot: shelf size mismatch"`.

**options** (`ViolinPlotOptions`)

The identical options documented on
[`DataFramePlotAccessor::violin`](../../api/dataframe-plot/violin.md)
(`alpha`, `line_width`, `width`, `bw_adjust`, `cut`, `scale`, `inner`, `side`).

## Returns

`pluss::pl::Studio`
    A figure with one pane containing a single violin (single-violin mode) or one violin
    per distinct group value (value/group mode).

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Single-violin mode, default options.

<!-- example: table/reference/shelf_plot/violin_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0}));
  midterm = midterm.name("midterm");

  auto chart = midterm.plot().violin();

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

Value/group mode with a text-like group shelf.

<!-- example: table/reference/shelf_plot/violin_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto score = Shelf(pluss::make_series({71.0, 88.0, 79.0, 95.0, 60.0, 82.0}));
  score = score.name("score");

  auto section = Shelf(pluss::make_note({"A", "A", "A", "B", "B", "B"}));
  section = section.name("section");

  auto chart = score.plot().violin(section);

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

An explicit `ViolinPlotOptions`, including a half-sided violin.

<!-- example: table/reference/shelf_plot/violin_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto score = Shelf(pluss::make_series({71.0, 88.0, 79.0, 95.0, 60.0, 82.0}));
  auto section = Shelf(pluss::make_note({"A", "A", "A", "B", "B", "B"}));
  ViolinPlotOptions options;
  options.side = pluss::pl::ViolinSide::Right;
  options.bw_adjust = 0.8;

  auto chart = score.plot().violin(section, options);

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

<!-- example: table/reference/shelf_plot/violin_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0}));
  midterm = midterm.name("midterm");
  Shelf bad;
  try {
    auto chart = bad.plot().violin();
  } catch (const pluss::Error& e) {
    std::cout << "violin: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
violin: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::violin`](../../api/dataframe-plot/violin.md): the method both
  overloads delegate to.
- [`ShelfPlotAccessor::box`](box.md): quartiles-and-whiskers only, the simpler sibling,
  with no value/group mode of its own.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="step.html">
    <span class="label">Previous</span>
    <span class="title">step</span>
  </a>
</div>

