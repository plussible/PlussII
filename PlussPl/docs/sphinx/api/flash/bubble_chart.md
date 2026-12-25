<!-- pluss-hand-authored -->

# flash::bubble_chart

[Back to flash API Reference](../../flash_api_reference)

## Signature

```cpp
template <class X, class Y, class Size>
Trace& flash::bubble_chart(Pane& pane, X&& x, Y&& y, Size&& size,
                            pluss::RangeView<std::string_view> labels, double largest = 0.08)

template <class X, class Y, class Size>
Trace& flash::bubble_chart(Pane& pane, X&& x, Y&& y, Size&& size,
                            std::initializer_list<std::string_view> labels, double largest = 0.08)

template <class X, class Y, class Size>
Trace& flash::bubble_chart(Pane& pane, X&& x, Y&& y, Size&& size, double largest = 0.08)
```

## What It Does

Draws a bubble chart: a point at (`x[i]`, `y[i]`) for each row, drawn as a disc whose area follows `size[i]`. It is [`Pane::cloud`](../pane/cloud.md) with sizes, followed by [`Trace::bubbles`](../trace/bubbles.md), and, when names are given, by [`Trace::point_labels`](../trace/point_labels.md). The chart keeps its proportions whatever the units of `size`, because the largest disc has a radius of `largest` times the smaller side of the plot area.

| Call | Draws |
|---|---|
| `bubble_chart(pane, x, y, size, labels, largest)` with a `RangeView` | One disc for each point, with its name beside it; the names come from a range. |
| `bubble_chart(pane, x, y, size, {"a", "b"}, largest)` | The same, with the names written in place. |
| `bubble_chart(pane, x, y, size, largest)` | One disc for each point, without names. |

## Parameters

**pane** (`Pane&`)

The pane to draw in. It must be flat.

**x**, **y** (series-convertible)

The position of each bubble.

**size** (series-convertible)

The size of each bubble; its area follows this value.

**labels** (`pluss::RangeView<std::string_view>` or `std::initializer_list<std::string_view>`, optional)

One name for each point, in the order of the points. Omit it for a chart without names.

**largest** (`double`, default 0.08)

The radius of the largest bubble as a share of the smaller side of the plot area, above 0 and at most 0.5.

## Returns

`Trace&`
    The new cloud trace. `bubble_share()` and `point_labels()` on it read back what was set.

## Errors

Throws `pluss::Error` when the number of names differs from the number of points ("point_labels: give one name for each point"), or when `largest` is outside 0 to 0.5 ("bubbles: the largest radius must be a share of the plot from 0 to 0.5").

## Practical Examples

Checklist: names in a braced list (Example 1), no names (Example 2), the largest radius (Example 3), names in a `RangeView` (Example 4), the two errors (Example 5).

### Example 1

Four products: sales on x, profit on y, the area of each bubble follows the quantity sold, and each carries its name.

```cpp
#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // Four products: sales on x, profit on y, the area of each bubble follows the quantity sold, and each carries its name.
  auto fig = studio("bubble_chart_named");
  auto& pane = fig.pane2("Products");
  flash::bubble_chart(pane, pluss::make_series(std::vector<double>{120, 340, 90, 410}),
                      pluss::make_series(std::vector<double>{12, 45, -8, 30}),
                      pluss::make_series(std::vector<double>{30, 80, 15, 120}), {"Tables", "Chairs", "Shelves", "Phones"});
  fig.save_svg("bubble_chart_1.svg");
}
```

![Four products: sales on x, profit on y, the area of each bubble follows the quantity sold, and each carries its name](img/bubble_chart_1.svg)

### Example 2

Without names: one bubble for each point.

```cpp
#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // Without names: one bubble for each point.
  auto fig = studio("bubble_chart_plain");
  auto& pane = fig.pane2("No names");
  flash::bubble_chart(pane, pluss::make_series(std::vector<double>{1, 2, 3, 4}), pluss::make_series(std::vector<double>{3, 1, 4, 2}),
                      pluss::make_series(std::vector<double>{5, 20, 45, 80}));
  fig.save_svg("bubble_chart_2.svg");
}
```

![Without names: one bubble for each point](img/bubble_chart_2.svg)

### Example 3

The last argument is the radius of the largest bubble as a share of the plot: 0.04 and 0.15 side by side.

```cpp
#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // The last argument is the radius of the largest bubble as a share of the plot: 0.04 and 0.15 side by side.
  auto fig = studio("bubble_chart_largest");
  const auto x = pluss::make_series(std::vector<double>{1, 2, 3, 4});
  const auto y = pluss::make_series(std::vector<double>{3, 1, 4, 2});
  const auto size = pluss::make_series(std::vector<double>{5, 20, 45, 80});
  flash::bubble_chart(fig.pane2("largest 0.04"), x, y, size, 0.04);
  flash::bubble_chart(fig.pane2("largest 0.15"), x, y, size, 0.15);
  fig.save_svg("bubble_chart_3.svg");
}
```

![The last argument is the radius of the largest bubble as a share of the plot: 0](img/bubble_chart_3.svg)

### Example 4

Names from a list built at run time, with a largest radius of 0.1.

```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <string_view>
#include <vector>

int main() {
  using namespace pluss::pl;
  // Names from a list built at run time, with a largest radius of 0.1.
  auto fig = studio("bubble_chart_range");
  auto& pane = fig.pane2("Names from a list");
  const std::vector<std::string_view> names{"east", "west", "north"};
  Trace& bubbles = flash::bubble_chart(pane, pluss::make_series(std::vector<double>{1, 2, 3}), pluss::make_series(std::vector<double>{2, 3, 1}),
                                       pluss::make_series(std::vector<double>{10, 40, 90}), pluss::RangeView<std::string_view>(names), 0.1);
  std::cout << "largest: " << bubbles.bubble_share() << ", names: " << bubbles.point_labels().size() << "\n";
  fig.save_svg("bubble_chart_4.svg");
}
```

![Names from a list built at run time, with a largest radius of 0](img/bubble_chart_4.svg)

Output

```text
largest: 0.1, names: 3
```

### Example 5

Two names for three points, and a largest radius above 0.5, are both refused.

```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // Two names for three points, and a largest radius above 0.5, are both refused.
  auto fig = studio("bubble_chart_errors");
  auto& pane = fig.pane2("Errors");
  const auto x = pluss::make_series(std::vector<double>{1, 2, 3});
  const auto y = pluss::make_series(std::vector<double>{2, 3, 1});
  const auto size = pluss::make_series(std::vector<double>{10, 40, 90});
  try {
    flash::bubble_chart(pane, x, y, size, {"a", "b"});
  } catch (const pluss::Error& e) { std::cout << e.message() << "\n"; }
  try {
    flash::bubble_chart(pane, x, y, size, 0.9);
  } catch (const pluss::Error& e) { std::cout << e.message() << "\n"; }
}
```


Output

```text
point_labels: give one name for each point
bubbles: the largest radius must be a share of the plot from 0 to 0.5
```

## See Also

- [`Pane::cloud`](../pane/cloud.md): the trace underneath.
- [`Trace::bubbles`](../trace/bubbles.md): the size rule this call applies.
- [`Trace::point_labels`](../trace/point_labels.md): the names.
