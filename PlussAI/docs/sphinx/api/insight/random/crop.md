<!-- pluss-hand-authored -->

# `pluss::ai::insight::random::crop`

Cuts a window of a given size at a random place.

## Signature

```cpp
pluss::Series pluss::ai::insight::random::crop(
    const pluss::Series& image, std::array<std::int64_t, 2> size, std::uint64_t seed = 0);
pluss::ai::insight::Boxes pluss::ai::insight::random::crop(
    const pluss::ai::insight::Boxes& boxes, std::array<std::int64_t, 2> size, std::uint64_t seed = 0);
```

## What It Does

Cuts a window of `{height, width}` at a place drawn at random, always inside the picture. It is the usual way to give training pictures one size while showing the model a different part each time. The `Boxes` form moves the boxes with the same draw when it is given the same seed.

A `seed` of 0 (the default) draws from pluss's own sequence, so a program that calls `pluss::rng_seed` once at the start draws the same values on every run. A seed of your own, not 0, fixes that one call: the same seed makes the same draw, which is how a picture and its mask or boxes are changed alike. One draw applies to everything passed in, so give pictures one at a time to vary them.

## Parameters

`const pluss::Series& image`
: `[..., channels, height, width]`, at least as large as the window.

`std::array<std::int64_t, 2> size`
: `{height, width}` of the window.

`std::uint64_t seed`
: 0 for pluss's own sequence, or a seed of your own.

`const pluss::ai::insight::Boxes& boxes`
: Boxes with their picture's size.

## Returns

The window, or the boxes inside it.

## Errors

A `pluss::Error` when the window is not positive or larger than the picture.

## Practical Examples

### Example 1

Seeds and windows.

<!-- example: NodeV/reference/random/crop_1.cpp -->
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
  // A different window for each seed; the same seed gives the same window.
  for (const std::uint64_t seed : {1, 2, 3, 1}) {
    std::cout << "seed " << seed << ": " << values(insight::random::crop(numbers(), {2, 3}, seed)) << "\n";
  }
}
```

Output

```text
seed 1: 0 1 2 6 7 8
seed 2: 15 16 17 21 22 23
seed 3: 6 7 8 12 13 14
seed 1: 0 1 2 6 7 8
```
<!-- /example -->

### Example 2

Seeding the whole program.

<!-- example: NodeV/reference/random/crop_2.cpp -->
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
  // With seed 0, pluss's own sequence is used: seeding it once makes the whole program repeatable.
  pluss::rng_seed(7);
  const auto first = insight::random::crop(numbers(), {2, 3});
  pluss::rng_seed(7);
  const auto again = insight::random::crop(numbers(), {2, 3});
  std::cout << values(first) << "\n" << first.equal(again) << "\n";
}
```

Output

```text
9 10 11 15 16 17
1
```
<!-- /example -->

### Example 3

A picture and its boxes.

<!-- example: NodeV/reference/random/crop_3.cpp -->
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

// The boxes of a picture of 4 x 6 pixels: one from (1, 1) to (4, 3).
insight::Boxes boxes_of() {
  return insight::Boxes{pluss::make_series({1.0f, 1.0f, 4.0f, 3.0f}).reshape({1, 4}), 4, 6};
}

// The boxes as corner values, with the size of the picture they belong to.
std::string show_boxes(const insight::Boxes& b) {
  return pluss::tils::OutputEngine::join(b.xyxy.to(pluss::ScalarType::Float32).flatten().items<float>(), " ") + " in " +
         std::to_string(b.height) + " x " + std::to_string(b.width);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // A picture and its boxes, with one seed: the box stays on the same part of the picture.
  const insight::Boxes boxes = boxes_of();
  for (const std::uint64_t seed : {1, 2, 3}) {
    std::cout << values(insight::random::crop(numbers(), {2, 4}, seed)) << " | " << show_boxes(insight::random::crop(boxes, {2, 4}, seed)) << "\n";
  }
}
```

Output

```text
0 1 2 3 6 7 8 9 | 1 1 4 2 in 2 x 4
14 15 16 17 20 21 22 23 | 0 0 2 1 in 2 x 4
6 7 8 9 12 13 14 15 | 1 0 4 2 in 2 x 4
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/random/crop_4.cpp -->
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
  attempt([] { (void)insight::random::crop(numbers(), {5, 3}); });
  attempt([] { (void)insight::random::crop(numbers(), {0, 3}); });
}
```

Output

```text
insight::random::crop: the window must be positive and fit in the image
insight::random::crop: the window must be positive and fit in the image
```
<!-- /example -->

## See Also

- [`crop`](../geometry/crop.md)
- [`Boxes`](../geometry/Boxes.md)
