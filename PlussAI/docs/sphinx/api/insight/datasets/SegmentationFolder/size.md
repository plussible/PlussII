<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 31d15079c379 -->

# `pluss::ai::insight::SegmentationFolder::size`

[Back to `pluss::ai::insight::SegmentationFolder`](../SegmentationFolder.md)

How many pictures there are.

## Signature

```cpp
std::int64_t pluss::ai::insight::SegmentationFolder::size() const override;
```

## What It Does

Counts the pictures of `images/`.

## Parameters

It takes none.

## Returns

The count.

## Errors

It does not fail.

## Practical Examples

### Example 1

The count.

<!-- example: NodeV/reference/datasets/SegmentationFolder_size_1.cpp -->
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
  // Two pictures and their masks.
  make_pictures("seg/images", 2);
  make_masks("seg/masks", 2);
  std::cout << insight::SegmentationFolder("seg").size() << "\n";
}
```

Output

```text
2
```
<!-- /example -->

### Example 2

Batches.

<!-- example: NodeV/reference/datasets/SegmentationFolder_size_2.cpp -->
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
  // Two pictures and their masks.
  make_pictures("seg/images", 2);
  make_masks("seg/masks", 2);
  // A loader makes one batch per picture at batch size 1.
  const insight::SegmentationFolder folder("seg");
  pluss::loader::DataLoader loader(folder, {.batch_size = 1});
  int batches = 0;
  for (const auto& batch : loader) batches += batch.size() > 0;
  std::cout << folder.size() << " pictures, " << batches << " batches\n";
}
```

Output

```text
2 pictures, 2 batches
```
<!-- /example -->

### Example 3

Other files.

<!-- example: NodeV/reference/datasets/SegmentationFolder_size_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <filesystem>
#include <fstream>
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
  // Two pictures and their masks.
  make_pictures("seg/images", 2);
  make_masks("seg/masks", 2);
  // Only pictures are counted: other files in images/ are not.
  std::ofstream("seg/images/readme.txt") << "x\n";
  std::cout << insight::SegmentationFolder("seg").size() << "\n";
}
```

Output

```text
2
```
<!-- /example -->

## See Also

- [`SegmentationFolder::get`](get.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="get.html">
    <span class="label">Previous</span>
    <span class="title">get</span>
  </a>
</div>
<!-- apiref:nav:end -->
