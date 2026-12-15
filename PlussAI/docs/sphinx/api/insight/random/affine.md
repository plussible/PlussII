<!-- pluss-hand-authored -->

# `pluss::ai::insight::random::affine`

Turns, moves, scales and shears a picture by random amounts.

## Signature

```cpp
pluss::Series pluss::ai::insight::random::affine(
    const pluss::Series& image, const pluss::ai::insight::AffineRange& range,
    const pluss::ai::insight::WarpOptions& options = {}, std::uint64_t seed = 0);
pluss::ai::insight::Boxes pluss::ai::insight::random::affine(
    const pluss::ai::insight::Boxes& boxes, const pluss::ai::insight::AffineRange& range,
    const pluss::ai::insight::WarpOptions& options = {}, std::uint64_t seed = 0);
```

## What It Does

Draws every quantity of [`affine`](../geometry/affine.md), the angle, the move, the scale and the shear, from `range` and applies them in one step. The `Boxes` form follows the same draw when it is given the same seed.

A `seed` of 0 (the default) draws from pluss's own sequence, so a program that calls `pluss::rng_seed` once at the start draws the same values on every run. A seed of your own, not 0, fixes that one call: the same seed makes the same draw, which is how a picture and its mask or boxes are changed alike. One draw applies to everything passed in, so give pictures one at a time to vary them.

## Parameters

`const pluss::Series& image`
: `[..., channels, height, width]`.

`const pluss::ai::insight::AffineRange& range`
: The ranges. See [`AffineRange`](AffineRange.md).

`const pluss::ai::insight::WarpOptions& options`
: Mode, fill and centre.

`std::uint64_t seed`
: 0 for pluss's own sequence, or a seed of your own.

`const pluss::ai::insight::Boxes& boxes`
: Boxes with their picture's size.

## Returns

The warped picture, or the matching boxes.

## Errors

A `pluss::Error` when a range is negative or a scale is not positive.

## Practical Examples

### Example 1

Random warps.

<!-- example: NodeV/reference/random/affine_1.cpp -->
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

int main() {
  const auto image = numbers();
  for (const std::uint64_t seed : {1, 2, 3}) {
    std::cout << values(insight::random::affine(image, {.degrees = 20.0, .translate = {0.2, 0.2}, .scale = {0.8, 1.2}, .shear = 10.0}, {}, seed)) << "\n";
  }
}
```

Output

```text
0 2 4 5 0 0 1 8 9 10 0 0 13 14 15 22 23 0 18 19 21 0 0 0
0 6 7 2 3 4 0 12 7 8 9 10 18 18 13 14 15 16 0 19 19 20 21 16
1 2 3 4 5 0 7 8 9 10 11 0 13 14 15 16 17 0 19 20 21 22 23 0
```
<!-- /example -->

### Example 2

An empty range.

<!-- example: NodeV/reference/random/affine_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

int main() {
  // No range, no change.
  std::cout << insight::random::affine(numbers(), {}, {}, 9).equal(numbers()) << "\n";
}
```

Output

```text
1
```
<!-- /example -->

### Example 3

Boxes.

<!-- example: NodeV/reference/random/affine_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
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
  const insight::Boxes boxes = boxes_of();
  for (const std::uint64_t seed : {1, 2, 3}) {
    std::cout << show_boxes(insight::random::affine(boxes, {.translate = {0.3, 0.3}, .scale = {0.8, 1.2}}, {}, seed)) << "\n";
  }
}
```

Output

```text
0.03902805 0.019514024 2.980486 1.9804859 in 4 x 6
1.7729437 1.8864719 5.1135283 4 in 4 x 6
0.9278071 0 4.0360966 2.0360966 in 4 x 6
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/random/affine_4.cpp -->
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
  attempt([] { (void)insight::random::affine(numbers(), {.degrees = -5.0}); });
  attempt([] { (void)insight::random::affine(numbers(), {.scale = {0.0, 1.0}}); });
}
```

Output

```text
insight::random::affine: amounts must not be negative, and scale is a positive range
insight::random::affine: amounts must not be negative, and scale is a positive range
```
<!-- /example -->

## See Also

- [`AffineRange`](AffineRange.md)
- [`affine`](../geometry/affine.md)
- [`Boxes`](../geometry/Boxes.md)
