<!-- pluss-hand-authored -->

# `pluss::ai::insight::draw::line`

Draws a path of straight segments.

## Signature

```cpp
pluss::Series pluss::ai::insight::draw::line(
    const pluss::Series& image, const std::vector<pluss::ai::insight::draw::Point>& points,
    const pluss::ai::insight::draw::Style& style = {});
```

## What It Does

The path through `points`, left open. The style's `width` is its thickness, and 0 means 1.

## Parameters

`const pluss::Series& image`
: `[channels, height, width]`, any type. It is not changed.

`const std::vector<pluss::ai::insight::draw::Point>& points`
: The points of the path, at least one.

`const pluss::ai::insight::draw::Style& style`
: Colour, outline width and opacity. See [`Style`](Style.md).

## Returns

A new Series with the shape and type of `image`.

## Errors

A `pluss::Error` when `image` is not three-dimensional, `points` is empty or has a point that is not finite, or the style is invalid.

## Practical Examples

### Example 1

One segment.

<!-- example: NodeV/reference/draw/line_1.cpp -->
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
  // A line from one point to another: width 0 means 1 pixel.
  std::cout << art(insight::draw::line(canvas, {{0, 0}, {12, 8}}));
}
```

Output

```text
##..........
.##.........
...##.......
....##......
......##....
.......##...
.........##.
..........##
```
<!-- /example -->

### Example 2

A path.

<!-- example: NodeV/reference/draw/line_2.cpp -->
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
  // A path through several points stays open: three points, two segments.
  std::cout << art(insight::draw::line(canvas, {{0, 7}, {5, 1}, {11, 7}}));
}
```

Output

```text
............
....##......
...#..#.....
..##...#....
.##.....#...
.#.......#..
#.........#.
............
```
<!-- /example -->

### Example 3

Thickness.

<!-- example: NodeV/reference/draw/line_3.cpp -->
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
  // A thicker line.
  std::cout << art(insight::draw::line(canvas, {{1, 1}, {11, 7}}, {.width = 3}));
}
```

Output

```text
###.........
#####.......
.#####......
..######....
....######..
......#####.
.......#####
.........###
```
<!-- /example -->

### Example 4

A call that is refused.

<!-- example: NodeV/reference/draw/line_4.cpp -->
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
  attempt([] { (void)insight::draw::line(pluss::series::zeros({1, 8, 12}, pluss::ScalarType::UInt8), {}); });
}
```

Output

```text
insight::draw::line: no points
```
<!-- /example -->

## See Also

- [`Point`](Point.md)
- [`Style`](Style.md)
- [`draw::paint`](paint.md)
- [`draw::polygon`](polygon.md)
