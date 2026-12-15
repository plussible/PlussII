<!-- pluss-hand-authored -->

# `pluss::ai::insight::ops::grid_points`

The points a one-stage detector predicts from.

## Signature

```cpp
pluss::Series pluss::ai::insight::ops::grid_points(
    std::int64_t rows, std::int64_t columns, double stride,
    pluss::Platform platform = pluss::pCPU);
```

## What It Does

The centres of a `rows` x `columns` grid of cells that are `stride` pixels apart, as `(x, y)` pairs, row by row. A detector that works on a feature map of this size predicts, for each cell, the objects near its centre.

## Parameters

`std::int64_t rows`
: Cells down, positive.

`std::int64_t columns`
: Cells across, positive.

`double stride`
: Pixels between neighbouring centres, positive.

`pluss::Platform platform`
: Where the points are made: the CPU by default.

## Returns

A `[rows * columns, 2]` Series of `(x, y)`.

## Errors

A `pluss::Error` when a count or the stride is not positive.

## Practical Examples

### Example 1

A 2 x 3 grid.

<!-- example: NodeV/reference/ops/grid_points_1.cpp -->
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
  // The centres of a 2 x 3 grid of cells 16 pixels apart: [6, 2] as (x, y), row by row.
  const auto points = insight::ops::grid_points(2, 3, 16.0);
  std::cout << shape(points) << "\n" << values(points) << "\n";
}
```

Output

```text
[6, 2]
8 8 24 8 40 8 8 24 24 24 40 24
```
<!-- /example -->

### Example 2

Strides.

<!-- example: NodeV/reference/ops/grid_points_2.cpp -->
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

int main() {
  // The stride is the distance between cell centres, and also the size of a cell.
  std::cout << values(insight::ops::grid_points(1, 2, 8.0)) << "\n";
  std::cout << values(insight::ops::grid_points(1, 2, 32.0)) << "\n";
}
```

Output

```text
4 4 12 4
16 16 48 16
```
<!-- /example -->

### Example 3

The platform.

<!-- example: NodeV/reference/ops/grid_points_3.cpp -->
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

int main() {
  // On the CPU by default; a platform puts the points where the model is.
  const auto points = insight::ops::grid_points(1, 1, 16.0, pluss::pCPU);
  std::cout << values(points) << " on the CPU " << points.is_cpu() << "\n";
}
```

Output

```text
8 8 on the CPU 1
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/ops/grid_points_4.cpp -->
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
  attempt([] { (void)insight::ops::grid_points(0, 3, 16.0); });
  attempt([] { (void)insight::ops::grid_points(2, 3, 0.0); });
}
```

Output

```text
insight::ops::grid_points: sizes and stride must be positive
insight::ops::grid_points: sizes and stride must be positive
```
<!-- /example -->

## See Also

- [`ops::grid_anchors`](grid_anchors.md)
