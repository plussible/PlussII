<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4511bb3ca121 -->

# `pluss::ai::insight::PairedFolder::size`

[Back to `pluss::ai::insight::PairedFolder`](../PairedFolder.md)

How many pairs there are.

## Signature

```cpp
std::int64_t pluss::ai::insight::PairedFolder::size() const override;
```

## What It Does

Counts the pairs: the inputs, or the targets for a folder made by `spoiled`.

## Parameters

It takes none.

## Returns

The count.

## Errors

It does not fail.

## Practical Examples

### Example 1

The count.

<!-- example: NodeV/reference/datasets/PairedFolder_size_1.cpp -->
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
  std::cout << insight::PairedFolder("pairs").size() << "\n";
}
```

Output

```text
2
```
<!-- /example -->

### Example 2

A spoiled folder.

<!-- example: NodeV/reference/datasets/PairedFolder_size_2.cpp -->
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
  // spoiled counts the pictures below the folder, wherever they sit.
  make_pictures("clean/a", 2);
  make_pictures("clean/b/c", 1, 3);
  const auto folder = insight::PairedFolder::spoiled("clean", [](const pluss::Series& target) { return target; });
  std::cout << folder.size() << "\n";
}
```

Output

```text
3
```
<!-- /example -->

### Example 3

A target without input.

<!-- example: NodeV/reference/datasets/PairedFolder_size_3.cpp -->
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
  // An input with no target is refused rather than skipped; extra targets are left out.
  make_pictures("pairs/targets", 1, 3);
  std::cout << insight::PairedFolder("pairs").size() << "\n";
}
```

Output

```text
2
```
<!-- /example -->

## See Also

- [`PairedFolder::get`](get.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="get.html">
    <span class="label">Previous</span>
    <span class="title">get</span>
  </a>
  <a class="next-link" href="spoiled.html">
    <span class="label">Next</span>
    <span class="title">spoiled</span>
  </a>
</div>
<!-- apiref:nav:end -->
