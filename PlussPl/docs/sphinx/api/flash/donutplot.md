<!-- pluss-hand-authored -->

# flash::donutplot

[Back to flash API Reference](../../flash_api_reference)

## Signature

```cpp
template <class Values>
Trace& flash::donutplot(Pane& pane, Values&& values,
                         pluss::RangeView<std::string_view> labels, double hole = 0.5)

template <class Values>
Trace& flash::donutplot(Pane& pane, Values&& values,
                         std::initializer_list<std::string_view> labels, double hole = 0.5)
```

## What It Does

Draws a donut: a pie with its centre left empty. It is [`flash::pieplot`](pieplot.md) followed by [`Trace::hole`](../trace/hole.md), one wedge per value, each proportional to its share of the total, with the label of the wedge beside it. Use it where a pie would do and the empty middle should hold a caption or give the slices a lighter look.

The two overloads differ only in how the labels are spelled: a `pluss::RangeView<std::string_view>` for names held in a vector, or a braced list for names written in place. A donut has no unlabelled overload.

## Parameters

**pane** (`Pane&`)

The pane to draw in. It must be flat.

**values** (series-convertible)

The size of each wedge. They need not sum to 1 or 100; each wedge takes its share of the sum.

**labels** (`pluss::RangeView<std::string_view>` or `std::initializer_list<std::string_view>`)

One name for each wedge, in the order of `values`.

**hole** (`double`, default 0.5)

The part of the radius left empty, from 0 up to but not including 1. A larger value makes a thinner ring; 0 gives a whole pie.

## Returns

`Trace&`
    The new pie trace; `hole()` on it reads back the value used.

## Errors

Throws `pluss::Error` when `hole` is below 0, 1 or more, or not a number: "hole: the share of the radius left empty must be at least 0 and below 1".

## Practical Examples

Checklist: the default hole with a braced list of names (Example 1), another hole and a hole of 0 (Example 2), the `RangeView` overload (Example 3), a hole that is refused (Example 4).

### Example 1

The default donut leaves the middle half of the radius empty.

```cpp
#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // The default donut leaves the middle half of the radius empty.
  auto fig = studio("donutplot_default");
  auto& pane = fig.pane2("Sales by region");
  flash::donutplot(pane, pluss::make_series(std::vector<double>{45, 30, 25}), {"North", "South", "East"});
  fig.save_svg("donutplot_1.svg");
}
```

![The default donut leaves the middle half of the radius empty](img/donutplot_1.svg)

### Example 2

A larger hole makes a thinner ring; a hole of 0 gives back a whole pie.

```cpp
#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // A larger hole makes a thinner ring; a hole of 0 gives back a whole pie.
  auto fig = studio("donutplot_hole");
  const auto values = pluss::make_series(std::vector<double>{4, 3, 2, 1});
  flash::donutplot(fig.pane2("hole 0.75"), values, {"a", "b", "c", "d"}, 0.75);
  flash::donutplot(fig.pane2("hole 0"), values, {"a", "b", "c", "d"}, 0.0);
  fig.save_svg("donutplot_2.svg");
}
```

![A larger hole makes a thinner ring; a hole of 0 gives back a whole pie](img/donutplot_2.svg)

### Example 3

The names can come from a list built at run time; the trace that comes back reports the hole.

```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <string_view>
#include <vector>

int main() {
  using namespace pluss::pl;
  // The names can come from a list built at run time; the trace that comes back reports the hole.
  auto fig = studio("donutplot_names");
  auto& pane = fig.pane2("Names from a list");
  const std::vector<std::string_view> names{"Tables", "Chairs", "Storage"};
  Trace& ring = flash::donutplot(pane, pluss::make_series(std::vector<double>{5, 3, 2}), pluss::RangeView<std::string_view>(names));
  std::cout << "hole: " << ring.hole() << "\n";
  fig.save_svg("donutplot_3.svg");
}
```

![The names can come from a list built at run time; the trace that comes back reports the hole](img/donutplot_3.svg)

Output

```text
hole: 0.5
```

### Example 4

A hole of 1 would leave nothing to draw and is refused.

```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // A hole of 1 would leave nothing to draw and is refused.
  auto fig = studio("donutplot_errors");
  auto& pane = fig.pane2("Errors");
  try {
    flash::donutplot(pane, pluss::make_series(std::vector<double>{1, 2}), {"a", "b"}, 1.0);
  } catch (const pluss::Error& e) { std::cout << e.message() << "\n"; }
}
```


Output

```text
hole: the share of the radius left empty must be at least 0 and below 1
```

## See Also

- [`flash::pieplot`](pieplot.md): the same chart with a whole pie.
- [`Trace::hole`](../trace/hole.md): the setting this call applies.
- [`Pane::wedge`](../pane/wedge.md): the pie trace underneath.
