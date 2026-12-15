<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 98a31c67c2f2 -->

# `pluss::ai::insight::PairedFolder::files`

[Back to `pluss::ai::insight::PairedFolder`](../PairedFolder.md)

The target files, in order.

## Signature

```cpp
const std::vector<std::string>& pluss::ai::insight::PairedFolder::files() const noexcept;
```

## What It Does

The path of the target of each pair, in the order of the samples.

## Parameters

It takes none.

## Returns

A reference to the list; it lasts as long as the dataset.

## Errors

It does not fail.

## Practical Examples

### Example 1

The files.

<!-- example: NodeV/reference/datasets/PairedFolder_files_1.cpp -->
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
  // Two inputs and their targets of the same names.
  make_pictures("pairs/inputs", 2);
  make_pictures("pairs/targets", 2, 1, 80.0);
  const insight::PairedFolder listed("pairs");
  for (const auto& file : listed.files()) std::cout << file << "\n";
}
```

Output

```text
pairs/targets/1.png
pairs/targets/2.png
```
<!-- /example -->

### Example 2

A spoiled folder.

<!-- example: NodeV/reference/datasets/PairedFolder_files_2.cpp -->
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
  make_pictures("clean/b", 1, 2);
  make_pictures("clean/a", 1, 1);
  const auto folder = insight::PairedFolder::spoiled("clean", [](const pluss::Series& target) { return target; });
  for (const auto& file : folder.files()) std::cout << file << "\n";
}
```

Output

```text
clean/a/1.png
clean/b/2.png
```
<!-- /example -->

### Example 3

The target of a sample.

<!-- example: NodeV/reference/datasets/PairedFolder_files_3.cpp -->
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
  // Two inputs and their targets of the same names.
  make_pictures("pairs/inputs", 2);
  make_pictures("pairs/targets", 2, 1, 80.0);
  // The files are the targets, so the input of sample i is the file of that name in inputs/.
  const insight::PairedFolder folder("pairs");
  std::cout << folder.files()[1] << "\n";
}
```

Output

```text
pairs/targets/2.png
```
<!-- /example -->

## See Also

- [`PairedFolder::get`](get.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="Introduction.html">
    <span class="label">Previous</span>
    <span class="title">Introduction</span>
  </a>
  <a class="next-link" href="get.html">
    <span class="label">Next</span>
    <span class="title">get</span>
  </a>
</div>
<!-- apiref:nav:end -->
