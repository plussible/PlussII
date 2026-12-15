<!-- pluss-hand-authored -->

# `pluss::ai::insight::center_crop`

Cuts a window from the middle of a picture.

## Signature

```cpp
pluss::Series pluss::ai::insight::center_crop(
    const pluss::Series& image, std::array<std::int64_t, 2> size);
pluss::ai::insight::Boxes pluss::ai::insight::center_crop(
    const pluss::ai::insight::Boxes& boxes, std::array<std::int64_t, 2> size);
```

## What It Does

Returns the window of `{height, width}` at the centre of the picture. If the picture is smaller than the window, it is placed in the middle of zeros. Use it to give pictures of different sizes one size after a resize of the shorter edge.

## Parameters

`const pluss::Series& image`
: `[..., channels, height, width]`.

`std::array<std::int64_t, 2> size`
: `{height, width}` of the window, both positive.

`const pluss::ai::insight::Boxes& boxes`
: Boxes with their picture's size.

## Returns

The window, or the boxes inside it.

## Errors

A `pluss::Error` when a size is not positive.

## Practical Examples

### Example 1

The middle of a picture.

<!-- example: NodeV/reference/geometry/center_crop_1.cpp -->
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
  // The 2 x 4 window in the middle of the 4 x 6 picture.
  const auto out = insight::center_crop(numbers(), {2, 4});
  std::cout << shape(out) << " " << values(out) << "\n";
}
```

Output

```text
[1, 2, 4] 7 8 9 10 13 14 15 16
```
<!-- /example -->

### Example 2

A window larger than the picture.

<!-- example: NodeV/reference/geometry/center_crop_2.cpp -->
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
  // Larger than the picture: zeros around it.
  const auto out = insight::center_crop(numbers().slice(1, 0, 2).slice(2, 0, 2), {4, 4});
  std::cout << shape(out) << " " << values(out) << "\n";
}
```

Output

```text
[1, 4, 4] 0 0 0 0 0 0 1 0 0 6 7 0 0 0 0 0
```
<!-- /example -->

### Example 3

Boxes.

<!-- example: NodeV/reference/geometry/center_crop_3.cpp -->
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
  std::cout << show_boxes(insight::center_crop(boxes_of(), {2, 4})) << "\n";
}
```

Output

```text
1 1 4 3 in 4 x 6
0 0 3 2 in 2 x 4
```
<!-- /example -->

### Example 4

A size that is refused.

<!-- example: NodeV/reference/geometry/center_crop_4.cpp -->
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
  attempt([] { (void)insight::center_crop(numbers(), {0, 4}); });
}
```

Output

```text
insight::crop: the window must be positive
```
<!-- /example -->

## See Also

- [`crop`](crop.md)
- [`resize`](resize.md)
