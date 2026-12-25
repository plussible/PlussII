<!-- pluss-hand-authored -->

# Trace::bubbles

[Back to Trace API Reference](../../trace_api_reference)

## Signature

```cpp
double Trace::bubble_share() const noexcept

Trace& Trace::bubbles(double largest)
```

## What It Does

Draws a cloud as bubbles. The area of each disc follows its size, and the largest disc has a radius of `largest` times the smaller side of the plot area. The picture therefore keeps its proportions whatever the units of the sizes: only the ratios of the sizes matter, so sizes of 1000, 2000 and 4000 give the same picture as 0.1, 0.2 and 0.4.

Without `bubbles`, the sizes of a [`cloud`](../pane/cloud.md) are absolute: a marker has a radius of `0.31 * sqrt(size)` points, so the picture changes with the units of the data. Use `bubbles` when the size is a quantity of its own, such as a quantity sold, and the plot should look the same whether it is in units or thousands. The setting applies to clouds that were added with a size series. `bubble_share()` reads the share back; it is 0 for a trace that has none, and 0 also turns the bubbles off again, which leaves the marker sizes as they were.

A name can be written beside each disc with [`point_labels`](point_labels.md).

## Parameters

**largest** (`double`, setter only)

The radius of the largest bubble as a share of the smaller side of the plot area, above 0 and at most 0.5. A larger share draws larger bubbles; 0 turns the bubbles off.

## Returns

`double` (getter)
    The share of the largest bubble, 0 when bubbles are off.

`Trace&` (setter)
    The same trace, for chaining.

## Errors

The setter throws `pluss::Error` when `largest` is below 0, above 0.5 or not a number. The message is "bubbles: the largest radius must be a share of the plot from 0 to 0.5".

## Practical Examples

Checklist: bubbles on a cloud (Example 1), a small and a large share (Example 2), sizes in different units (Example 3), reading the share and turning bubbles off (Example 4), the shares that are refused (Example 5).

### Example 1

A cloud with sizes drawn as bubbles: the area of each disc follows its size.

```cpp
#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // A cloud with sizes drawn as bubbles: the area of each disc follows its size.
  auto fig = studio("bubbles_basic");
  auto& pane = fig.pane2("Sales and profit");
  const auto x = pluss::make_series(std::vector<double>{1, 2, 3, 4, 5});
  const auto y = pluss::make_series(std::vector<double>{3, 5, 2, 6, 4});
  const auto size = pluss::make_series(std::vector<double>{10, 40, 90, 160, 250});
  pane.cloud(x, y, size).bubbles(0.1);
  fig.save_svg("bubbles_1.svg");
}
```

![A cloud with sizes drawn as bubbles: the area of each disc follows its size](img/bubbles_1.svg)

### Example 2

The same data with the largest bubble at 0.05 and at 0.2 of the smaller side of the plot area.

```cpp
#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // The same data with the largest bubble at 0.05 and at 0.2 of the smaller side of the plot area.
  auto fig = studio("bubbles_largest");
  const auto x = pluss::make_series(std::vector<double>{1, 2, 3, 4, 5});
  const auto y = pluss::make_series(std::vector<double>{3, 5, 2, 6, 4});
  const auto size = pluss::make_series(std::vector<double>{10, 40, 90, 160, 250});
  fig.pane2("bubbles(0.05)").cloud(x, y, size).bubbles(0.05);
  fig.pane2("bubbles(0.2)").cloud(x, y, size).bubbles(0.2);
  fig.save_svg("bubbles_2.svg");
}
```

![The same data with the largest bubble at 0](img/bubbles_2.svg)

### Example 3

Sizes in the thousands and sizes below 1 give the same picture: only their ratios matter.

```cpp
#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // Sizes in the thousands and sizes below 1 give the same picture: only their ratios matter.
  auto fig = studio("bubbles_units");
  const auto x = pluss::make_series(std::vector<double>{1, 2, 3});
  const auto y = pluss::make_series(std::vector<double>{2, 3, 1});
  fig.pane2("sizes 1000, 2000, 4000").cloud(x, y, pluss::make_series(std::vector<double>{1000, 2000, 4000})).bubbles(0.15);
  fig.pane2("sizes 0.1, 0.2, 0.4").cloud(x, y, pluss::make_series(std::vector<double>{0.1, 0.2, 0.4})).bubbles(0.15);
  fig.save_svg("bubbles_3.svg");
}
```

![Sizes in the thousands and sizes below 1 give the same picture: only their ratios matter](img/bubbles_3.svg)

### Example 4

The getter reads the share back; 0 turns bubbles off.

```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // The getter reads the share back; 0 turns bubbles off and leaves the marker sizes as they were.
  auto fig = studio("bubbles_readback");
  auto& pane = fig.pane2("Readback");
  Trace& cloud = pane.cloud(pluss::make_series(std::vector<double>{1, 2}), pluss::make_series(std::vector<double>{1, 2}),
                            pluss::make_series(std::vector<double>{3, 9}));
  std::cout << "default: " << cloud.bubble_share() << "\n";
  cloud.bubbles(0.1);
  std::cout << "after bubbles(0.1): " << cloud.bubble_share() << "\n";
  cloud.bubbles(0.0);
  std::cout << "after bubbles(0): " << cloud.bubble_share() << "\n";
}
```


Output

```text
default: 0
after bubbles(0.1): 0.1
after bubbles(0): 0
```

### Example 5

The largest radius is a share of the plot from 0 to 0.5; anything else is refused.

```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // The largest radius is a share of the plot from 0 to 0.5; anything else is refused.
  auto fig = studio("bubbles_errors");
  auto& pane = fig.pane2("Errors");
  Trace& cloud = pane.cloud(pluss::make_series(std::vector<double>{1, 2}), pluss::make_series(std::vector<double>{1, 2}),
                            pluss::make_series(std::vector<double>{3, 9}));
  for (const double largest : {0.6, -0.1}) {
    try {
      cloud.bubbles(largest);
    } catch (const pluss::Error& e) { std::cout << "bubbles(" << largest << "): " << e.message() << "\n"; }
  }
}
```


Output

```text
bubbles(0.6): bubbles: the largest radius must be a share of the plot from 0 to 0.5
bubbles(-0.1): bubbles: the largest radius must be a share of the plot from 0 to 0.5
```

## See Also

- [`Pane::cloud`](../pane/cloud.md): adds the cloud and its sizes.
- [`Trace::point_labels`](point_labels.md): writes a name beside each bubble.
- [`flash::bubble_chart`](../flash/bubble_chart.md): a bubble chart with names in one call.
