<!-- pluss-hand-authored -->

# `pluss::ai::insight::draw::polygon`

Draws a closed shape.

## Signature

```cpp
pluss::Series pluss::ai::insight::draw::polygon(
    const pluss::Series& image, const std::vector<pluss::ai::insight::draw::Point>& points,
    const pluss::ai::insight::draw::Style& style = {});
```

## What It Does

The closed shape through `points`, in order, filled or outlined according to the style. It may be concave or cross itself: a point is inside when a ray from it crosses the outline an odd number of times. A pixel is taken when its centre is inside. For an open path use [`draw::line`](line.md).

## Parameters

`const pluss::Series& image`
: `[channels, height, width]`, any type. It is not changed.

`const std::vector<pluss::ai::insight::draw::Point>& points`
: The corners, at least three, finite.

`const pluss::ai::insight::draw::Style& style`
: Colour, outline width and opacity. See [`Style`](Style.md).

## Returns

A new Series with the shape and type of `image`.

## Errors

A `pluss::Error` when `image` is not three-dimensional, there are fewer than three points, or a point is not a finite number, or the style is invalid as for [`draw::paint`](paint.md).

## Practical Examples

### Example 1

A triangle.

<!-- example: NodeV/reference/draw/polygon_1.cpp -->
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
  // A triangle, filled. A pixel is taken when its centre is inside.
  std::cout << art(insight::draw::polygon(canvas, {{1, 0}, {11, 0}, {6, 8}}));
}
```

Output

```text
.##########.
..########..
...######...
...######...
....####....
....####....
.....##.....
............
```
<!-- /example -->

### Example 2

Its outline.

<!-- example: NodeV/reference/draw/polygon_2.cpp -->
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
  // Only the outline, 1 pixel thick, along the edge.
  std::cout << art(insight::draw::polygon(canvas, {{1, 0}, {11, 0}, {6, 8}}, {.width = 1}));
}
```

Output

```text
.##########.
.##......##.
..#......#..
...#....#...
...#....#...
....#..#....
....####....
.....##.....
```
<!-- /example -->

### Example 3

Concave and crossing shapes.

<!-- example: NodeV/reference/draw/polygon_3.cpp -->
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
  // A concave shape (an arrow head) and one that crosses itself (an hourglass): a point is inside when a ray from it crosses the outline an odd number of times.
  std::cout << art(insight::draw::polygon(canvas, {{0, 0}, {12, 4}, {0, 8}, {4, 4}}));
  std::cout << "\n";
  std::cout << art(insight::draw::polygon(canvas, {{0, 0}, {12, 8}, {12, 0}, {0, 8}}));
}
```

Output

```text
#...........
.###........
..#####.....
...#######..
...#######..
..#####.....
.###........
#...........

#..........#
##........##
####....####
#####..#####
#####..#####
####....####
##........##
#..........#
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/draw/polygon_4.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <cmath>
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
  attempt([] { (void)insight::draw::polygon(pluss::series::zeros({1, 8, 12}, pluss::ScalarType::UInt8), {{0, 0}, {4, 4}}); });
  attempt([] { (void)insight::draw::polygon(pluss::series::zeros({8, 12}, pluss::ScalarType::UInt8), {{0, 0}, {4, 0}, {4, 4}}); });
  attempt([] { (void)insight::draw::polygon(pluss::series::zeros({1, 8, 12}, pluss::ScalarType::UInt8), {{0, 0}, {4, 0}, {4, std::nan("")}}); });
}
```

Output

```text
insight::draw::polygon: a polygon has at least three points
insight::draw::polygon: expected an image shaped [channels, height, width]
insight::draw: a point is not a finite number
```
<!-- /example -->

## See Also

- [`Point`](Point.md)
- [`Style`](Style.md)
- [`draw::paint`](paint.md)
- [`draw::line`](line.md)
