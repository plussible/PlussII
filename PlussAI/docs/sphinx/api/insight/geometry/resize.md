<!-- pluss-hand-authored -->

# `pluss::ai::insight::resize`

Changes the size of a picture.

## Signature

```cpp
pluss::Series pluss::ai::insight::resize(
    const pluss::Series& image, std::array<std::int64_t, 2> size,
    pluss::ai::insight::ResizeOptions options = {});
pluss::Series pluss::ai::insight::resize(
    const pluss::Series& image, std::int64_t size,
    pluss::ai::insight::ResizeOptions options = {},
    std::optional<std::int64_t> max_size = std::nullopt);
pluss::ai::insight::Boxes pluss::ai::insight::resize(
    const pluss::ai::insight::Boxes& boxes, std::array<std::int64_t, 2> size,
    pluss::ai::insight::ResizeOptions options = {});
pluss::ai::insight::Boxes pluss::ai::insight::resize(
    const pluss::ai::insight::Boxes& boxes, std::int64_t size,
    pluss::ai::insight::ResizeOptions options = {},
    std::optional<std::int64_t> max_size = std::nullopt);
```

## What It Does

Four overloads, two for pictures and two for [`Boxes`](Boxes.md).

With `{height, width}` the picture gets exactly that size, whatever its shape was. With a single number the **shorter** edge becomes that long and the aspect ratio is kept; `max_size` then holds the longer edge to at most that value, shrinking both edges when needed. How new values are found is chosen by `options`; the pictures can be of any type and any number of leading dimensions, since only the last two change.

The `Boxes` overloads give the boxes that match the resized picture: every coordinate is scaled by the same factors, and the result carries the new picture size.

## Parameters

`const pluss::Series& image`
: `[..., channels, height, width]`.

`std::array<std::int64_t, 2> size`
: The wanted `{height, width}`, both positive.

`std::int64_t size`
: The wanted length of the shorter edge, positive.

`pluss::ai::insight::ResizeOptions options`
: Mode and antialias. See [`ResizeOptions`](ResizeOptions.md).

`std::optional<std::int64_t> max_size`
: With the one-number form, the most the longer edge may be. It must exceed `size`.

`const pluss::ai::insight::Boxes& boxes`
: Boxes with their picture's size.

## Returns

The resized picture, or the matching `Boxes`.

## Errors

A `pluss::Error` when a size is not positive, `max_size` is not larger than `size`, or `image` has fewer than two dimensions.

## Practical Examples

### Example 1

Shrink and enlarge to a size.

<!-- example: NodeV/reference/geometry/resize_1.cpp -->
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
  // Shrink the 4 x 6 picture to 2 x 3, and enlarge it to 8 x 12.
  std::cout << shape(insight::resize(numbers(), {2, 3})) << " " << values(insight::resize(numbers(), {2, 3})) << "\n";
  std::cout << shape(insight::resize(numbers(), {8, 12})) << "\n";
}
```

Output

```text
[1, 2, 3] 5 7 9 14 16 18
[1, 8, 12]
```
<!-- /example -->

### Example 2

A shorter edge.

<!-- example: NodeV/reference/geometry/resize_2.cpp -->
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
  // One number: the shorter edge becomes that long and the shape is kept.
  std::cout << shape(insight::resize(numbers(), 2)) << "\n";
  std::cout << shape(insight::resize(numbers(), 8)) << "\n";
}
```

Output

```text
[1, 2, 3]
[1, 8, 12]
```
<!-- /example -->

### Example 3

`max_size`.

<!-- example: NodeV/reference/geometry/resize_3.cpp -->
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
  // max_size holds the longer edge to at most that, shrinking the shorter one with it.
  std::cout << "no limit " << shape(insight::resize(numbers(), 8)) << "\n";
  std::cout << "max 9    " << shape(insight::resize(numbers(), 8, {}, 9)) << "\n";
}
```

Output

```text
no limit [1, 8, 12]
max 9    [1, 6, 9]
```
<!-- /example -->

### Example 4

Modes and antialias.

<!-- example: NodeV/reference/geometry/resize_4.cpp -->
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
  // The mode and antialias toggle, on the same shrink.
  const auto nearest = insight::resize(numbers(), {2, 3}, {.mode = insight::InterpolationMode::Nearest});
  const auto exact = insight::resize(numbers(), {2, 3}, {.mode = insight::InterpolationMode::NearestExact});
  const auto cubic = insight::resize(numbers(), {2, 3}, {.mode = insight::InterpolationMode::Bicubic});
  const auto plain = insight::resize(numbers(), {2, 3}, {.antialias = false});
  std::cout << "Nearest      " << values(nearest) << "\nNearestExact " << values(exact) << "\nBicubic      " << values(cubic)
            << "\nno antialias " << values(plain) << "\n";
}
```

Output

```text
Nearest      0 2 4 12 14 16
NearestExact 7 9 11 19 21 23
Bicubic      5 7 8 15 17 18
no antialias 4 6 8 16 18 20
```
<!-- /example -->

### Example 5

A batch of float pictures.

<!-- example: NodeV/reference/geometry/resize_5.cpp -->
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
  // A batch and a float picture: only the last two dimensions change.
  const auto batch = insight::to_dtype(numbers(), pluss::ScalarType::Float32, true).unsqueeze(0);
  const auto out = insight::resize(batch, {2, 3});
  std::cout << shape(out) << " " << (out.scalar_type() == pluss::ScalarType::Float32) << "\n";
}
```

Output

```text
[1, 1, 2, 3] 1
```
<!-- /example -->

### Example 6

Boxes.

<!-- example: NodeV/reference/geometry/resize_6.cpp -->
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
  // Boxes follow: the picture goes from 4 x 6 to 8 x 12, so every coordinate doubles.
  std::cout << show_boxes(boxes_of()) << "\n";
  std::cout << show_boxes(insight::resize(boxes_of(), {8, 12})) << "\n";
  std::cout << show_boxes(insight::resize(boxes_of(), 8)) << "\n";
}
```

Output

```text
1 1 4 3 in 4 x 6
2 2 8 6 in 8 x 12
2 2 8 6 in 8 x 12
```
<!-- /example -->

### Example 7

Calls that are refused.

<!-- example: NodeV/reference/geometry/resize_7.cpp -->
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
  attempt([] { (void)insight::resize(numbers(), {0, 3}); });
  attempt([] { (void)insight::resize(numbers(), 0); });
  attempt([] { (void)insight::resize(numbers(), 8, {}, 4); });
  attempt([] { (void)insight::resize(pluss::make_series({1.0f, 2.0f}), {1, 1}); });
}
```

Output

```text
insight::resize: the output size must be positive
insight::resize: the output size must be positive
insight::resize: max_size must be greater than the size of the shorter edge
insight::resize: expected an image shaped [..., channels, height, width]
```
<!-- /example -->

## See Also

- [`ResizeOptions`](ResizeOptions.md)
- [`InterpolationMode`](InterpolationMode.md)
- [`resized_crop`](resized_crop.md)
- [`Boxes`](Boxes.md)
