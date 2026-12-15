<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 587fab8473f1 -->

# `pluss::ai::insight::ImageFolder::size`

[Back to `pluss::ai::insight::ImageFolder`](../ImageFolder.md)

How many pictures there are.

## Signature

```cpp
std::int64_t pluss::ai::insight::ImageFolder::size() const override;
```

## What It Does

Counts every picture file under every class.

## Parameters

It takes none.

## Returns

The count.

## Errors

It does not fail.

## Practical Examples

### Example 1

The count.

<!-- example: NodeV/reference/datasets/ImageFolder_size_1.cpp -->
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
  std::cout << insight::ImageFolder("photos").size() << "\n";
}
```

Output

```text
3
```
<!-- /example -->

### Example 2

Deeper folders.

<!-- example: NodeV/reference/datasets/ImageFolder_size_2.cpp -->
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
  // Pictures at any depth below a class count.
  make_pictures("photos/cat/more", 1, 9);
  std::cout << insight::ImageFolder("photos").size() << "\n";
}
```

Output

```text
4
```
<!-- /example -->

### Example 3

Other files.

<!-- example: NodeV/reference/datasets/ImageFolder_size_3.cpp -->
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

int main() {
  // Two classes of pictures: cat has 1.png and 2.png, dog has 3.png.
  make_pictures("photos/cat", 2);
  make_pictures("photos/dog", 1, 3);
  // Files that are not pictures do not.
  std::ofstream("photos/cat/notes.txt") << "not a picture\n";
  std::cout << insight::ImageFolder("photos").size() << "\n";
}
```

Output

```text
3
```
<!-- /example -->

## See Also

- [`ImageFolder::get`](get.md)
- [`ImageFolder::files`](files.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="get.html">
    <span class="label">Previous</span>
    <span class="title">get</span>
  </a>
</div>
<!-- apiref:nav:end -->
