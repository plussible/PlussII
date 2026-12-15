<!-- pluss-hand-authored -->

# `pluss::ai::insight::ops::grid_anchors`

Anchor boxes on a grid.

## Signature

```cpp
pluss::Series pluss::ai::insight::ops::grid_anchors(
    std::int64_t rows, std::int64_t columns, double stride,
    const std::vector<double>& sizes, const std::vector<double>& ratios,
    pluss::Platform platform = pluss::pCPU);
```

## What It Does

Puts, around every cell's top left corner on the grid of [`ops::grid_points`](grid_points.md), a box for each combination of ratio and size. The half width and half height of each box are rounded to whole pixels. A detector predicts, for each anchor, how to adjust it to a real object ([`ops::encode_boxes`](encode_boxes.md)) and whether there is one ([`ops::match_boxes`](match_boxes.md)). The order is row by row, then for each cell its ratios, and for each ratio its sizes.

## Parameters

`std::int64_t rows`, `std::int64_t columns`, `double stride`
: The grid, as for `grid_points`.

`const std::vector<double>& sizes`
: The square root of each anchor's area, in pixels. Not empty.

`const std::vector<double>& ratios`
: Height over width of each anchor. Not empty, all positive.

`pluss::Platform platform`
: Where the boxes are made.

## Returns

A `[rows * columns * ratios * sizes, 4]` Series of corners.

## Errors

A `pluss::Error` when a count or the stride is not positive, a list is empty, or a ratio or size is not positive.

## Practical Examples

### Example 1

One anchor per cell.

<!-- example: NodeV/reference/ops/grid_anchors_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // One anchor per cell for one size and one ratio: a 2 x 2 grid gives 4 boxes.
  const auto anchors = insight::ops::grid_anchors(2, 2, 16.0, {16.0}, {1.0});
  std::cout << shape(anchors) << "\n" << values(anchors) << "\n";
}
```

Output

```text
[4, 4]
-8 -8 8 8 8 -8 24 8 -8 8 8 24 8 8 24 24
```
<!-- /example -->

### Example 2

Ratios and sizes.

<!-- example: NodeV/reference/ops/grid_anchors_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Several ratios (height over width) and sizes (the square root of the area) give a box of each kind per cell.
  const auto anchors = insight::ops::grid_anchors(1, 1, 16.0, {16.0, 32.0}, {0.5, 1.0, 2.0});
  std::cout << shape(anchors) << "\n";
  for (std::int64_t i = 0; i < anchors.size(0); ++i) std::cout << values(anchors.select(0, i)) << "\n";
}
```

Output

```text
[6, 4]
-11 -6 11 6
-23 -11 23 11
-8 -8 8 8
-16 -16 16 16
-6 -11 6 11
-11 -23 11 23
```
<!-- /example -->

### Example 3

Calls that are refused.

<!-- example: NodeV/reference/ops/grid_anchors_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt([] { (void)insight::ops::grid_anchors(1, 1, 16.0, {}, {1.0}); });
  attempt([] { (void)insight::ops::grid_anchors(1, 1, 16.0, {16.0}, {0.0}); });
}
```

Output

```text
insight::ops::grid_anchors: give at least one size and one ratio
insight::ops::grid_anchors: ratios must be positive
```
<!-- /example -->

## See Also

- [`ops::grid_points`](grid_points.md)
- [`ops::match_boxes`](match_boxes.md)
