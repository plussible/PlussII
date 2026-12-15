<!-- pluss-hand-authored -->

# `pluss::ai::insight::random::resized_crop`

Cuts a window of random area and shape and resizes it.

## Signature

```cpp
pluss::Series pluss::ai::insight::random::resized_crop(
    const pluss::Series& image, std::array<std::int64_t, 2> size,
    const pluss::ai::insight::CropRange& range = {},
    pluss::ai::insight::ResizeOptions options = {}, std::uint64_t seed = 0);
pluss::ai::insight::Boxes pluss::ai::insight::random::resized_crop(
    const pluss::ai::insight::Boxes& boxes, std::array<std::int64_t, 2> size,
    const pluss::ai::insight::CropRange& range = {},
    pluss::ai::insight::ResizeOptions options = {}, std::uint64_t seed = 0);
```

## What It Does

Draws a window whose area is a share of the picture's area and whose shape is a width-to-height ratio, both from `range`, and resizes it to `size`. It is the standard training crop for classification: the model sees the object large or small, whole or in part. The `Boxes` form follows the same draw when it is given the same seed.

A `seed` of 0 (the default) draws from pluss's own sequence, so a program that calls `pluss::rng_seed` once at the start draws the same values on every run. A seed of your own, not 0, fixes that one call: the same seed makes the same draw, which is how a picture and its mask or boxes are changed alike. One draw applies to everything passed in, so give pictures one at a time to vary them.

## Parameters

`const pluss::Series& image`
: `[..., channels, height, width]`.

`std::array<std::int64_t, 2> size`
: `{height, width}` of the result.

`const pluss::ai::insight::CropRange& range`
: Area share and shape. See [`CropRange`](CropRange.md).

`pluss::ai::insight::ResizeOptions options`
: How the window is resized.

`std::uint64_t seed`
: 0 for pluss's own sequence, or a seed of your own.

`const pluss::ai::insight::Boxes& boxes`
: Boxes with their picture's size.

## Returns

The resized window, or the matching boxes.

## Errors

A `pluss::Error` when `size` is not positive or a range is empty or not positive.

## Practical Examples

### Example 1

Random windows.

<!-- example: NodeV/reference/random/resized_crop_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // A window of random area and shape, resized to 8 x 8.
  const auto image = pluss::series::zeros({3, 64, 64}, pluss::ScalarType::UInt8);
  for (const std::uint64_t seed : {1, 2, 3}) {
    std::cout << shape(insight::random::resized_crop(image, {8, 8}, {}, {}, seed)) << "\n";
  }
}
```

Output

```text
[3, 8, 8]
[3, 8, 8]
[3, 8, 8]
```
<!-- /example -->

### Example 2

The window, seen through boxes.

<!-- example: NodeV/reference/random/resized_crop_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The boxes as corner values, with the size of the picture they belong to.
std::string show_boxes(const insight::Boxes& b) {
  return pluss::tils::OutputEngine::join(b.xyxy.to(pluss::ScalarType::Float32).flatten().items<float>(), " ") + " in " +
         std::to_string(b.height) + " x " + std::to_string(b.width);
}

int main() {
  // A box in the middle of a 64 x 64 picture, as the boxes see the same random window.
  const insight::Boxes whole{pluss::make_series({24.0f, 24.0f, 40.0f, 40.0f}).reshape({1, 4}), 64, 64};
  for (const std::uint64_t seed : {1, 2, 3}) {
    std::cout << show_boxes(insight::random::resized_crop(whole, {32, 32}, {}, {}, seed)) << "\n";
  }
}
```

Output

```text
29.538464 10 32 26 in 32 x 32
21 15.2 32 28 in 32 x 32
12.8 10.666667 24.177778 20.148148 in 32 x 32
```
<!-- /example -->

### Example 3

Ranges and options.

<!-- example: NodeV/reference/random/resized_crop_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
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

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // The range of areas and shapes, and the resize options.
  const auto image = numbers();
  const auto out = insight::random::resized_crop(image, {4, 6}, {.scale = {0.3, 0.6}, .ratio = {1.0, 1.5}},
                                                  {.mode = insight::InterpolationMode::Nearest}, 2);
  std::cout << shape(out) << "\n" << values(out) << "\n";
}
```

Output

```text
[1, 4, 6]
8 8 9 10 10 11 8 8 9 10 10 11 14 14 15 16 16 17 20 20 21 22 22 23
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/random/resized_crop_4.cpp -->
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
  attempt([] { (void)insight::random::resized_crop(numbers(), {0, 6}); });
  attempt([] { (void)insight::random::resized_crop(numbers(), {4, 6}, {.scale = {0.9, 0.1}}); });
  attempt([] { (void)insight::random::resized_crop(numbers(), {4, 6}, {.ratio = {-1.0, 1.0}}); });
}
```

Output

```text
insight::resize: the output size must be positive
insight::random::resized_crop: scale and ratio are positive ranges
insight::random::resized_crop: scale and ratio are positive ranges
```
<!-- /example -->

## See Also

- [`CropRange`](CropRange.md)
- [`resized_crop`](../geometry/resized_crop.md)
- [`Boxes`](../geometry/Boxes.md)
