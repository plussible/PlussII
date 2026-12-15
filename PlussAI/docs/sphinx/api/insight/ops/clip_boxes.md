<!-- pluss-hand-authored -->

# `pluss::ai::insight::ops::clip_boxes`

Cuts boxes to the picture.

## Signature

```cpp
pluss::Series pluss::ai::insight::ops::clip_boxes(
    const pluss::Series& boxes, std::int64_t height, std::int64_t width);
```

## What It Does

Holds every coordinate inside the picture: x to 0 to `width`, y to 0 to `height`. Use it on what a detector predicts, which may reach past the edge.

## Parameters

`const pluss::Series& boxes`
: `[N, 4]` corners.

`std::int64_t height`
: The picture's height in pixels.

`std::int64_t width`
: The picture's width in pixels.

## Returns

A new `[N, 4]` Series.

## Errors

A `pluss::Error` when `boxes` is not `[N, 4]` or a size is not positive.

## Practical Examples

### Example 1

Cutting boxes.

<!-- example: NodeV/reference/ops/clip_boxes_1.cpp -->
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
  // Boxes cut to a picture of 15 rows and 25 columns.
  std::cout << values(insight::ops::clip_boxes(boxes3(), 15, 25)) << "\n";
}
```

Output

```text
0 0 10 10 1 1 11 11 20 15 25 15
```
<!-- /example -->

### Example 2

A box outside.

<!-- example: NodeV/reference/ops/clip_boxes_2.cpp -->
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
  // A box entirely outside ends up with no width or height.
  const auto outside = pluss::make_series({30.0f, 30.0f, 40.0f, 40.0f}).reshape({1, 4});
  const auto clipped = insight::ops::clip_boxes(outside, 20, 20);
  std::cout << values(clipped) << ", area " << values(insight::ops::box_area(clipped)) << "\n";
}
```

Output

```text
20 20 20 20, area 0
```
<!-- /example -->

### Example 3

A call that is refused.

<!-- example: NodeV/reference/ops/clip_boxes_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Three boxes as [3, 4] corners (x1, y1, x2, y2): A and B overlap a lot, C is far away.
pluss::Series boxes3() {
  return pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
}

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt([] { (void)insight::ops::clip_boxes(boxes3(), 0, 10); });
}
```

Output

```text
insight::ops::clip_boxes: the picture's size must be positive
```
<!-- /example -->

## See Also

- [`ops::keep_large`](keep_large.md)
