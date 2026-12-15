<!-- pluss-hand-authored -->

# `pluss::ai::insight::affine`

Turns, shears, scales and moves a picture in one step.

## Signature

```cpp
pluss::Series pluss::ai::insight::affine(
    const pluss::Series& image, double angle, std::array<double, 2> translate,
    double scale, std::array<double, 2> shear,
    const pluss::ai::insight::WarpOptions& options = {});
pluss::ai::insight::Boxes pluss::ai::insight::affine(
    const pluss::ai::insight::Boxes& boxes, double angle, std::array<double, 2> translate,
    double scale, std::array<double, 2> shear,
    const pluss::ai::insight::WarpOptions& options = {});
```

## What It Does

Turns clockwise by `angle` degrees, shears by `shear` degrees along x and y, scales by `scale`, then moves by `translate` pixels, about the middle of the picture (or `options.center`). One call is one resampling, so the picture loses less than a chain of separate steps. The output has the input's size. Note that a positive `angle` turns **clockwise** here, the opposite of [`rotate`](rotate.md).

## Parameters

`const pluss::Series& image`
: `[..., channels, height, width]`.

`double angle`
: Degrees, clockwise.

`std::array<double, 2> translate`
: `{x, y}` pixels to move right and down.

`double scale`
: A factor above 0: 2 enlarges, 0.5 shrinks.

`std::array<double, 2> shear`
: `{x, y}` degrees.

`const pluss::ai::insight::WarpOptions& options`
: Mode, fill and centre. `expand` applies to [`rotate`](rotate.md) only.

`const pluss::ai::insight::Boxes& boxes`
: Boxes with their picture's size.

## Returns

The warped picture, or the upright boxes around the moved corners.

## Errors

A `pluss::Error` when `scale` is not positive.

## Practical Examples

### Example 1

Translation.

<!-- example: NodeV/reference/geometry/affine_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Move by 1 pixel to the right and 1 down; nothing else changes.
  const auto out = insight::affine(numbers(), 0.0, {1.0, 1.0}, 1.0, {0.0, 0.0});
  std::cout << values(out) << "\n";
}
```

Output

```text
0 0 0 0 0 0 0 0 1 2 3 4 0 6 7 8 9 10 0 12 13 14 15 16
```
<!-- /example -->

### Example 2

Scaling.

<!-- example: NodeV/reference/geometry/affine_2.cpp -->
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
  // Scale about the middle: 2 enlarges, 0.5 shrinks.
  const auto image = pluss::series::arange(0, 16, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 4}).to(pluss::ScalarType::UInt8);
  std::cout << values(insight::affine(image, 0.0, {0.0, 0.0}, 2.0, {0.0, 0.0})) << "\n";
  std::cout << values(insight::affine(image, 0.0, {0.0, 0.0}, 0.5, {0.0, 0.0})) << "\n";
}
```

Output

```text
5 5 6 6 5 5 6 6 9 9 10 10 9 9 10 10
0 0 0 0 0 0 2 0 0 8 10 0 0 0 0 0
```
<!-- /example -->

### Example 3

Turning and shearing.

<!-- example: NodeV/reference/geometry/affine_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Turn clockwise by 90 degrees (the opposite of rotate), and shear along x by 20 degrees.
  const auto image = numbers().slice(1, 0, 3).slice(2, 0, 3);
  std::cout << values(insight::affine(image, 90.0, {0.0, 0.0}, 1.0, {0.0, 0.0})) << "\n";
  std::cout << values(insight::affine(image, 0.0, {0.0, 0.0}, 1.0, {20.0, 0.0})) << "\n";
}
```

Output

```text
12 6 0 13 7 1 14 8 2
0 1 2 6 7 8 12 13 14
```
<!-- /example -->

### Example 4

`fill` and `mode`.

<!-- example: NodeV/reference/geometry/affine_4.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // fill and mode: shift right by 2 pixels and fill the gap with 255, then the bilinear mode on a half-pixel shift.
  std::cout << values(insight::affine(numbers(), 0.0, {2.0, 0.0}, 1.0, {0.0, 0.0}, {.fill = {255.0}})) << "\n";
  std::cout << values(insight::affine(numbers(), 0.0, {0.5, 0.0}, 1.0, {0.0, 0.0}, {.mode = insight::InterpolationMode::Bilinear})) << "\n";
}
```

Output

```text
255 255 0 1 2 3 255 255 6 7 8 9 255 255 12 13 14 15 255 255 18 19 20 21
0 0 1 2 3 4 3 6 8 8 10 10 6 12 14 14 16 16 9 18 20 20 22 22
```
<!-- /example -->

### Example 5

Boxes.

<!-- example: NodeV/reference/geometry/affine_5.cpp -->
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
  std::cout << show_boxes(boxes_of()) << "\n";
  std::cout << show_boxes(insight::affine(boxes_of(), 0.0, {1.0, 0.0}, 1.0, {0.0, 0.0})) << "\n";
  std::cout << show_boxes(insight::affine(boxes_of(), 0.0, {0.0, 0.0}, 2.0, {0.0, 0.0})) << "\n";
}
```

Output

```text
1 1 4 3 in 4 x 6
2 1 5 3 in 4 x 6
0 0 5 4 in 4 x 6
```
<!-- /example -->

### Example 6

Calls that are refused.

<!-- example: NodeV/reference/geometry/affine_6.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt([] { (void)insight::affine(numbers(), 0.0, {0.0, 0.0}, 0.0, {0.0, 0.0}); });
  attempt([] { (void)insight::affine(numbers(), 0.0, {0.0, 0.0}, 1.0, {0.0, 0.0}, {.expand = true}); });
}
```

Output

```text
insight::affine: the scale must be positive
insight::affine: expand applies to rotate only
```
<!-- /example -->

## See Also

- [`WarpOptions`](WarpOptions.md)
- [`rotate`](rotate.md)
- [`random affine`](../random/affine.md)
