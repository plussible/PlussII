<!-- pluss-hand-authored -->

# `pluss::ai::insight::ops::box_area`

The area of each box.

## Signature

```cpp
pluss::Series pluss::ai::insight::ops::box_area(const pluss::Series& boxes);
```

## What It Does

Width times height of every box. Boxes are `[N, 4]` floating point values `(x1, y1, x2, y2)` in pixels, x to the right and y downwards, with `x1 <= x2` and `y1 <= y2`.

## Parameters

`const pluss::Series& boxes`
: `[N, 4]` corners, floating point.

## Returns

A `[N]` Series of areas, in square pixels.

## Errors

A `pluss::Error` when `boxes` is not `[N, 4]`.

## Practical Examples

### Example 1

Three boxes.

<!-- example: NodeV/reference/ops/box_area_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Three boxes as [3, 4] corners (x1, y1, x2, y2): A and B overlap a lot, C is far away.
pluss::Series boxes3() {
  return pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  std::cout << values(insight::ops::box_area(boxes3())) << "\n";
}
```

Output

```text
100 100 100
```
<!-- /example -->

### Example 2

Boxes without area.

<!-- example: NodeV/reference/ops/box_area_2.cpp -->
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
  // A box with no width or height has area 0, as a box cut away by a transform does.
  const auto flat = pluss::make_series({5.0f, 5.0f, 5.0f, 9.0f, 0.0f, 0.0f, 2.0f, 3.0f}).reshape({2, 4});
  std::cout << values(insight::ops::box_area(flat)) << "\n";
}
```

Output

```text
0 6
```
<!-- /example -->

### Example 3

A call that is refused.

<!-- example: NodeV/reference/ops/box_area_3.cpp -->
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
  attempt([] { (void)insight::ops::box_area(pluss::make_series({1.0f, 2.0f}).reshape({1, 2})); });
}
```

Output

```text
insight::ops::box_area: expected boxes shaped [N, 4]
```
<!-- /example -->

## See Also

- [`ops::keep_large`](keep_large.md)
- [`ops::box_iou`](box_iou.md)
