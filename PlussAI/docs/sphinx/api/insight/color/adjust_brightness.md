<!-- pluss-hand-authored -->

# `pluss::ai::insight::adjust_brightness`

Makes an image lighter or darker.

## Signature

```cpp
pluss::Series pluss::ai::insight::adjust_brightness(
    const pluss::Series& image, double factor);
```

## What It Does

Multiplies every value by `factor`: below 1 darkens, above 1 lightens, 0 gives black.

The result keeps the type and is held to its range: 0 to 255 for `UInt8`, 0 to 65535 for `UInt16`, 0 to 1 for floating point. A factor of 1 leaves the image as it is. In an integer type a fraction is cut, not rounded.

## Parameters

`const pluss::Series& image`
: 1 or 3 channels, `[channels, height, width]` or a batch.

`double factor`
: How much to change. 1 changes nothing; see above for what less and more do.

## Returns

A new Series with the shape and type of `image`.

## Errors

A `pluss::Error` when `factor` is negative or `image` does not have 1 or 3 channels.

## Practical Examples

### Example 1

Factors below and above 1.

<!-- example: NodeV/reference/color/adjust_brightness_1.cpp -->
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
  // Factors below 1 darken, above 1 lighten; 1 leaves the image as it is.
  for (const double factor : {0.0, 0.5, 1.0, 1.5}) {
    std::cout << "factor " << factor << ": " << values(insight::adjust_brightness(pixels(), factor)) << "\n";
  }
}
```

Output

```text
factor 0: 0 0 0 0 0 0
factor 0.5: 100 15 45 10 20 115
factor 1: 200 30 90 20 40 230
factor 1.5: 255 45 135 30 60 255
```
<!-- /example -->

### Example 2

The range holds.

<!-- example: NodeV/reference/color/adjust_brightness_2.cpp -->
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
  // The result stays inside the range of the type: a UInt8 value is held to 0..255.
  const auto out = insight::adjust_brightness(pixels(), 3.0);
  std::cout << "lowest " << values(out.min()) << ", highest " << values(out.max()) << "\n";
}
```

Output

```text
lowest 60, highest 255
```
<!-- /example -->

### Example 3

A float picture.

<!-- example: NodeV/reference/color/adjust_brightness_3.cpp -->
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
  // On a Float32 picture in 0..1 the range is 0..1.
  const auto image = insight::to_dtype(pixels(), pluss::ScalarType::Float32, true);
  std::cout << values(insight::adjust_brightness(image, 1.5)) << "\n";
}
```

Output

```text
1 0.17647061 0.5294118 0.11764707 0.23529413 1
```
<!-- /example -->

### Example 4

Grey pictures and batches.

<!-- example: NodeV/reference/color/adjust_brightness_4.cpp -->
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

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // A grey picture: its one channel is adjusted, and a batch works the same way.
  const auto grey = insight::grayscale(pixels());
  std::cout << values(insight::adjust_brightness(grey, 1.5)) << "\n";
  std::cout << shape(insight::adjust_brightness(pixels().unsqueeze(0), 1.5)) << "\n";
}
```

Output

```text
175 69
[1, 3, 1, 2]
```
<!-- /example -->

### Example 5

Calls that are refused.

<!-- example: NodeV/reference/color/adjust_brightness_5.cpp -->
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
  attempt([] { (void)insight::adjust_brightness(pixels(), -0.5); });
  attempt([] { (void)insight::adjust_brightness(pixels().slice(0, 0, 2), 1.5); });
}
```

Output

```text
insight::adjust_brightness: the factor must not be negative
insight::adjust_brightness: expected 1 or 3 channels
```
<!-- /example -->

## See Also

- [`adjust_brightness`](adjust_brightness.md)
- [`adjust_contrast`](adjust_contrast.md)
- [`adjust_saturation`](adjust_saturation.md)
- [`adjust_hue`](adjust_hue.md)
- [`jitter`](../random/color_jitter.md)
