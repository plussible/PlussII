<!-- pluss-hand-authored -->

# `pluss::ai::insight::draw::boxes`

Draws boxes on a picture.

## Signature

```cpp
pluss::Series pluss::ai::insight::draw::boxes(
    const pluss::Series& image, const pluss::Series& boxes,
    const pluss::ai::insight::draw::Style& style = {.width = 2});
```

## What It Does

Draws each box of `boxes`, the form detectors give: left, top, right, bottom. Unlike the other shapes, the default style is an outline 2 pixels thick; the outline lies inside the box. Give the style a `width` of 0 to fill them.

## Parameters

`const pluss::Series& image`
: `[channels, height, width]`, any type. It is not changed.

`const pluss::Series& boxes`
: `[N, 4]` as left, top, right, bottom, in pixels.

`const pluss::ai::insight::draw::Style& style`
: Colour, outline width and opacity. See [`Style`](Style.md).

## Returns

A new Series with the shape and type of `image`.

## Errors

A `pluss::Error` when `image` is not three-dimensional, `boxes` is not `[N, 4]`, a box has a corner that is not finite or its right or bottom is before its left or top, or the style is invalid.

## Practical Examples

### Example 1

A box and its outline.

<!-- example: NodeV/reference/draw/boxes_1.cpp -->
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
  // One box, as the default style draws it: an outline 2 pixels thick, inside the box.
  const auto canvas = pluss::series::zeros({1, 10, 14}, pluss::ScalarType::UInt8);
  const auto boxes = pluss::make_series({1.0f, 1.0f, 12.0f, 9.0f}).reshape({1, 4});
  std::cout << art(insight::draw::boxes(canvas, boxes));
}
```

Output

```text
..............
.###########..
.###########..
.##.......##..
.##.......##..
.##.......##..
.##.......##..
.###########..
.###########..
..............
```
<!-- /example -->

### Example 2

Filled boxes.

<!-- example: NodeV/reference/draw/boxes_2.cpp -->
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
  // width 0 fills, and several boxes are drawn in one call.
  const auto canvas = pluss::series::zeros({1, 10, 14}, pluss::ScalarType::UInt8);
  const auto boxes = pluss::make_series({0.0f, 0.0f, 5.0f, 4.0f, 7.0f, 5.0f, 14.0f, 10.0f}).reshape({2, 4});
  std::cout << art(insight::draw::boxes(canvas, boxes, {.width = 0}));
}
```

Output

```text
#####.........
#####.........
#####.........
#####.........
..............
.......#######
.......#######
.......#######
.......#######
.......#######
```
<!-- /example -->

### Example 3

A colour.

<!-- example: NodeV/reference/draw/boxes_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <cstdint>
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
  // A colour for the picture's three channels, here yellow, and its boxes from a detector's result.
  const auto canvas = pluss::series::zeros({3, 6, 10}, pluss::ScalarType::UInt8);
  const auto boxes = pluss::make_series({1.0f, 1.0f, 9.0f, 5.0f}).reshape({1, 4});
  const auto out = insight::draw::boxes(canvas, boxes, {.color = {255, 255, 0}, .width = 1});
  for (std::int64_t c = 0; c < 3; ++c) std::cout << "channel " << c << "\n" << art(out.select(0, c).unsqueeze(0));
}
```

Output

```text
channel 0
..........
.########.
.#......#.
.#......#.
.########.
..........
channel 1
..........
.########.
.#......#.
.#......#.
.########.
..........
channel 2
..........
..........
..........
..........
..........
..........
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/draw/boxes_4.cpp -->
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
  const auto canvas = pluss::series::zeros({1, 10, 14}, pluss::ScalarType::UInt8);
  attempt([&] { (void)insight::draw::boxes(canvas, pluss::make_series({1.0f, 2.0f, 3.0f}).reshape({1, 3})); });
  attempt([&] { (void)insight::draw::boxes(canvas, pluss::make_series({8.0f, 1.0f, 2.0f, 9.0f}).reshape({1, 4})); });
}
```

Output

```text
insight::draw::boxes: expected boxes shaped [N, 4] as left, top, right, bottom
insight::draw::boxes: each box needs right >= left and bottom >= top
```
<!-- /example -->

## See Also

- [`Style`](Style.md)
- [`draw::paint`](paint.md)
- [`draw::labelled_boxes`](labelled_boxes.md)
