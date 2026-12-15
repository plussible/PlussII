<!-- pluss-hand-authored -->

# `pluss::ai::insight::adjust_hue`

Turns the colours around the colour wheel.

## Signature

```cpp
pluss::Series pluss::ai::insight::adjust_hue(
    const pluss::Series& image, double shift);
```

## What It Does

Turns the hue of every pixel by `shift` of a full circle, so red moves toward green and blue and back. Brightness and saturation are kept. The result keeps the type and range of the image. A one-channel image has no hue and is returned unchanged.

## Parameters

`const pluss::Series& image`
: 3 or 1 channels, `[channels, height, width]` or a batch.

`double shift`
: -0.5 to 0.5; 0 leaves the image, 0.5 and -0.5 are the same half turn.

## Returns

A new Series with the shape and type of `image`.

## Errors

A `pluss::Error` when `shift` is outside -0.5 to 0.5 or `image` does not have 1 or 3 channels.

## Practical Examples

### Example 1

Four shifts.

<!-- example: NodeV/reference/color/adjust_hue_1.cpp -->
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
  // Turn the hue by a share of the full circle: 0.5 is half way round.
  for (const double shift : {-0.25, 0.0, 0.25, 0.5}) {
    std::cout << "shift " << shift << ": " << values(insight::adjust_hue(pixels(), shift)) << "\n";
  }
}
```

Output

```text
shift -0.25: 170 20 40 230 200 135
shift 0: 200 30 90 20 40 230
shift 0.25: 70 230 200 20 40 115
shift 0.5: 40 220 150 230 200 20
```
<!-- /example -->

### Example 2

A half turn either way.

<!-- example: NodeV/reference/color/adjust_hue_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

int main() {
  // A full turn is no turn, so +0.5 and -0.5 give the same colours.
  std::cout << insight::adjust_hue(pixels(), 0.5).equal(insight::adjust_hue(pixels(), -0.5)) << "\n";
}
```

Output

```text
1
```
<!-- /example -->

### Example 3

Float and grey pictures.

<!-- example: NodeV/reference/color/adjust_hue_3.cpp -->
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
  // A float picture, and a one-channel picture that has no hue and is returned unchanged.
  const auto image = insight::to_dtype(pixels(), pluss::ScalarType::Float32, true);
  std::cout << values(insight::adjust_hue(image, 0.25)) << "\n";
  const auto grey = insight::grayscale(pixels());
  std::cout << "grey unchanged: " << insight::adjust_hue(grey, 0.25).equal(grey) << "\n";
}
```

Output

```text
0.27450967 0.90196085 0.7843138 0.07843136 0.15686275 0.45098016
grey unchanged: 1
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/color/adjust_hue_4.cpp -->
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
  attempt([] { (void)insight::adjust_hue(pixels(), 0.75); });
  attempt([] { (void)insight::adjust_hue(pixels().slice(0, 0, 2), 0.25); });
}
```

Output

```text
insight::adjust_hue: the shift must lie in -0.5..0.5
insight::adjust_hue: expected 1 or 3 channels
```
<!-- /example -->

## See Also

- [`adjust_saturation`](adjust_saturation.md)
- [`color_jitter`](../random/color_jitter.md)
