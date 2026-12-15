<!-- pluss-hand-authored -->

# `pluss::ai::insight::crop`

Cuts a window out of a picture.

## Signature

```cpp
pluss::Series pluss::ai::insight::crop(
    const pluss::Series& image, std::int64_t top, std::int64_t left,
    std::int64_t height, std::int64_t width);
pluss::ai::insight::Boxes pluss::ai::insight::crop(
    const pluss::ai::insight::Boxes& boxes, std::int64_t top, std::int64_t left,
    std::int64_t height, std::int64_t width);
```

## What It Does

Returns the window of `height` x `width` pixels whose top left corner is at (`top`, `left`). The window may reach past the picture; what lies outside is zero. The `Boxes` form moves the boxes into the window's coordinates and cuts them to it.

## Parameters

`const pluss::Series& image`
: `[..., channels, height, width]`.

`std::int64_t top`
: Row of the window's first pixel. May be negative.

`std::int64_t left`
: Column of the window's first pixel. May be negative.

`std::int64_t height`
: Window height, positive.

`std::int64_t width`
: Window width, positive.

`const pluss::ai::insight::Boxes& boxes`
: Boxes with their picture's size.

## Returns

The window, or the boxes inside it.

## Errors

A `pluss::Error` when `height` or `width` is not positive.

## Practical Examples

### Example 1

A window inside the picture.

<!-- example: NodeV/reference/geometry/crop_1.cpp -->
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
  // The window of 2 x 3 pixels whose top left corner is at row 1, column 2.
  const auto out = insight::crop(numbers(), 1, 2, 2, 3);
  std::cout << shape(out) << " " << values(out) << "\n";
}
```

Output

```text
[1, 2, 3] 8 9 10 14 15 16
```
<!-- /example -->

### Example 2

A window past the edge.

<!-- example: NodeV/reference/geometry/crop_2.cpp -->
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
  // Parts outside the picture are zero.
  const auto out = insight::crop(numbers(), 3, 4, 2, 4);
  std::cout << shape(out) << " " << values(out) << "\n";
}
```

Output

```text
[1, 2, 4] 22 23 0 0 0 0 0 0
```
<!-- /example -->

### Example 3

A batch.

<!-- example: NodeV/reference/geometry/crop_3.cpp -->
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
  // A batch is cropped picture by picture.
  const auto out = insight::crop(numbers().unsqueeze(0), 0, 0, 2, 2);
  std::cout << shape(out) << "\n";
}
```

Output

```text
[1, 1, 2, 2]
```
<!-- /example -->

### Example 4

Boxes.

<!-- example: NodeV/reference/geometry/crop_4.cpp -->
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
  // The boxes follow: they move with the new origin and are cut to the window.
  std::cout << show_boxes(boxes_of()) << "\n";
  std::cout << show_boxes(insight::crop(boxes_of(), 1, 2, 2, 3)) << "\n";
}
```

Output

```text
1 1 4 3 in 4 x 6
0 0 2 2 in 2 x 3
```
<!-- /example -->

### Example 5

Calls that are refused.

<!-- example: NodeV/reference/geometry/crop_5.cpp -->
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
  attempt([] { (void)insight::crop(numbers(), 0, 0, 0, 3); });
  attempt([] { (void)insight::crop(numbers(), 0, 0, 2, -1); });
}
```

Output

```text
insight::crop: the window must be positive
insight::crop: the window must be positive
```
<!-- /example -->

## See Also

- [`center_crop`](center_crop.md)
- [`resized_crop`](resized_crop.md)
- [`random crop`](../random/crop.md)
