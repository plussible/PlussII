# `pluss::ai::insight::SegmentationFolder`

A dataset of pictures with a mask of the class of each pixel.

## Signature

```cpp
explicit pluss::ai::insight::SegmentationFolder::SegmentationFolder(
    const std::string& root, pluss::ai::insight::SegmentationOptions options = {});
```

## Construction

Point it at a folder with `images/` and `masks/`: `root/images/7.png` goes with `root/masks/7.png`, a grey PNG whose value at each pixel is its class (0, 1, 2, ...). It raises a `pluss::Error` when a subfolder is missing, there is no picture, or a picture has no mask.

## State

Pictures are sorted by file name. A sample is its picture `[1, channels, height, width]`, `Float32` in 0 to 1, and its mask `[1, height, width]`, `Int64`.

## Methods

| Method | What it gives |
| --- | --- |
| [`size`](SegmentationFolder/size.md) | The number of pictures. |
| [`get`](SegmentationFolder/get.md) | One picture and its mask. |
| [`files`](SegmentationFolder/files.md) | The picture files, in order. |

## Changelog

- **0.0.7** -- first documented.

## Practical Examples

### Example 1

Listing a folder.

<!-- example: NodeV/reference/datasets/SegmentationFolder_1.cpp -->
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
  const insight::SegmentationFolder folder("seg");
  std::cout << folder.size() << " pictures\n";
  for (const auto& file : folder.files()) std::cout << file << "\n";
}
```

Output

```text
2 pictures
seg/images/1.png
seg/images/2.png
```
<!-- /example -->

### Example 2

In batches.

<!-- example: NodeV/reference/datasets/SegmentationFolder_2.cpp -->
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
  const insight::SegmentationFolder data("seg");
  pluss::loader::DataLoader loader(data, {.batch_size = 2});
  for (const auto& batch : loader) std::cout << "pictures " << shape(batch.at(0)) << " masks " << shape(batch.at(1)) << "\n";
}
```

Output

```text
pictures [2, 3, 4, 6] masks [2, 4, 6]
```
<!-- /example -->

### Example 3

A transform of both.

<!-- example: NodeV/reference/datasets/SegmentationFolder_3.cpp -->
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

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Two pictures and their masks.
  make_pictures("seg/images", 2);
  make_masks("seg/masks", 2);
  // A transform of the picture and its mask together.
  const insight::SegmentationFolder folder("seg", {.transform = [](const pluss::Series& picture, const pluss::Series& mask) {
    return std::make_pair(insight::vflip(picture), insight::vflip(mask));
  }});
  std::cout << shape(folder.get(0).at(0)) << "\n";
}
```

Output

```text
[1, 3, 4, 6]
```
<!-- /example -->

### Example 4

Folders that are refused.

<!-- example: NodeV/reference/datasets/SegmentationFolder_4.cpp -->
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
  std::filesystem::create_directories("nomask/images");
  std::filesystem::create_directories("nomask/masks");
  make_pictures("nomask/images", 1);
  attempt([] { const insight::SegmentationFolder folder("no_such_folder"); });
  attempt([] { const insight::SegmentationFolder folder("nomask"); });
}
```

Output

```text
insight::SegmentationFolder: no_such_folder needs images/ and masks/ subfolders
insight::SegmentationFolder: nomask/images/1.png has no mask nomask/masks/1.png
```
<!-- /example -->

## See Also

- [`SegmentationOptions`](SegmentationOptions.md)
- [`draw::masks`](../draw/masks.md)
- [`ImageFolder`](ImageFolder.md)

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 1
:hidden:

SegmentationFolder/Introduction
SegmentationFolder/files
SegmentationFolder/get
SegmentationFolder/size
```
<!-- apiref:toctree:end -->
