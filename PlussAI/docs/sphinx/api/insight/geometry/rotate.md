<!-- pluss-hand-authored -->

# `pluss::ai::insight::rotate`

Turns a picture counter-clockwise.

## Signature

```cpp
pluss::Series pluss::ai::insight::rotate(
    const pluss::Series& image, double angle,
    const pluss::ai::insight::WarpOptions& options = {});
pluss::ai::insight::Boxes pluss::ai::insight::rotate(
    const pluss::ai::insight::Boxes& boxes, double angle,
    const pluss::ai::insight::WarpOptions& options = {});
```

## What It Does

Turns the picture counter-clockwise by `angle` degrees about its middle (or `options.center`). The output has the input's size and the corners that leave it are lost, unless `options.expand` grows the output to hold the whole turned picture. Where the output is not covered, `options.fill` shows.

The `Boxes` form turns the boxes the same way and returns the upright box around each turned box.

## Parameters

`const pluss::Series& image`
: `[..., channels, height, width]`.

`double angle`
: Degrees, counter-clockwise; may be negative or beyond 360.

`const pluss::ai::insight::WarpOptions& options`
: Mode, expand, fill and centre. See [`WarpOptions`](WarpOptions.md).

`const pluss::ai::insight::Boxes& boxes`
: Boxes with their picture's size.

## Returns

The turned picture, or the turned boxes.

## Errors

A `pluss::Error` when `options.mode` is not `Nearest` or `Bilinear`, or `options.fill` holds a number of values other than 0, 1 or the channel count.

## Practical Examples

### Example 1

A quarter turn.

<!-- example: NodeV/reference/geometry/rotate_1.cpp -->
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
  // Turn counter-clockwise by 90 degrees: the output keeps the input's size.
  const auto image = numbers().slice(1, 0, 3).slice(2, 0, 3);
  std::cout << values(image) << "\n" << values(insight::rotate(image, 90.0)) << "\n";
}
```

Output

```text
0 1 2 6 7 8 12 13 14
2 8 14 1 7 13 0 6 12
```
<!-- /example -->

### Example 2

`expand`.

<!-- example: NodeV/reference/geometry/rotate_2.cpp -->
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

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // expand keeps the corners that would be cut off.
  std::cout << shape(insight::rotate(numbers(), 90.0)) << " " << shape(insight::rotate(numbers(), 90.0, {.expand = true})) << "\n";
  std::cout << shape(insight::rotate(numbers(), 45.0)) << " " << shape(insight::rotate(numbers(), 45.0, {.expand = true})) << "\n";
}
```

Output

```text
[1, 4, 6] [1, 6, 4]
[1, 4, 6] [1, 8, 8]
```
<!-- /example -->

### Example 3

`fill`.

<!-- example: NodeV/reference/geometry/rotate_3.cpp -->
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
  // fill colours what the turned picture does not cover.
  const auto image = pluss::series::full({1, 5, 5}, 100.0, pluss::ScalarType::UInt8);
  std::cout << values(insight::rotate(image, 45.0)) << "\n";
  std::cout << values(insight::rotate(image, 45.0, {.fill = {255.0}})) << "\n";
}
```

Output

```text
0 100 100 100 0 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100 0 100 100 100 0
255 100 100 100 255 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100 255 100 100 100 255
```
<!-- /example -->

### Example 4

Another centre and the bilinear mode.

<!-- example: NodeV/reference/geometry/rotate_4.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <array>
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
  // Another centre, and the bilinear mode.
  const auto image = numbers().slice(2, 0, 4);
  std::cout << values(insight::rotate(image, 90.0, {.center = std::array<double, 2>{1.0, 1.0}})) << "\n";
  std::cout << values(insight::rotate(image, 30.0, {.mode = insight::InterpolationMode::Bilinear})) << "\n";
}
```

Output

```text
1 7 13 19 0 6 12 18 0 0 0 0 0 0 0 0
0 2 5 4 2 6 10 13 7 11 15 19 6 16 18 9
```
<!-- /example -->

### Example 5

Boxes.

<!-- example: NodeV/reference/geometry/rotate_5.cpp -->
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
  // Boxes: the upright box around the turned corners.
  std::cout << show_boxes(boxes_of()) << "\n";
  std::cout << show_boxes(insight::rotate(boxes_of(), 90.0)) << "\n";
  std::cout << show_boxes(insight::rotate(boxes_of(), 90.0, {.expand = true})) << "\n";
}
```

Output

```text
1 1 4 3 in 4 x 6
2 1 4 4 in 4 x 6
1 2 3 5 in 6 x 4
```
<!-- /example -->

### Example 6

Calls that are refused.

<!-- example: NodeV/reference/geometry/rotate_6.cpp -->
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
  attempt([] { (void)insight::rotate(numbers(), 30.0, {.mode = insight::InterpolationMode::Bicubic}); });
  attempt([] { (void)insight::rotate(numbers(), 30.0, {.fill = {1.0, 2.0}}); });
}
```

Output

```text
insight::rotate: the mode is Nearest or Bilinear
insight::rotate: fill is one value, or one per channel
```
<!-- /example -->

## See Also

- [`WarpOptions`](WarpOptions.md)
- [`affine`](affine.md)
- [`random rotate`](../random/rotate.md)
