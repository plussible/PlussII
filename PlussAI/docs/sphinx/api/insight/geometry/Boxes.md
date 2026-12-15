# `pluss::ai::insight::Boxes`

The boxes of one picture together with the picture's size, so that a transform can move them with it.

## Fields

### `xyxy`

`pluss::Series`, `[N, 4]`. One row per box: `x1, y1, x2, y2` in pixels, x to the right and y downwards, with `x1 <= x2` and `y1 <= y2`.

### `height`

`std::int64_t`. The picture's height in pixels.

### `width`

`std::int64_t`. The picture's width in pixels.

A transform that moves pixels, such as [`resize`](resize.md), [`crop`](crop.md), [`hflip`](hflip.md), [`rotate`](rotate.md) and [`affine`](affine.md), also takes `Boxes` and returns `Boxes`: the boxes are moved to match, cut to the new picture, and after a rotation or an affine warp they become the upright box around the moved corners. A box that left the picture ends up with no width or height; [`keep_large`](../ops/keep_large.md) finds the rest.

## Practical Examples

### Example 1

Make one.

<!-- example: NodeV/reference/geometry/Boxes_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The boxes of a picture of 4 x 6 pixels: one from (1, 1) to (4, 3).
insight::Boxes boxes_of() {
  return insight::Boxes{pluss::make_series({1.0f, 1.0f, 4.0f, 3.0f}).reshape({1, 4}), 4, 6};
}

// The boxes as corner values, with the size of the picture they belong to.
std::string show_boxes(const insight::Boxes& b) {
  return pluss::tils::OutputEngine::join(b.xyxy.to(pluss::ScalarType::Float32).flatten().items<float>(), " ") + " in " +
         std::to_string(b.height) + " x " + std::to_string(b.width);
}

int main() {
  // A picture's boxes travel with its size: [N, 4] corners (x1, y1, x2, y2) in pixels.
  const auto boxes = boxes_of();
  std::cout << show_boxes(boxes) << "\n";
}
```

Output

```text
1 1 4 3 in 4 x 6
```
<!-- /example -->

### Example 2

A transform moves the boxes.

<!-- example: NodeV/reference/geometry/Boxes_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The boxes of a picture of 4 x 6 pixels: one from (1, 1) to (4, 3).
insight::Boxes boxes_of() {
  return insight::Boxes{pluss::make_series({1.0f, 1.0f, 4.0f, 3.0f}).reshape({1, 4}), 4, 6};
}

// The boxes as corner values, with the size of the picture they belong to.
std::string show_boxes(const insight::Boxes& b) {
  return pluss::tils::OutputEngine::join(b.xyxy.to(pluss::ScalarType::Float32).flatten().items<float>(), " ") + " in " +
         std::to_string(b.height) + " x " + std::to_string(b.width);
}

int main() {
  // Every transform that moves pixels has a form that moves the boxes to match.
  const auto flipped = insight::hflip(boxes_of());
  std::cout << show_boxes(boxes_of()) << "\n" << show_boxes(flipped) << "\n";
}
```

Output

```text
1 1 4 3 in 4 x 6
2 1 5 3 in 4 x 6
```
<!-- /example -->

### Example 3

Several boxes.

<!-- example: NodeV/reference/geometry/Boxes_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The boxes as corner values, with the size of the picture they belong to.
std::string show_boxes(const insight::Boxes& b) {
  return pluss::tils::OutputEngine::join(b.xyxy.to(pluss::ScalarType::Float32).flatten().items<float>(), " ") + " in " +
         std::to_string(b.height) + " x " + std::to_string(b.width);
}

int main() {
  // Several boxes in one object.
  const insight::Boxes two{pluss::make_series({0.0f, 0.0f, 2.0f, 2.0f, 3.0f, 1.0f, 6.0f, 4.0f}).reshape({2, 4}), 4, 6};
  std::cout << show_boxes(insight::vflip(two)) << "\n";
}
```

Output

```text
0 2 2 4 3 0 6 3 in 4 x 6
```
<!-- /example -->

## See Also

- [`resize`](resize.md)
- [`crop`](crop.md)
- [`hflip`](hflip.md)
- [`rotate`](rotate.md)
