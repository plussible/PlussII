<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ac8a9547052b -->

# `pluss::ai::insight::ImageFolder::files`

[Back to `pluss::ai::insight::ImageFolder`](../ImageFolder.md)

The files, in order.

## Signature

```cpp
const std::vector<std::string>& pluss::ai::insight::ImageFolder::files() const noexcept;
```

## What It Does

The path of every picture, class by class, each class sorted as text. Sample `i` is the picture of `files()[i]`.

## Parameters

It takes none.

## Returns

A reference to the list; it lasts as long as the dataset.

## Errors

It does not fail.

## Practical Examples

### Example 1

The files.

<!-- example: NodeV/reference/datasets/ImageFolder_files_1.cpp -->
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
  for (const auto& file : listed.files()) std::cout << file << "\n";
}
```

Output

```text
photos/cat/1.png
photos/cat/2.png
photos/dog/3.png
```
<!-- /example -->

### Example 2

Order within a class.

<!-- example: NodeV/reference/datasets/ImageFolder_files_2.cpp -->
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
  // Sorted as text within each class: 10 comes before 2.
  make_pictures("photos/cat", 1, 2);
  make_pictures("photos/cat", 1, 10);
  const insight::ImageFolder listed("photos");
  for (const auto& file : listed.files()) std::cout << file << "\n";
}
```

Output

```text
photos/cat/10.png
photos/cat/2.png
```
<!-- /example -->

### Example 3

A sample's file.

<!-- example: NodeV/reference/datasets/ImageFolder_files_3.cpp -->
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
  // The file of sample i.
  const insight::ImageFolder folder("photos");
  std::cout << folder.files()[2] << " is class " << folder.classes()[folder.get(2).at(1).items<std::int64_t>()[0]] << "\n";
}
```

Output

```text
photos/dog/3.png is class dog
```
<!-- /example -->

## See Also

- [`ImageFolder::classes`](classes.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="classes.html">
    <span class="label">Previous</span>
    <span class="title">classes</span>
  </a>
  <a class="next-link" href="get.html">
    <span class="label">Next</span>
    <span class="title">get</span>
  </a>
</div>
<!-- apiref:nav:end -->
