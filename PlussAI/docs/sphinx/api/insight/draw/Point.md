# `pluss::ai::insight::Point`

A place in a picture, in pixels.

## Fields

### `x`

`double`, default 0. Pixels from the left edge.

### `y`

`double`, default 0. Pixels from the top edge.

## Practical Examples

### Example 1

A rectangle from four points.

<!-- example: NodeV/reference/draw/Point_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Channel 0 of a picture as characters: # where the value is above 0, . elsewhere.
std::string art(const pluss::Series& image) {
  const auto plane = image.select(0, 0).to(pluss::ScalarType::Float32).contiguous();
  const auto v = plane.flatten().items<float>();
  std::string out;
  for (std::int64_t r = 0; r < plane.size(0); ++r) {
    for (std::int64_t c = 0; c < plane.size(1); ++c) out += v[r * plane.size(1) + c] > 0 ? '#' : '.';
    out += "\n";
  }
  return out;
}

int main() {
  const auto canvas = pluss::series::zeros({1, 8, 12}, pluss::ScalarType::UInt8);
  // Coordinates are in pixels from the top left corner: x to the right, y downwards. A pixel belongs to a shape when its centre is inside, so the first pixel covers 0 to 1.
  const auto out = insight::draw::polygon(canvas, {{0, 0}, {4, 0}, {4, 2}, {0, 2}});
  std::cout << art(out);
}
```

Output

```text
####........
####........
............
............
............
............
............
............
```
<!-- /example -->

### Example 2

Places between pixels.

<!-- example: NodeV/reference/draw/Point_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Channel 0 of a picture as characters: # where the value is above 0, . elsewhere.
std::string art(const pluss::Series& image) {
  const auto plane = image.select(0, 0).to(pluss::ScalarType::Float32).contiguous();
  const auto v = plane.flatten().items<float>();
  std::string out;
  for (std::int64_t r = 0; r < plane.size(0); ++r) {
    for (std::int64_t c = 0; c < plane.size(1); ++c) out += v[r * plane.size(1) + c] > 0 ? '#' : '.';
    out += "\n";
  }
  return out;
}

int main() {
  const auto canvas = pluss::series::zeros({1, 8, 12}, pluss::ScalarType::UInt8);
  // Points need not be whole numbers; a pixel is taken when its centre (at .5) is inside.
  std::cout << art(insight::draw::polygon(canvas, {{0.0, 0.0}, {3.4, 0.0}, {3.4, 2.4}, {0.0, 2.4}}));
  std::cout << "\n";
  std::cout << art(insight::draw::polygon(canvas, {{0.0, 0.0}, {3.6, 0.0}, {3.6, 2.6}, {0.0, 2.6}}));
}
```

Output

```text
###.........
###.........
............
............
............
............
............
............

####........
####........
####........
............
............
............
............
............
```
<!-- /example -->

## See Also

- [`draw::polygon`](polygon.md)
- [`draw::line`](line.md)
