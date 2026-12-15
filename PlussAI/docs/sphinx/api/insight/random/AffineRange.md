# `pluss::ai::insight::AffineRange`

The ranges [`random::affine`](affine.md) draws its turn, move, scale and shear from.

## Fields

### `degrees`

`double`, default 0. The picture is turned by an angle drawn from minus this to plus this, in degrees.

### `translate`

`std::array<double, 2>`, default `{0, 0}`. The picture is moved by up to these shares of its width and height, either way.

### `scale`

`std::array<double, 2>`, default `{1, 1}`. The scale factor is drawn from this range.

### `shear`

`double`, default 0. The picture is sheared along x by up to this many degrees either way.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeV/reference/random/AffineRange_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const insight::AffineRange defaults;
  std::cout << "degrees " << defaults.degrees << ", translate " << defaults.translate[0] << " " << defaults.translate[1]
            << ", scale " << defaults.scale[0] << " to " << defaults.scale[1] << ", shear " << defaults.shear << "\n";
}
```

Output

```text
degrees 0, translate 0 0, scale 1 to 1, shear 0
```
<!-- /example -->

### Example 2

Each field alone.

<!-- example: NodeV/reference/random/AffineRange_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The boxes as corner values, with the size of the picture they belong to.
std::string show_boxes(const insight::Boxes& b) {
  return pluss::tils::OutputEngine::join(b.xyxy.to(pluss::ScalarType::Float32).flatten().items<float>(), " ") + " in " +
         std::to_string(b.height) + " x " + std::to_string(b.width);
}

int main() {
  // Each field alone: a turn of up to 30 degrees, a move of up to a quarter of the width, a scale from 0.5 to 2, a shear of up to 20 degrees.
  const insight::Boxes whole{pluss::make_series({16.0f, 16.0f, 48.0f, 48.0f}).reshape({1, 4}), 64, 64};
  std::cout << "degrees   " << show_boxes(insight::random::affine(whole, {.degrees = 30.0}, {}, 4)) << "\n";
  std::cout << "translate " << show_boxes(insight::random::affine(whole, {.translate = {0.25, 0.25}}, {}, 4)) << "\n";
  std::cout << "scale     " << show_boxes(insight::random::affine(whole, {.scale = {0.5, 2.0}}, {}, 4)) << "\n";
  std::cout << "shear     " << show_boxes(insight::random::affine(whole, {.shear = 20.0}, {}, 4)) << "\n";
}
```

Output

```text
degrees   11.99659 11.99659 52.00341 52.00341 in 64 x 64
translate 25 15 57 47 in 64 x 64
scale     5.146841 5.146841 58.853157 58.853157 in 64 x 64
shear     12.76746 16 51.23254 48 in 64 x 64
```
<!-- /example -->

### Example 3

The defaults change nothing.

<!-- example: NodeV/reference/random/AffineRange_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The boxes as corner values, with the size of the picture they belong to.
std::string show_boxes(const insight::Boxes& b) {
  return pluss::tils::OutputEngine::join(b.xyxy.to(pluss::ScalarType::Float32).flatten().items<float>(), " ") + " in " +
         std::to_string(b.height) + " x " + std::to_string(b.width);
}

int main() {
  // The defaults change nothing.
  const insight::Boxes whole{pluss::make_series({16.0f, 16.0f, 48.0f, 48.0f}).reshape({1, 4}), 64, 64};
  std::cout << show_boxes(insight::random::affine(whole, {}, {}, 4)) << "\n";
}
```

Output

```text
16 16 48 48 in 64 x 64
```
<!-- /example -->

## See Also

- [`random::affine`](affine.md)
