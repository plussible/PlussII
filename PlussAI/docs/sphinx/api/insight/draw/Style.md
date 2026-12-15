# `pluss::ai::insight::Style`

How a shape is coloured.

## Fields

### `color`

`std::vector<double>`, default empty (white). One value for every channel or one for each, in the picture's own range: 0 to 255 for `UInt8`, 0 to 1 for floating point.

### `width`

`double`, default 0. 0 fills the shape; a positive width draws only its outline, that thick and centred on the shape's edge. (`draw::boxes` draws the outline inside the box.) A line has no inside: its width is the thickness, and 0 means 1.

### `opacity`

`double`, default 1. 1 covers what is underneath, 0 leaves it, and between mixes the colour with it.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeV/reference/draw/Style_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Channel 0 of a picture as characters: # where the value is above 0, . elsewhere.
std::string art(const pluss::Series& image) {
  const auto plane = image.select(0, 0).to(pluss::ScalarType::Float32).contiguous();
  const auto v = plane.flatten().items<float>();
  std::string out;
  for (std::int64_t r = 0; r < plane.size(0); ++r) {
    for (std::int64_t c = 0; c < plane.size(1); ++c) out += v[r * plane.size(1) + c] > 0 ? '#' : '.';
    out += "\n";
  }
  return out;
}

int main() {
  const auto canvas = pluss::series::zeros({1, 8, 12}, pluss::ScalarType::UInt8);
  // The defaults: white, filled, fully covering.
  const insight::draw::Style defaults;
  std::cout << defaults.color.size() << " " << defaults.width << " " << defaults.opacity << "\n";
  std::cout << art(insight::draw::ellipse(canvas, {5.0, 4.0}, 3.0, 3.0, defaults));
}
```

Output

```text
0 0 1
............
...####.....
..######....
..######....
..######....
..######....
...####.....
............
```
<!-- /example -->

### Example 2

A colour for each channel.

<!-- example: NodeV/reference/draw/Style_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace insight = pluss::ai::insight;

// Channel `channel` of a picture as rows of numbers.
std::string rows(const pluss::Series& image, std::int64_t channel = 0) {
  const auto plane = image.select(0, channel).to(pluss::ScalarType::Float32).contiguous();
  const auto v = plane.flatten().items<float>();
  std::ostringstream out;
  for (std::int64_t r = 0; r < plane.size(0); ++r) {
    for (std::int64_t c = 0; c < plane.size(1); ++c) out << std::setw(4) << static_cast<int>(v[r * plane.size(1) + c]);
    out << "\n";
  }
  return out.str();
}

int main() {
  // color: one value for every channel, or one for each. A red rectangle on a black picture of three channels.
  const auto canvas = pluss::series::zeros({3, 2, 4}, pluss::ScalarType::UInt8);
  const auto out = insight::draw::polygon(canvas, {{0, 0}, {2, 0}, {2, 2}, {0, 2}}, {.color = {255, 0, 0}});
  for (std::int64_t c = 0; c < 3; ++c) std::cout << "channel " << c << "\n" << rows(out, c);
}
```

Output

```text
channel 0
 255 255   0   0
 255 255   0   0
channel 1
   0   0   0   0
   0   0   0   0
channel 2
   0   0   0   0
   0   0   0   0
```
<!-- /example -->

### Example 3

Filled and outlined.

<!-- example: NodeV/reference/draw/Style_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>
#include <string>
#include <vector>

namespace insight = pluss::ai::insight;

// Channel 0 of a picture as characters: # where the value is above 0, . elsewhere.
std::string art(const pluss::Series& image) {
  const auto plane = image.select(0, 0).to(pluss::ScalarType::Float32).contiguous();
  const auto v = plane.flatten().items<float>();
  std::string out;
  for (std::int64_t r = 0; r < plane.size(0); ++r) {
    for (std::int64_t c = 0; c < plane.size(1); ++c) out += v[r * plane.size(1) + c] > 0 ? '#' : '.';
    out += "\n";
  }
  return out;
}

int main() {
  const auto canvas = pluss::series::zeros({1, 8, 12}, pluss::ScalarType::UInt8);
  // width: 0 fills the shape; a positive width draws the outline that thick, along the shape's edge (half on each side).
  const std::vector<insight::draw::Point> square{{1, 1}, {9, 1}, {9, 7}, {1, 7}};
  std::cout << "filled\n" << art(insight::draw::polygon(canvas, square));
  std::cout << "width 1\n" << art(insight::draw::polygon(canvas, square, {.width = 1}));
  std::cout << "width 2\n" << art(insight::draw::polygon(canvas, square, {.width = 2}));
}
```

Output

```text
filled
............
.########...
.########...
.########...
.########...
.########...
.########...
............
width 1
.########...
##########..
##......##..
##......##..
##......##..
##......##..
##########..
.########...
width 2
##########..
##########..
##......##..
##......##..
##......##..
##......##..
##########..
##########..
```
<!-- /example -->

### Example 4

Opacity.

<!-- example: NodeV/reference/draw/Style_4.cpp -->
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
  // opacity: 1 covers what is underneath, 0 leaves it, in between mixes. Grey 100 under white at three opacities.
  const auto canvas = pluss::series::full({1, 1, 4}, 100.0, pluss::ScalarType::UInt8);
  const insight::draw::Point a{0, 0};
  for (const double opacity : {1.0, 0.5, 0.0}) {
    const auto out = insight::draw::line(canvas, {a, {4, 0}}, {.color = {200}, .opacity = opacity});
    std::cout << "opacity " << opacity << ": " << values(out) << "\n";
  }
}
```

Output

```text
opacity 1: 200 200 200 200
opacity 0.5: 150 150 150 150
opacity 0: 100 100 100 100
```
<!-- /example -->

## See Also

- [`draw::paint`](paint.md)
- [`draw::boxes`](boxes.md)
