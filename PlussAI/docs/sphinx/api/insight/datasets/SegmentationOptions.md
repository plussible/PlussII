# `pluss::ai::insight::SegmentationOptions`

How [`SegmentationFolder`](SegmentationFolder.md) reads its pictures.

## Fields

### `mode`

`pluss::ai::insight::ImageReadMode`, default `Rgb`. The channels of the pictures; masks are always read as one grey channel.

### `transform`

`std::function<std::pair<pluss::Series, pluss::Series>(const pluss::Series&, const pluss::Series&)>`, default none. Applied to each picture (`Float32` in 0 to 1) and its mask (`[1, height, width]` class numbers) together, e.g. a flip of both.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeV/reference/datasets/SegmentationOptions_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const insight::SegmentationOptions defaults;
  std::cout << (defaults.mode == insight::ImageReadMode::Rgb) << " " << static_cast<bool>(defaults.transform) << "\n";
}
```

Output

```text
1 0
```
<!-- /example -->

### Example 2

The channels.

<!-- example: NodeV/reference/datasets/SegmentationOptions_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <filesystem>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Writes `count` PNG pictures of 4 x 6, 1.png, 2.png, ... into `folder`: picture k is flat grey, `step` * k in each channel (40 * k unless said otherwise).
void make_pictures(const std::string& folder, int count, int first = 1, double step = 40.0) {
  std::filesystem::create_directories(folder);
  for (int k = first; k < first + count; ++k) {
    insight::save(folder + "/" + std::to_string(k) + ".png", pluss::series::full({3, 4, 6}, step * k, pluss::ScalarType::UInt8));
  }
}

// Writes a mask of 4 x 6 for each of pictures 1 to `count` into `folder`: the class of a pixel is 1 in the first k columns and 0 elsewhere.
void make_masks(const std::string& folder, int count) {
  std::filesystem::create_directories(folder);
  for (int k = 1; k <= count; ++k) {
    const auto columns = pluss::series::arange(0, 6, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).lt(static_cast<double>(k));
    const auto mask = columns.to(pluss::ScalarType::UInt8).reshape({1, 1, 6}).expand({1, 4, 6}).contiguous();
    insight::save(folder + "/" + std::to_string(k) + ".png", mask);
  }
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Two pictures and their masks.
  make_pictures("seg/images", 2);
  make_masks("seg/masks", 2);
  const insight::SegmentationFolder folder("seg", {.mode = insight::ImageReadMode::Gray});
  std::cout << shape(folder.get(0).at(0)) << "\n";
}
```

Output

```text
[1, 1, 4, 6]
```
<!-- /example -->

### Example 3

A flip of both.

<!-- example: NodeV/reference/datasets/SegmentationOptions_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <filesystem>
#include <iostream>
#include <string>
#include <utility>

namespace insight = pluss::ai::insight;

// Writes `count` PNG pictures of 4 x 6, 1.png, 2.png, ... into `folder`: picture k is flat grey, `step` * k in each channel (40 * k unless said otherwise).
void make_pictures(const std::string& folder, int count, int first = 1, double step = 40.0) {
  std::filesystem::create_directories(folder);
  for (int k = first; k < first + count; ++k) {
    insight::save(folder + "/" + std::to_string(k) + ".png", pluss::series::full({3, 4, 6}, step * k, pluss::ScalarType::UInt8));
  }
}

// Writes a mask of 4 x 6 for each of pictures 1 to `count` into `folder`: the class of a pixel is 1 in the first k columns and 0 elsewhere.
void make_masks(const std::string& folder, int count) {
  std::filesystem::create_directories(folder);
  for (int k = 1; k <= count; ++k) {
    const auto columns = pluss::series::arange(0, 6, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).lt(static_cast<double>(k));
    const auto mask = columns.to(pluss::ScalarType::UInt8).reshape({1, 1, 6}).expand({1, 4, 6}).contiguous();
    insight::save(folder + "/" + std::to_string(k) + ".png", mask);
  }
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Two pictures and their masks.
  make_pictures("seg/images", 2);
  make_masks("seg/masks", 2);
  // transform takes the picture and its mask together, so that a flip of one is a flip of the other.
  const insight::SegmentationFolder plain("seg");
  const insight::SegmentationFolder flipped("seg", {.transform = [](const pluss::Series& picture, const pluss::Series& mask) {
    return std::make_pair(insight::hflip(picture), insight::hflip(mask));
  }});
  std::cout << values(plain.get(0).at(1).select(1, 0)) << " | " << values(flipped.get(0).at(1).select(1, 0)) << "\n";
}
```

Output

```text
1 0 0 0 0 0 | 0 0 0 0 0 1
```
<!-- /example -->

## See Also

- [`SegmentationFolder`](SegmentationFolder.md)
