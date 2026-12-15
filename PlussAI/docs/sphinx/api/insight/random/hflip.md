<!-- pluss-hand-authored -->

# `pluss::ai::insight::random::hflip`

Mirrors a picture left to right with some probability.

## Signature

```cpp
pluss::Series pluss::ai::insight::random::hflip(
    const pluss::Series& image, double probability = 0.5, std::uint64_t seed = 0);
pluss::ai::insight::Boxes pluss::ai::insight::random::hflip(
    const pluss::ai::insight::Boxes& boxes, double probability = 0.5, std::uint64_t seed = 0);
```

## What It Does

With the given probability the picture is mirrored left to right, as [`hflip`](../geometry/hflip.md) does; otherwise it is returned as it is. The `Boxes` form takes the same decision when it is given the same seed.

A `seed` of 0 (the default) draws from pluss's own sequence, so a program that calls `pluss::rng_seed` once at the start draws the same values on every run. A seed of your own, not 0, fixes that one call: the same seed makes the same draw, which is how a picture and its mask or boxes are changed alike. One draw applies to everything passed in, so give pictures one at a time to vary them.

## Parameters

`const pluss::Series& image`
: `[..., channels, height, width]`.

`double probability`
: 0 to 1. 0 never flips, 1 always does.

`std::uint64_t seed`
: 0 for pluss's own sequence, or a seed of your own.

`const pluss::ai::insight::Boxes& boxes`
: Boxes with their picture's size.

## Returns

The picture, mirrored or not, or the matching boxes.

## Errors

A `pluss::Error` when `probability` is outside 0 to 1.

## Practical Examples

### Example 1

Which seeds flip.

<!-- example: NodeV/reference/random/hflip_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <cstdint>
#include <iostream>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

int main() {
  // Which seeds flip the picture, with the default probability of 0.5.
  for (std::uint64_t seed = 1; seed <= 8; ++seed) {
    std::cout << "seed " << seed << ": " << !insight::random::hflip(numbers(), 0.5, seed).equal(numbers()) << "\n";
  }
}
```

Output

```text
seed 1: 1
seed 2: 0
seed 3: 0
seed 4: 0
seed 5: 0
seed 6: 0
seed 7: 0
seed 8: 1
```
<!-- /example -->

### Example 2

The two extremes.

<!-- example: NodeV/reference/random/hflip_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <cstdint>
#include <iostream>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

int main() {
  // probability 0 never flips and 1 always does.
  int never = 0, always = 0;
  for (std::uint64_t seed = 1; seed <= 20; ++seed) {
    never += !insight::random::hflip(numbers(), 0.0, seed).equal(numbers());
    always += !insight::random::hflip(numbers(), 1.0, seed).equal(numbers());
  }
  std::cout << "of 20 draws: " << never << " flipped at 0, " << always << " at 1\n";
}
```

Output

```text
of 20 draws: 0 flipped at 0, 20 at 1
```
<!-- /example -->

### Example 3

A picture and its boxes.

<!-- example: NodeV/reference/random/hflip_3.cpp -->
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

// The boxes as corner values, with the size of the picture they belong to.
std::string show_boxes(const insight::Boxes& b) {
  return pluss::tils::OutputEngine::join(b.xyxy.to(pluss::ScalarType::Float32).flatten().items<float>(), " ") + " in " +
         std::to_string(b.height) + " x " + std::to_string(b.width);
}

int main() {
  // A picture and its boxes with one seed are flipped together or not at all.
  const insight::Boxes top_left{pluss::make_series({0.0f, 0.0f, 2.0f, 1.0f}).reshape({1, 4}), 4, 6};
  for (const std::uint64_t seed : {1, 2, 3, 4}) {
    const bool flipped = !insight::random::hflip(numbers(), 0.5, seed).equal(numbers());
    std::cout << "seed " << seed << ": picture flipped " << flipped << ", " << show_boxes(insight::random::hflip(top_left, 0.5, seed)) << "\n";
  }
}
```

Output

```text
seed 1: picture flipped 1, 4 0 6 1 in 4 x 6
seed 2: picture flipped 0, 0 0 2 1 in 4 x 6
seed 3: picture flipped 0, 0 0 2 1 in 4 x 6
seed 4: picture flipped 0, 0 0 2 1 in 4 x 6
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/random/hflip_4.cpp -->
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
  attempt([] { (void)insight::random::hflip(numbers(), 1.5); });
  attempt([] { (void)insight::random::hflip(numbers(), -0.1); });
}
```

Output

```text
insight::random::hflip: not a probability
insight::random::hflip: not a probability
```
<!-- /example -->

## See Also

- [`hflip`](../geometry/hflip.md)
- [`Boxes`](../geometry/Boxes.md)
