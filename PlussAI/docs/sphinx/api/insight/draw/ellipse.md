<!-- pluss-hand-authored -->

# `pluss::ai::insight::draw::ellipse`

Draws an ellipse or a circle.

## Signature

```cpp
pluss::Series pluss::ai::insight::draw::ellipse(
    const pluss::Series& image, pluss::ai::insight::draw::Point centre,
    double radius_x, double radius_y,
    const pluss::ai::insight::draw::Style& style = {});
```

## What It Does

An ellipse around `centre`, with the given radii along x and y. Equal radii give a circle; a shape that reaches past the picture is cut at its edge.

## Parameters

`const pluss::Series& image`
: `[channels, height, width]`, any type. It is not changed.

`pluss::ai::insight::draw::Point centre`
: The middle, in pixels.

`double radius_x`
: Half the width, positive.

`double radius_y`
: Half the height, positive.

`const pluss::ai::insight::draw::Style& style`
: Colour, outline width and opacity. See [`Style`](Style.md).

## Returns

A new Series with the shape and type of `image`.

## Errors

A `pluss::Error` when `image` is not three-dimensional, a radius is not positive, or the style is invalid.

## Practical Examples

### Example 1

A circle.

<!-- example: NodeV/reference/draw/ellipse_1.cpp -->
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
  // Equal radii make a circle.
  std::cout << art(insight::draw::ellipse(canvas, {6.0, 4.0}, 4.0, 4.0));
}
```

Output

```text
....####....
...######...
..########..
..########..
..########..
..########..
...######...
....####....
```
<!-- /example -->

### Example 2

An ellipse.

<!-- example: NodeV/reference/draw/ellipse_2.cpp -->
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
  // Different radii along x and y.
  std::cout << art(insight::draw::ellipse(canvas, {6.0, 4.0}, 5.5, 3.0));
}
```

Output

```text
............
...######...
.##########.
.##########.
.##########.
.##########.
...######...
............
```
<!-- /example -->

### Example 3

The outline.

<!-- example: NodeV/reference/draw/ellipse_3.cpp -->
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
  // The outline only.
  std::cout << art(insight::draw::ellipse(canvas, {6.0, 4.0}, 5.5, 3.5, {.width = 1}));
}
```

Output

```text
............
..########..
.#........#.
.#........#.
.#........#.
.#........#.
..########..
............
```
<!-- /example -->

### Example 4

A call that is refused.

<!-- example: NodeV/reference/draw/ellipse_4.cpp -->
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
  attempt([] { (void)insight::draw::ellipse(pluss::series::zeros({1, 8, 12}, pluss::ScalarType::UInt8), {6.0, 4.0}, 0.0, 3.0); });
}
```

Output

```text
insight::draw::ellipse: the radii must be positive
```
<!-- /example -->

## See Also

- [`Point`](Point.md)
- [`Style`](Style.md)
- [`draw::paint`](paint.md)
