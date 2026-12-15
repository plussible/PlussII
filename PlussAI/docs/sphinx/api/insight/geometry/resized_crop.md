<!-- pluss-hand-authored -->

# `pluss::ai::insight::resized_crop`

Cuts a window and gives it a chosen size.

## Signature

```cpp
pluss::Series pluss::ai::insight::resized_crop(
    const pluss::Series& image, std::int64_t top, std::int64_t left,
    std::int64_t height, std::int64_t width, std::array<std::int64_t, 2> size,
    pluss::ai::insight::ResizeOptions options = {});
pluss::ai::insight::Boxes pluss::ai::insight::resized_crop(
    const pluss::ai::insight::Boxes& boxes, std::int64_t top, std::int64_t left,
    std::int64_t height, std::int64_t width, std::array<std::int64_t, 2> size,
    pluss::ai::insight::ResizeOptions options = {});
```

## What It Does

[`crop`](crop.md) followed by [`resize`](resize.md): the window at (`top`, `left`) of `height` x `width` pixels, resized to `size`. It is the cut that training augmentation makes most often, and one call saves building the window first.

## Parameters

`const pluss::Series& image`
: `[..., channels, height, width]`.

`std::int64_t top`, `std::int64_t left`, `std::int64_t height`, `std::int64_t width`
: The window, as for [`crop`](crop.md).

`std::array<std::int64_t, 2> size`
: The `{height, width}` of the result.

`pluss::ai::insight::ResizeOptions options`
: Mode and antialias.

`const pluss::ai::insight::Boxes& boxes`
: Boxes with their picture's size.

## Returns

The resized window, or the matching boxes.

## Errors

A `pluss::Error` when the window or the size is not positive.

## Practical Examples

### Example 1

Cut and enlarge.

<!-- example: NodeV/reference/geometry/resized_crop_1.cpp -->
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

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Cut the 2 x 3 window at row 1, column 2 and enlarge it to 4 x 6.
  const auto out = insight::resized_crop(numbers(), 1, 2, 2, 3, {4, 6});
  std::cout << shape(out) << "\n" << values(out.select(1, 0)) << "\n";
}
```

Output

```text
[1, 4, 6]
8 8 9 9 10 10
```
<!-- /example -->

### Example 2

The nearest mode.

<!-- example: NodeV/reference/geometry/resized_crop_2.cpp -->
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
  // The same cut with the nearest mode: every value is one of the old ones.
  const auto out = insight::resized_crop(numbers(), 1, 2, 2, 3, {4, 6}, {.mode = insight::InterpolationMode::Nearest});
  std::cout << values(out.select(1, 0)) << "\n";
}
```

Output

```text
8 8 9 9 10 10
```
<!-- /example -->

### Example 3

Boxes.

<!-- example: NodeV/reference/geometry/resized_crop_3.cpp -->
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
  std::cout << show_boxes(insight::resized_crop(boxes_of(), 0, 0, 2, 3, {4, 6})) << "\n";
}
```

Output

```text
2 2 6 4 in 4 x 6
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/geometry/resized_crop_4.cpp -->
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
  attempt([] { (void)insight::resized_crop(numbers(), 0, 0, 0, 3, {4, 6}); });
  attempt([] { (void)insight::resized_crop(numbers(), 0, 0, 2, 3, {0, 6}); });
}
```

Output

```text
insight::crop: the window must be positive
insight::resize: the output size must be positive
```
<!-- /example -->

## See Also

- [`crop`](crop.md)
- [`resize`](resize.md)
- [`random resized_crop`](../random/resized_crop.md)
