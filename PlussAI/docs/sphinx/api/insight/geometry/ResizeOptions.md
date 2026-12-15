# `pluss::ai::insight::ResizeOptions`

How [`resize`](resize.md) finds new pixel values.

## Fields

### `mode`

[`InterpolationMode`](InterpolationMode.md), default `Bilinear`. Use a nearest mode for masks and class numbers, `Bicubic` for sharper pictures.

### `antialias`

`bool`, default `true`. When shrinking, widens the filter so that every old pixel counts instead of skipping some. Leave it on for pictures; turn it off to read only the pixels the filter touches. The nearest modes ignore it.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeV/reference/geometry/ResizeOptions_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const insight::ResizeOptions defaults;
  std::cout << "mode Bilinear " << (defaults.mode == insight::InterpolationMode::Bilinear) << ", antialias " << defaults.antialias << "\n";
}
```

Output

```text
mode Bilinear 1, antialias 1
```
<!-- /example -->

### Example 2

Antialias on and off.

<!-- example: NodeV/reference/geometry/ResizeOptions_2.cpp -->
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
  // Shrinking 4 x 6 to 2 x 3 with and without antialias: the second reads fewer pixels.
  for (const bool antialias : {true, false}) {
    std::cout << "antialias " << antialias << ": " << values(insight::resize(numbers(), {2, 3}, {.antialias = antialias})) << "\n";
  }
}
```

Output

```text
antialias 1: 5 7 9 14 16 18
antialias 0: 4 6 8 16 18 20
```
<!-- /example -->

### Example 3

The nearest modes ignore it.

<!-- example: NodeV/reference/geometry/ResizeOptions_3.cpp -->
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
  // antialias is ignored by the nearest modes.
  for (const bool antialias : {true, false}) {
    std::cout << values(insight::resize(numbers(), {2, 3}, {.mode = insight::InterpolationMode::Nearest, .antialias = antialias})) << "\n";
  }
}
```

Output

```text
0 2 4 12 14 16
0 2 4 12 14 16
```
<!-- /example -->

## See Also

- [`resize`](resize.md)
- [`resized_crop`](resized_crop.md)
