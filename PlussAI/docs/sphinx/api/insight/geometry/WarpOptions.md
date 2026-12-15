# `pluss::ai::insight::WarpOptions`

How [`rotate`](rotate.md) and [`affine`](affine.md) move pixels.

## Fields

### `mode`

[`InterpolationMode`](InterpolationMode.md), `Nearest` (the default) or `Bilinear`. `Nearest` keeps every value exact; `Bilinear` is smoother.

### `expand`

`bool`, default `false`. For `rotate`: grow the output until it holds the whole turned picture, instead of keeping the input's size and cutting off the corners.

### `fill`

`std::vector<double>`, default empty. What shows where the output is not covered by the picture: one value for all channels or one per channel; empty is 0.

### `center`

`std::optional<std::array<double, 2>>`, default unset. The point turned about, `{x, y}` in pixels from the top left; the middle of the picture when unset.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeV/reference/geometry/WarpOptions_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const insight::WarpOptions defaults;
  std::cout << "mode Nearest " << (defaults.mode == insight::InterpolationMode::Nearest) << ", expand " << defaults.expand
            << ", fill values " << defaults.fill.size() << ", centre set " << defaults.center.has_value() << "\n";
}
```

Output

```text
mode Nearest 1, expand 0, fill values 0, centre set 0
```
<!-- /example -->

### Example 2

`fill`.

<!-- example: NodeV/reference/geometry/WarpOptions_2.cpp -->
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
  // fill is what shows where the turned picture does not cover the output.
  const auto image = pluss::series::full({1, 5, 5}, 100.0, pluss::ScalarType::UInt8);
  std::cout << "no fill  " << values(insight::rotate(image, 45.0)) << "\n";
  std::cout << "fill 255 " << values(insight::rotate(image, 45.0, {.fill = {255.0}})) << "\n";
}
```

Output

```text
no fill  0 100 100 100 0 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100 0 100 100 100 0
fill 255 255 100 100 100 255 100 100 100 100 100 100 100 100 100 100 100 100 100 100 100 255 100 100 100 255
```
<!-- /example -->

### Example 3

`expand`.

<!-- example: NodeV/reference/geometry/WarpOptions_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // expand grows the output until it holds the whole turned picture.
  const auto image = pluss::series::full({1, 4, 6}, 100.0, pluss::ScalarType::UInt8);
  std::cout << "not expanded " << shape(insight::rotate(image, 90.0)) << "\n";
  std::cout << "expanded     " << shape(insight::rotate(image, 90.0, {.expand = true})) << "\n";
}
```

Output

```text
not expanded [1, 4, 6]
expanded     [1, 6, 4]
```
<!-- /example -->

### Example 4

`center`.

<!-- example: NodeV/reference/geometry/WarpOptions_4.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <array>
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
  // center is the point turned about, {x, y} in pixels from the top left.
  const auto image = numbers().slice(2, 0, 4);
  std::cout << "default " << values(insight::rotate(image, 90.0)) << "\n";
  std::cout << "{2, 2}  " << values(insight::rotate(image, 90.0, {.center = std::array<double, 2>{2.0, 2.0}})) << "\n";
  std::cout << "{1, 1}  " << values(insight::rotate(image, 90.0, {.center = std::array<double, 2>{1.0, 1.0}})) << "\n";
}
```

Output

```text
default 3 9 15 21 2 8 14 20 1 7 13 19 0 6 12 18
{2, 2}  3 9 15 21 2 8 14 20 1 7 13 19 0 6 12 18
{1, 1}  1 7 13 19 0 6 12 18 0 0 0 0 0 0 0 0
```
<!-- /example -->

### Example 5

`mode`.

<!-- example: NodeV/reference/geometry/WarpOptions_5.cpp -->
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
  // Bilinear mixes neighbours, so values between the old ones appear.
  std::cout << "Nearest  " << values(insight::rotate(numbers(), 30.0)) << "\n";
  std::cout << "Bilinear " << values(insight::rotate(numbers(), 30.0, {.mode = insight::InterpolationMode::Bilinear})) << "\n";
}
```

Output

```text
Nearest  0 0 3 4 11 11 1 1 8 9 16 17 6 7 14 15 22 22 12 12 19 20 0 0
Bilinear 0 1 3 6 10 8 0 3 7 11 15 19 4 8 12 16 20 18 5 13 17 19 9 0
```
<!-- /example -->

## See Also

- [`rotate`](rotate.md)
- [`affine`](affine.md)
