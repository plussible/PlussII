<!-- pluss-hand-authored -->

# Trace::point_labels

[Back to Trace API Reference](../../trace_api_reference)

## Signature

```cpp
const std::vector<std::string>& Trace::point_labels() const noexcept

Trace& Trace::point_labels(std::vector<std::string> names)
```

## What It Does

Writes a name beside each point of a cloud, in the order of the points. The name of a plain marker sits just to its right; with [`bubbles`](bubbles.md) it sits beside the edge of the disc, so a large bubble pushes its name outward.

The names are text, written in the size `bubble_label_font_pt` and at the distance `bubble_label_gap_pt` of the [`StyleOptions`](../types/StyleOptions.md). An empty list removes the names. `point_labels()` returns the names that are set, an empty list for a trace that has none.

## Parameters

**names** (`std::vector<std::string>`, setter only)

One name for each point, in the order of the points. An empty list means no names.

## Returns

`const std::vector<std::string>&` (getter)
    The names, empty for none.

`Trace&` (setter)
    The same trace, for chaining.

## Errors

The setter throws `pluss::Error` when a cloud has a different number of points than names are given. The message is "point_labels: give one name for each point".

## Practical Examples

Checklist: names on a plain cloud (Example 1), names beside bubbles (Example 2), reading and removing the names (Example 3), the wrong number of names (Example 4).

### Example 1

A name beside each point of a cloud, in the order of the points.

```cpp
#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // A name beside each point of a cloud, in the order of the points.
  auto fig = studio("point_labels_basic");
  auto& pane = fig.pane2("Cities");
  pane.cloud(pluss::make_series(std::vector<double>{1, 2, 3}), pluss::make_series(std::vector<double>{2, 3, 1}))
      .point_labels({"Accra", "Kumasi", "Tamale"});
  fig.save_svg("point_labels_1.svg");
}
```

![A name beside each point of a cloud, in the order of the points](img/point_labels_1.svg)

### Example 2

With bubbles the name sits beside the edge of each disc, so a large bubble pushes its name outward.

```cpp
#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // With bubbles the name sits beside the edge of each disc, so a large bubble pushes its name outward.
  auto fig = studio("point_labels_bubbles");
  auto& pane = fig.pane2("Regions");
  pane.cloud(pluss::make_series(std::vector<double>{1, 2, 3}), pluss::make_series(std::vector<double>{2, 3, 1}),
             pluss::make_series(std::vector<double>{10, 60, 200}))
      .bubbles(0.12)
      .point_labels({"small", "medium", "large"});
  fig.save_svg("point_labels_2.svg");
}
```

![With bubbles the name sits beside the edge of each disc, so a large bubble pushes its name outward](img/point_labels_2.svg)

### Example 3

The getter returns the names; an empty list removes them again.

```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // The getter returns the names; an empty list removes them again.
  auto fig = studio("point_labels_readback");
  auto& pane = fig.pane2("Readback");
  Trace& cloud = pane.cloud(pluss::make_series(std::vector<double>{1, 2}), pluss::make_series(std::vector<double>{1, 2}));
  std::cout << "default: " << cloud.point_labels().size() << " names\n";
  cloud.point_labels({"a", "b"});
  std::cout << "after point_labels({a, b}): " << cloud.point_labels().size() << " names\n";
  cloud.point_labels({});
  std::cout << "after point_labels({}): " << cloud.point_labels().size() << " names\n";
}
```


Output

```text
default: 0 names
after point_labels({a, b}): 2 names
after point_labels({}): 0 names
```

### Example 4

One name for each point: three names for two points are refused.

```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // One name for each point: three names for two points are refused.
  auto fig = studio("point_labels_errors");
  auto& pane = fig.pane2("Errors");
  Trace& cloud = pane.cloud(pluss::make_series(std::vector<double>{1, 2}), pluss::make_series(std::vector<double>{1, 2}));
  try {
    cloud.point_labels({"a", "b", "c"});
  } catch (const pluss::Error& e) { std::cout << e.message() << "\n"; }
}
```


Output

```text
point_labels: give one name for each point
```

## See Also

- [`Pane::cloud`](../pane/cloud.md): adds the points the names belong to.
- [`Trace::bubbles`](bubbles.md): draws the points as discs.
- [`flash::bubble_chart`](../flash/bubble_chart.md): bubbles and names in one call.
- [`StyleOptions`](../types/StyleOptions.md): the size and the gap of the names.
