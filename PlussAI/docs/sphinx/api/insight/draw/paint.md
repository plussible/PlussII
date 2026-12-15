<!-- pluss-hand-authored -->

# `pluss::ai::insight::draw::paint`

Colours the pixels of a mask.

## Signature

```cpp
pluss::Series pluss::ai::insight::draw::paint(
    const pluss::Series& image, const pluss::Series& mask,
    const pluss::ai::insight::draw::Style& style = {});
```

## What It Does

Colours every pixel where `mask` is true. All the other shapes are made this way, so a shape that is not offered here can be drawn by building its mask and passing it to `paint`. The style's `width` does not apply: a mask is always filled.

## Parameters

`const pluss::Series& image`
: `[channels, height, width]`, any type. It is not changed.

`const pluss::Series& mask`
: `[height, width]`, `Bool`, the size of the picture.

`const pluss::ai::insight::draw::Style& style`
: Colour, outline width and opacity. See [`Style`](Style.md).

## Returns

A new Series with the shape and type of `image`.

## Errors

A `pluss::Error` when `image` is not three-dimensional, `mask` is not a `Bool` Series of the picture's height and width, `opacity` is outside 0 to 1, or `color` has a number of values that is not 1 or the number of channels.

## Practical Examples

### Example 1

A mask of numbers.

<!-- example: NodeV/reference/draw/paint_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iomanip>
#include <iostream>
#include <sstream>

namespace insight = pluss::ai::insight;

// Channel `channel` of a picture as rows of numbers.
std::string rows(const pluss::Series& image, std::int64_t channel = 0) {
  const auto plane = image.select(0, channel).to(pluss::ScalarType::Float32).contiguous();
  const auto v = plane.flatten().items<float>();
  std::ostringstream out;
  for (std::int64_t r = 0; r < plane.size(0); ++r) {
    for (std::int64_t c = 0; c < plane.size(1); ++c) out << std::setw(4) << static_cast<int>(v[r * plane.size(1) + c]);
    out << "\n";
  }
  return out.str();
}

int main() {
  // The mask says which pixels; the style says what colour. Here the pixels whose number is below 10.
  const auto canvas = pluss::series::zeros({1, 4, 6}, pluss::ScalarType::UInt8);
  const auto mask = pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({4, 6}).lt(10.0);
  std::cout << rows(insight::draw::paint(canvas, mask));
}
```

Output

```text
 255 255 255 255 255 255
 255 255 255 255   0   0
   0   0   0   0   0   0
   0   0   0   0   0   0
```
<!-- /example -->

### Example 2

Pixels chosen by their value.

<!-- example: NodeV/reference/draw/paint_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iomanip>
#include <iostream>
#include <sstream>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

// Channel `channel` of a picture as rows of numbers.
std::string rows(const pluss::Series& image, std::int64_t channel = 0) {
  const auto plane = image.select(0, channel).to(pluss::ScalarType::Float32).contiguous();
  const auto v = plane.flatten().items<float>();
  std::ostringstream out;
  for (std::int64_t r = 0; r < plane.size(0); ++r) {
    for (std::int64_t c = 0; c < plane.size(1); ++c) out << std::setw(4) << static_cast<int>(v[r * plane.size(1) + c]);
    out << "\n";
  }
  return out.str();
}

int main() {
  // Any shape is a mask away: the pixels of a picture that are brighter than 10.
  const auto mask = numbers().select(0, 0).gt(10.0);
  const auto out = insight::draw::paint(numbers(), mask, {.color = {0}});
  std::cout << rows(out);
}
```

Output

```text
   0   1   2   3   4   5
   6   7   8   9  10   0
   0   0   0   0   0   0
   0   0   0   0   0   0
```
<!-- /example -->

### Example 3

Opacity.

<!-- example: NodeV/reference/draw/paint_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iomanip>
#include <iostream>
#include <sstream>

namespace insight = pluss::ai::insight;

// Channel `channel` of a picture as rows of numbers.
std::string rows(const pluss::Series& image, std::int64_t channel = 0) {
  const auto plane = image.select(0, channel).to(pluss::ScalarType::Float32).contiguous();
  const auto v = plane.flatten().items<float>();
  std::ostringstream out;
  for (std::int64_t r = 0; r < plane.size(0); ++r) {
    for (std::int64_t c = 0; c < plane.size(1); ++c) out << std::setw(4) << static_cast<int>(v[r * plane.size(1) + c]);
    out << "\n";
  }
  return out.str();
}

int main() {
  // opacity mixes the colour with what is there: 200 over 100 at half opacity gives 150.
  const auto canvas = pluss::series::full({1, 2, 3}, 100.0, pluss::ScalarType::UInt8);
  const auto mask = pluss::series::zeros({2, 3}, pluss::ScalarType::Bool).logical_not();
  std::cout << rows(insight::draw::paint(canvas, mask, {.color = {200}, .opacity = 0.5}));
}
```

Output

```text
 150 150 150
 150 150 150
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/draw/paint_4.cpp -->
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
  const auto canvas = pluss::series::zeros({1, 4, 6}, pluss::ScalarType::UInt8);
  attempt([&] { (void)insight::draw::paint(canvas, pluss::series::zeros({3, 3}, pluss::ScalarType::Bool)); });
  attempt([&] { (void)insight::draw::paint(canvas, pluss::series::zeros({4, 6}, pluss::ScalarType::UInt8)); });
  attempt([&] { (void)insight::draw::paint(canvas, pluss::series::zeros({4, 6}, pluss::ScalarType::Bool), {.opacity = 2.0}); });
  attempt([&] { (void)insight::draw::paint(canvas, pluss::series::zeros({4, 6}, pluss::ScalarType::Bool), {.color = {1, 2}}); });
}
```

Output

```text
insight::draw::paint: the mask must be [height, width] of the image
insight::draw::paint: expected a Bool mask
insight::draw::paint: opacity must be between 0 and 1
insight::draw::paint: give one colour value or one per channel
```
<!-- /example -->

## See Also

- [`Style`](Style.md)
- [`draw::paint`](paint.md)
- [`draw::masks`](masks.md)
