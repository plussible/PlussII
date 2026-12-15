<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c47b122c5eb6 -->

# `pluss::ai::insight::SegmentationFolder::get`

[Back to `pluss::ai::insight::SegmentationFolder`](../SegmentationFolder.md)

One picture and its mask.

## Signature

```cpp
pluss::loader::DataBatch pluss::ai::insight::SegmentationFolder::get(std::int64_t index) const override;
```

## What It Does

Reads the picture and its mask, applies the transform to both, and returns them. The mask is read as one grey channel and converted to `Int64` class numbers.

## Parameters

`std::int64_t index`
: 0 to `size() - 1`.

## Returns

A `pluss::loader::DataBatch` of two fields: the picture `[1, channels, height, width]` and the mask `[1, height, width]`.

## Errors

A `pluss::Error` when `index` is out of range, a file cannot be read, or a picture and its mask differ in size.

## Practical Examples

### Example 1

A sample.

<!-- example: NodeV/reference/datasets/SegmentationFolder_get_1.cpp -->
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
  const auto sample = insight::SegmentationFolder("seg").get(0);
  std::cout << shape(sample.at(0)) << " " << shape(sample.at(1)) << "\n";
}
```

Output

```text
[1, 3, 4, 6] [1, 4, 6]
```
<!-- /example -->

### Example 2

Class numbers.

<!-- example: NodeV/reference/datasets/SegmentationFolder_get_2.cpp -->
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

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Two pictures and their masks.
  make_pictures("seg/images", 2);
  make_masks("seg/masks", 2);
  // The mask holds class numbers: picture 2's mask has class 1 in its first two columns.
  const auto sample = insight::SegmentationFolder("seg").get(1);
  std::cout << values(sample.at(1).select(1, 0)) << "\n";
}
```

Output

```text
1 1 0 0 0 0
```
<!-- /example -->

### Example 3

A transform.

<!-- example: NodeV/reference/datasets/SegmentationFolder_get_3.cpp -->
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
  // With a transform, the sample is what the transform returns.
  const insight::SegmentationFolder folder("seg", {.transform = [](const pluss::Series& picture, const pluss::Series& mask) {
    return std::make_pair(insight::hflip(picture), insight::hflip(mask));
  }});
  std::cout << values(folder.get(0).at(1).select(1, 0)) << "\n";
}
```

Output

```text
0 0 0 0 0 1
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/datasets/SegmentationFolder_get_4.cpp -->
```cpp
#include <pluss/ai/insight.h>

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

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  // Two pictures and their masks.
  make_pictures("seg/images", 2);
  make_masks("seg/masks", 2);
  const insight::SegmentationFolder folder("seg");
  attempt([&] { (void)folder.get(2); });
  make_pictures("seg/images", 1, 3);
  auto small = pluss::series::zeros({1, 2, 2}, pluss::ScalarType::UInt8);
  std::filesystem::create_directories("seg/masks");
  insight::save("seg/masks/3.png", small);
  attempt([] { (void)insight::SegmentationFolder("seg").get(2); });
}
```

Output

```text
insight::SegmentationFolder::get: index out of range. A position counts from 0 up to the length minus 1; size() gives the length.
insight::SegmentationFolder: seg/images/3.png and its mask differ in size
```
<!-- /example -->

## See Also

- [`SegmentationOptions`](../SegmentationOptions.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="files.html">
    <span class="label">Previous</span>
    <span class="title">files</span>
  </a>
  <a class="next-link" href="size.html">
    <span class="label">Next</span>
    <span class="title">size</span>
  </a>
</div>
<!-- apiref:nav:end -->
