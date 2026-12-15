<!-- pluss-hand-authored -->

# `pluss::ai::insight::draw::masks`

Draws segmentation masks over a picture.

## Signature

```cpp
pluss::Series pluss::ai::insight::draw::masks(
    const pluss::Series& image, const pluss::Series& masks, double opacity = 0.6,
    const std::vector<std::vector<double>>& colors = {});
```

## What It Does

Colours each mask of `masks` over the picture, one colour per mask: the result of a segmentation model. Without `colors` a fixed set of distinct colours is used, so the same mask number is the same colour in every picture.

## Parameters

`const pluss::Series& image`
: `[channels, height, width]`, any type. It is not changed.

`const pluss::Series& masks`
: `[N, height, width]`, `Bool`.

`double opacity`
: 0 to 1.

`const std::vector<std::vector<double>>& colors`
: One colour per mask, one value per channel; empty uses the built-in set.

## Returns

A new Series with the shape and type of `image`.

## Errors

A `pluss::Error` when `masks` is not `[N, height, width]`, or `colors` has fewer colours than there are masks.

## Practical Examples

### Example 1

A mask over a picture.

<!-- example: NodeV/reference/draw/masks_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A mask of 4 x 6 pixels with three separate objects (two of them touch at a corner).
pluss::Series blobs() {
  return pluss::make_series({1, 1, 0, 0, 0, 0,
                             1, 1, 0, 0, 1, 1,
                             0, 0, 0, 0, 1, 1,
                             0, 0, 1, 1, 0, 0}).reshape({4, 6}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // One segmentation mask over a picture, at the default opacity of 0.6: the pixel at the top left, on black.
  const auto canvas = pluss::series::zeros({3, 4, 6}, pluss::ScalarType::UInt8);
  const auto objects = insight::ops::connected_components(blobs());
  const auto masks = objects.eq(1).unsqueeze(0);
  const auto out = insight::draw::masks(canvas, masks);
  std::cout << values(out.select(2, 0).select(1, 0)) << " covered, " << values(out.select(2, 5).select(1, 0)) << " not\n";
}
```

Output

```text
138 15 45 covered, 0 0 0 not
```
<!-- /example -->

### Example 2

Colours.

<!-- example: NodeV/reference/draw/masks_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iomanip>
#include <iostream>
#include <sstream>

namespace insight = pluss::ai::insight;

// A mask of 4 x 6 pixels with three separate objects (two of them touch at a corner).
pluss::Series blobs() {
  return pluss::make_series({1, 1, 0, 0, 0, 0,
                             1, 1, 0, 0, 1, 1,
                             0, 0, 0, 0, 1, 1,
                             0, 0, 1, 1, 0, 0}).reshape({4, 6}).to(pluss::ScalarType::UInt8);
}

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
  // Own colours and full opacity: the first mask red, the second blue.
  const auto canvas = pluss::series::zeros({3, 4, 6}, pluss::ScalarType::UInt8);
  const auto objects = insight::ops::connected_components(blobs());
  const auto masks = pluss::series::pile({objects.eq(1), objects.eq(3)}, 0);
  const auto out = insight::draw::masks(canvas, masks, 1.0, {{255, 0, 0}, {0, 0, 255}});
  std::cout << "red\n" << rows(out, 0) << "blue\n" << rows(out, 2);
}
```

Output

```text
red
 255 255   0   0   0   0
 255 255   0   0   0   0
   0   0   0   0   0   0
   0   0   0   0   0   0
blue
   0   0   0   0   0   0
   0   0   0   0   0   0
   0   0   0   0   0   0
   0   0 255 255   0   0
```
<!-- /example -->

### Example 3

No change.

<!-- example: NodeV/reference/draw/masks_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

int main() {
  // Opacity 0 leaves the picture as it was; a picture without masks too.
  std::cout << insight::draw::masks(pixels(), pluss::series::zeros({1, 1, 2}, pluss::ScalarType::Bool).logical_not(), 0.0).equal(pixels()) << "\n";
}
```

Output

```text
1
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/draw/masks_4.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// A mask of 4 x 6 pixels with three separate objects (two of them touch at a corner).
pluss::Series blobs() {
  return pluss::make_series({1, 1, 0, 0, 0, 0,
                             1, 1, 0, 0, 1, 1,
                             0, 0, 0, 0, 1, 1,
                             0, 0, 1, 1, 0, 0}).reshape({4, 6}).to(pluss::ScalarType::UInt8);
}

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  const auto canvas = pluss::series::zeros({3, 4, 6}, pluss::ScalarType::UInt8);
  attempt([&] { (void)insight::draw::masks(canvas, blobs()); });
  attempt([&] { (void)insight::draw::masks(canvas, pluss::series::zeros({2, 4, 6}, pluss::ScalarType::Bool), 0.5, {{255, 0, 0}}); });
}
```

Output

```text
insight::draw::masks: expected masks shaped [N, height, width]
insight::draw::masks: give a colour for every mask, or none
```
<!-- /example -->

## See Also

- [`draw::paint`](paint.md)
- [`ops::connected_components`](../ops/connected_components.md)
