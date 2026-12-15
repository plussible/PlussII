# `pluss::ai::insight::ImageReadMode`

The channels an image has once it is read. [`decode`](decode.md) and [`load`](load.md) take one.

## Fields

### `Unchanged`

Keep what the file stores: 1 channel for a grey file, 3 for colour, with alpha when the file has it. A WebP file always has three colour channels.

### `Gray`

One channel: the luma of a colour image (0.2989 red + 0.587 green + 0.114 blue), the values of a grey one.

### `GrayAlpha`

Two channels: grey and alpha. A file without alpha gets a fully opaque one.

### `Rgb`

Three channels. A grey file is repeated over them; alpha is dropped.

### `Rgba`

Four channels. A file without alpha gets a fully opaque one.

## Practical Examples

### Example 1

Every mode, for a colour file and a grey one.

<!-- example: NodeV/reference/io/ImageReadMode_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace insight = pluss::ai::insight;

// A small colour picture of 4 x 6 pixels: a ramp in each of three channels.
pluss::Series picture() {
  const auto at = pluss::series::arange(0, 72, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * 3.0f).reshape({3, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // The channels each mode gives for a colour file and for a grey one.
  const auto colour = insight::encode_png(picture());
  const auto grey = insight::encode_png(picture().slice(0, 0, 1));
  const std::vector<std::pair<std::string, insight::ImageReadMode>> modes{
      {"Unchanged", insight::ImageReadMode::Unchanged}, {"Gray", insight::ImageReadMode::Gray},
      {"GrayAlpha", insight::ImageReadMode::GrayAlpha}, {"Rgb", insight::ImageReadMode::Rgb},
      {"Rgba", insight::ImageReadMode::Rgba}};
  for (const auto& [name, mode] : modes) {
    std::cout << name << ": colour file " << shape(insight::decode(colour, mode)) << ", grey file "
              << shape(insight::decode(grey, mode)) << "\n";
  }
}
```

Output

```text
Unchanged: colour file [3, 4, 6], grey file [1, 4, 6]
Gray: colour file [1, 4, 6], grey file [1, 4, 6]
GrayAlpha: colour file [2, 4, 6], grey file [2, 4, 6]
Rgb: colour file [3, 4, 6], grey file [3, 4, 6]
Rgba: colour file [4, 4, 6], grey file [4, 4, 6]
```
<!-- /example -->

### Example 2

What `Gray` does to a colour pixel.

<!-- example: NodeV/reference/io/ImageReadMode_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A small colour picture of 4 x 6 pixels: a ramp in each of three channels.
pluss::Series picture() {
  const auto at = pluss::series::arange(0, 72, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * 3.0f).reshape({3, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Gray is the weighted sum of red, green and blue; a grey file is left as it is.
  const auto colour = insight::encode_png(picture());
  const auto grey = insight::decode(colour, insight::ImageReadMode::Gray);
  std::cout << "colour pixel " << values(picture().select(1, 0).select(1, 5)) << "\n";
  std::cout << "gray pixel   " << values(grey.select(1, 0).select(1, 5)) << "\n";
}
```

Output

```text
colour pixel 15 87 159
gray pixel   73
```
<!-- /example -->

### Example 3

The alpha that is added.

<!-- example: NodeV/reference/io/ImageReadMode_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A small colour picture of 4 x 6 pixels: a ramp in each of three channels.
pluss::Series picture() {
  const auto at = pluss::series::arange(0, 72, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * 3.0f).reshape({3, 4, 6}).to(pluss::ScalarType::UInt8);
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
  // Alpha is added fully opaque when the file has none.
  const auto rgba = insight::decode(insight::encode_png(picture()), insight::ImageReadMode::Rgba);
  std::cout << "alpha lowest " << values(rgba.select(0, 3).min()) << ", highest " << values(rgba.select(0, 3).max()) << "\n";
  const auto grey_alpha = insight::decode(insight::encode_png(picture()), insight::ImageReadMode::GrayAlpha);
  std::cout << "grey+alpha " << shape(grey_alpha) << "\n";
}
```

Output

```text
alpha lowest 255, highest 255
grey+alpha [2, 4, 6]
```
<!-- /example -->

## See Also

- [`decode`](decode.md)
- [`load`](load.md)
