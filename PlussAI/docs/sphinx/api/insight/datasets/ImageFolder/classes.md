<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4c78befa92f3 -->

# `pluss::ai::insight::ImageFolder::classes`

[Back to `pluss::ai::insight::ImageFolder`](../ImageFolder.md)

The class names.

## Signature

```cpp
const std::vector<std::string>& pluss::ai::insight::ImageFolder::classes() const noexcept;
```

## What It Does

The names of the subfolders in sorted order. The class number of a sample is its position in this list.

## Parameters

It takes none.

## Returns

A reference to the list; it lasts as long as the dataset.

## Errors

It does not fail.

## Practical Examples

### Example 1

The names.

<!-- example: NodeV/reference/datasets/ImageFolder_classes_1.cpp -->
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

int main() {
  // Two classes of pictures: cat has 1.png and 2.png, dog has 3.png.
  make_pictures("photos/cat", 2);
  make_pictures("photos/dog", 1, 3);
  const insight::ImageFolder listed("photos");
  for (const auto& name : listed.classes()) std::cout << name << "\n";
}
```

Output

```text
cat
dog
```
<!-- /example -->

### Example 2

Sorted order.

<!-- example: NodeV/reference/datasets/ImageFolder_classes_2.cpp -->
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

int main() {
  // The order is sorted, not the order they were made in.
  make_pictures("photos/zebra", 1);
  make_pictures("photos/ant", 1, 2);
  make_pictures("photos/moth", 1, 3);
  const insight::ImageFolder listed("photos");
  for (const auto& name : listed.classes()) std::cout << name << " ";
  std::cout << "\n";
}
```

Output

```text
ant moth zebra
```
<!-- /example -->

### Example 3

From number to name.

<!-- example: NodeV/reference/datasets/ImageFolder_classes_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <cstdint>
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

int main() {
  // Two classes of pictures: cat has 1.png and 2.png, dog has 3.png.
  make_pictures("photos/cat", 2);
  make_pictures("photos/dog", 1, 3);
  // A class number is a position in this list.
  const insight::ImageFolder folder("photos");
  const auto label = folder.get(2).at(1).items<std::int64_t>()[0];
  std::cout << "sample 2 is a " << folder.classes()[label] << "\n";
}
```

Output

```text
sample 2 is a dog
```
<!-- /example -->

## See Also

- [`ImageFolder::get`](get.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="Introduction.html">
    <span class="label">Previous</span>
    <span class="title">Introduction</span>
  </a>
  <a class="next-link" href="files.html">
    <span class="label">Next</span>
    <span class="title">files</span>
  </a>
</div>
<!-- apiref:nav:end -->
