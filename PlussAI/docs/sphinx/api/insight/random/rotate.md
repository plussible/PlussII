<!-- pluss-hand-authored -->

# `pluss::ai::insight::random::rotate`

Turns a picture by a random angle.

## Signature

```cpp
pluss::Series pluss::ai::insight::random::rotate(
    const pluss::Series& image, double degrees,
    const pluss::ai::insight::WarpOptions& options = {}, std::uint64_t seed = 0);
pluss::ai::insight::Boxes pluss::ai::insight::random::rotate(
    const pluss::ai::insight::Boxes& boxes, double degrees,
    const pluss::ai::insight::WarpOptions& options = {}, std::uint64_t seed = 0);
```

## What It Does

Draws an angle between `-degrees` and `degrees` and turns the picture by it, as [`rotate`](../geometry/rotate.md) does. The `Boxes` form follows the same draw when it is given the same seed.

A `seed` of 0 (the default) draws from pluss's own sequence, so a program that calls `pluss::rng_seed` once at the start draws the same values on every run. A seed of your own, not 0, fixes that one call: the same seed makes the same draw, which is how a picture and its mask or boxes are changed alike. One draw applies to everything passed in, so give pictures one at a time to vary them.

## Parameters

`const pluss::Series& image`
: `[..., channels, height, width]`.

`double degrees`
: The largest angle either way, 0 or more.

`const pluss::ai::insight::WarpOptions& options`
: Mode, expand, fill and centre.

`std::uint64_t seed`
: 0 for pluss's own sequence, or a seed of your own.

`const pluss::ai::insight::Boxes& boxes`
: Boxes with their picture's size.

## Returns

The turned picture, or the matching boxes.

## Errors

A `pluss::Error` when `degrees` is negative.

## Practical Examples

### Example 1

Random angles.

<!-- example: NodeV/reference/random/rotate_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // An angle between -45 and 45 degrees for each seed.
  const auto image = pluss::series::full({1, 5, 5}, 100.0, pluss::ScalarType::UInt8);
  for (const std::uint64_t seed : {1, 2, 3}) {
    std::cout << "seed " << seed << ": " << values(insight::random::rotate(image, 45.0, {}, seed)) << "\n";
  }
}
```

Output

```text
seed 1: 0 100 100 100 0 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100 0 100 100 100 0
seed 2: 0 100 100 100 0 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100 0 100 100 100 0
seed 3: 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100
```
<!-- /example -->

### Example 2

No turn, and a fill.

<!-- example: NodeV/reference/random/rotate_2.cpp -->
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
  // 0 degrees never turns; WarpOptions apply as for rotate.
  std::cout << insight::random::rotate(numbers(), 0.0, {}, 5).equal(numbers()) << "\n";
  const auto image = pluss::series::full({1, 5, 5}, 100.0, pluss::ScalarType::UInt8);
  std::cout << values(insight::random::rotate(image, 45.0, {.fill = {255.0}}, 2)) << "\n";
}
```

Output

```text
1
255 100 100 100 255 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100 255 100 100 100 255
```
<!-- /example -->

### Example 3

Boxes.

<!-- example: NodeV/reference/random/rotate_3.cpp -->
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
    std::cout << show_boxes(insight::random::rotate(boxes, 30.0, {}, seed)) << "\n";
  }
}
```

Output

```text
0.7711272 0.32444513 4.301476 3.301476 in 4 x 6
0.7658107 0.6778145 4.3221855 3.732367 in 4 x 6
0.9422853 0.94039226 4.0596075 3.1211085 in 4 x 6
```
<!-- /example -->

### Example 4

A call that is refused.

<!-- example: NodeV/reference/random/rotate_4.cpp -->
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
  attempt([] { (void)insight::random::rotate(numbers(), -10.0); });
}
```

Output

```text
insight::random::rotate: degrees must not be negative
```
<!-- /example -->

## See Also

- [`rotate`](../geometry/rotate.md)
- [`WarpOptions`](../geometry/WarpOptions.md)
- [`Boxes`](../geometry/Boxes.md)
