# `pluss::ai::insight::Jitter`

How much [`random::color_jitter`](color_jitter.md) may change each colour quality.

## Fields

### `brightness`

`double`, default 0. The brightness factor is drawn from `[max(0, 1 - brightness), 1 + brightness]`.

### `contrast`

`double`, default 0. The contrast factor is drawn from `[max(0, 1 - contrast), 1 + contrast]`.

### `saturation`

`double`, default 0. The saturation factor is drawn from `[max(0, 1 - saturation), 1 + saturation]`.

### `hue`

`double`, default 0, at most 0.5. The hue is turned by up to this share of the colour wheel, either way.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeV/reference/random/Jitter_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const insight::Jitter defaults;
  std::cout << defaults.brightness << " " << defaults.contrast << " " << defaults.saturation << " " << defaults.hue << "\n";
}
```

Output

```text
0 0 0 0
```
<!-- /example -->

### Example 2

Each quality alone.

<!-- example: NodeV/reference/random/Jitter_2.cpp -->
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
  // Each quality alone, on the same picture and seed.
  const auto base = values(pixels());
  std::cout << "none        " << values(insight::random::color_jitter(pixels(), {}, 3)) << "\n";
  std::cout << "brightness  " << values(insight::random::color_jitter(pixels(), {.brightness = 0.5}, 3)) << "\n";
  std::cout << "contrast    " << values(insight::random::color_jitter(pixels(), {.contrast = 0.5}, 3)) << "\n";
  std::cout << "saturation  " << values(insight::random::color_jitter(pixels(), {.saturation = 0.5}, 3)) << "\n";
  std::cout << "hue         " << values(insight::random::color_jitter(pixels(), {.hue = 0.2}, 3)) << "\n";
}
```

Output

```text
none        200 30 90 20 40 230
brightness  169 25 76 16 33 194
contrast    181 37 88 29 46 207
saturation  187 32 94 23 51 201
hue         200 20 40 87 49 230
```
<!-- /example -->

### Example 3

A zero Jitter.

<!-- example: NodeV/reference/random/Jitter_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

int main() {
  // An amount of 0 leaves that quality alone, so a zero Jitter returns the picture.
  std::cout << insight::random::color_jitter(pixels(), {}, 5).equal(pixels()) << "\n";
}
```

Output

```text
1
```
<!-- /example -->

## See Also

- [`random::color_jitter`](color_jitter.md)
- [`adjust_brightness`](../color/adjust_brightness.md)
