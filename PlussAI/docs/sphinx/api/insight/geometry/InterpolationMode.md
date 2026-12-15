# `pluss::ai::insight::InterpolationMode`

How new pixel values are found when a picture changes size or is moved. [`resize`](resize.md) and [`WarpOptions`](WarpOptions.md) take one.

## Fields

### `Nearest`

Each new pixel takes the value of one old pixel. Values stay exact and no new values appear; edges look blocky.

### `NearestExact`

As `Nearest`, but the old pixel is chosen from the centre of the new one. It differs when the sizes do not divide evenly.

### `Bilinear`

Each new pixel mixes the four nearest old pixels. Smooth, and the usual choice for pictures.

### `Bicubic`

Each new pixel mixes sixteen nearby old pixels. Sharper than `Bilinear`, and may overshoot the old range a little; the result is held to the type's range.

## Practical Examples

### Example 1

All four modes.

<!-- example: NodeV/reference/geometry/InterpolationMode_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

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
  // The four modes on the same 2 x 3 picture, enlarged to 4 x 6.
  const auto small = numbers().slice(1, 0, 2).slice(2, 0, 3);
  const std::vector<std::pair<std::string, insight::InterpolationMode>> modes{
      {"Nearest", insight::InterpolationMode::Nearest}, {"NearestExact", insight::InterpolationMode::NearestExact},
      {"Bilinear", insight::InterpolationMode::Bilinear}, {"Bicubic", insight::InterpolationMode::Bicubic}};
  for (const auto& [name, mode] : modes) {
    std::cout << name << ": " << values(insight::resize(small, {4, 6}, {.mode = mode}).select(1, 1)) << "\n";
  }
}
```

Output

```text
Nearest: 0 0 1 1 2 2
NearestExact: 0 0 1 1 2 2
Bilinear: 2 2 2 3 3 4
Bicubic: 1 1 2 2 3 3
```
<!-- /example -->

### Example 2

The two nearest modes.

<!-- example: NodeV/reference/geometry/InterpolationMode_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Nearest and NearestExact differ when the sizes do not divide evenly.
  const auto row = pluss::series::arange(0, 5, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 1, 5}).to(pluss::ScalarType::UInt8);
  std::cout << "Nearest      " << values(insight::resize(row, {1, 3}, {.mode = insight::InterpolationMode::Nearest})) << "\n";
  std::cout << "NearestExact " << values(insight::resize(row, {1, 3}, {.mode = insight::InterpolationMode::NearestExact})) << "\n";
}
```

Output

```text
Nearest      0 1 3
NearestExact 0 2 4
```
<!-- /example -->

### Example 3

Class masks.

<!-- example: NodeV/reference/geometry/InterpolationMode_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Masks of class numbers need a nearest mode: smoothing would invent classes that are not there.
  const auto classes = pluss::make_series({0, 0, 4, 4}).reshape({1, 1, 4}).to(pluss::ScalarType::UInt8);
  std::cout << "Nearest  " << values(insight::resize(classes, {1, 8}, {.mode = insight::InterpolationMode::Nearest})) << "\n";
  std::cout << "Bilinear " << values(insight::resize(classes, {1, 8}, {.mode = insight::InterpolationMode::Bilinear})) << "\n";
}
```

Output

```text
Nearest  0 0 0 0 4 4 4 4
Bilinear 0 0 0 1 3 4 4 4
```
<!-- /example -->

## See Also

- [`resize`](resize.md)
- [`ResizeOptions`](ResizeOptions.md)
- [`WarpOptions`](WarpOptions.md)
