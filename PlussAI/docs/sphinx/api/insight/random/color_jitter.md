<!-- pluss-hand-authored -->

# `pluss::ai::insight::random::color_jitter`

Changes brightness, contrast, saturation and hue by random amounts.

## Signature

```cpp
pluss::Series pluss::ai::insight::random::color_jitter(
    const pluss::Series& image, const pluss::ai::insight::Jitter& jitter,
    std::uint64_t seed = 0);
```

## What It Does

Draws a factor for each of the four colour adjustments from the ranges of `jitter` and applies them in a random order, using [`adjust_brightness`](../color/adjust_brightness.md), [`adjust_contrast`](../color/adjust_contrast.md), [`adjust_saturation`](../color/adjust_saturation.md) and [`adjust_hue`](../color/adjust_hue.md). A quality whose amount is 0 is left alone.

A `seed` of 0 (the default) draws from pluss's own sequence, so a program that calls `pluss::rng_seed` once at the start draws the same values on every run. A seed of your own, not 0, fixes that one call: the same seed makes the same draw, which is how a picture and its mask or boxes are changed alike. One draw applies to everything passed in, so give pictures one at a time to vary them.

## Parameters

`const pluss::Series& image`
: 1 or 3 channels, `[channels, height, width]` or a batch.

`const pluss::ai::insight::Jitter& jitter`
: How much each quality may change. See [`Jitter`](Jitter.md).

`std::uint64_t seed`
: 0 for pluss's own sequence, or a seed of your own.

## Returns

A new Series with the shape and type of `image`.

## Errors

A `pluss::Error` when an amount is negative or `hue` is above 0.5.

## Practical Examples

### Example 1

Random colours.

<!-- example: NodeV/reference/random/color_jitter_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Different draws for different seeds.
  for (const std::uint64_t seed : {1, 2, 3}) {
    std::cout << values(insight::random::color_jitter(pixels(), {.brightness = 0.4, .contrast = 0.4, .saturation = 0.4, .hue = 0.1}, seed)) << "\n";
  }
}
```

Output

```text
143 104 126 42 58 155
200 47 86 82 87 178
199 8 45 37 22 240
```
<!-- /example -->

### Example 2

The same seed.

<!-- example: NodeV/reference/random/color_jitter_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

int main() {
  // The same seed gives the same result, so a picture can be repeated exactly.
  const insight::Jitter jitter{.brightness = 0.4, .contrast = 0.4};
  const auto a = insight::random::color_jitter(pixels(), jitter, 11);
  const auto b = insight::random::color_jitter(pixels(), jitter, 11);
  std::cout << a.equal(b) << "\n";
}
```

Output

```text
1
```
<!-- /example -->

### Example 3

A random order.

<!-- example: NodeV/reference/random/color_jitter_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // The four adjustments are applied in a random order, so the result can differ from one fixed order.
  const insight::Jitter jitter{.brightness = 0.5, .contrast = 0.5, .saturation = 0.5, .hue = 0.0};
  std::cout << values(insight::random::color_jitter(pixels(), jitter, 21)) << "\n";
  const auto chain = insight::adjust_saturation(insight::adjust_contrast(insight::adjust_brightness(pixels(), 1.3), 1.3), 1.3);
  std::cout << values(chain) << "\n";
}
```

Output

```text
194 33 92 23 47 216
255 13 111 0 1 255
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/random/color_jitter_4.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt([] { (void)insight::random::color_jitter(pixels(), {.brightness = -0.1}); });
  attempt([] { (void)insight::random::color_jitter(pixels(), {.hue = 0.8}); });
}
```

Output

```text
insight::random::color_jitter: amounts must not be negative, and hue at most 0.5
insight::random::color_jitter: amounts must not be negative, and hue at most 0.5
```
<!-- /example -->

## See Also

- [`Jitter`](Jitter.md)
- [`adjust_brightness`](../color/adjust_brightness.md)
