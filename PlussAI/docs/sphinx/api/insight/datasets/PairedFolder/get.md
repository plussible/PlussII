<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b5966fb66863 -->

# `pluss::ai::insight::PairedFolder::get`

[Back to `pluss::ai::insight::PairedFolder`](../PairedFolder.md)

One input and its target.

## Signature

```cpp
pluss::loader::DataBatch pluss::ai::insight::PairedFolder::get(std::int64_t index) const override;
```

## What It Does

Reads the input and the target, or the target and an input made from it, applies the transform to both, and returns them.

## Parameters

`std::int64_t index`
: 0 to `size() - 1`.

## Returns

A `pluss::loader::DataBatch` of two fields: the input `[1, channels, height, width]` and the target `[1, channels, height', width']`.

## Errors

A `pluss::Error` when `index` is out of range or a file cannot be read.

## Practical Examples

### Example 1

A sample.

<!-- example: NodeV/reference/datasets/PairedFolder_get_1.cpp -->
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

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Two inputs and their targets of the same names.
  make_pictures("pairs/inputs", 2);
  make_pictures("pairs/targets", 2, 1, 80.0);
  const auto sample = insight::PairedFolder("pairs").get(1);
  std::cout << shape(sample.at(0)) << " " << shape(sample.at(1)) << "\n";
}
```

Output

```text
[1, 3, 4, 6] [1, 3, 4, 6]
```
<!-- /example -->

### Example 2

Its values.

<!-- example: NodeV/reference/datasets/PairedFolder_get_2.cpp -->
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

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Two inputs and their targets of the same names.
  make_pictures("pairs/inputs", 2);
  make_pictures("pairs/targets", 2, 1, 80.0);
  // The target is picture 2 as it was written (80 * 2 = 160 of 255); the input is 80 of 255.
  const auto sample = insight::PairedFolder("pairs").get(1);
  std::cout << values(sample.at(0).select(3, 0).select(2, 0)) << " " << values(sample.at(1).select(3, 0).select(2, 0)) << "\n";
}
```

Output

```text
0.3137255 0.3137255 0.3137255 0.627451 0.627451 0.627451
```
<!-- /example -->

### Example 3

Different sizes.

<!-- example: NodeV/reference/datasets/PairedFolder_get_3.cpp -->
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

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Two inputs and their targets of the same names.
  make_pictures("pairs/inputs", 2);
  make_pictures("pairs/targets", 2, 1, 80.0);
  // The sizes of input and target may differ: the targets here are twice as large.
  for (int k = 1; k <= 2; ++k) insight::save("pairs/targets/" + std::to_string(k) + ".png", pluss::series::full({3, 8, 12}, 100.0, pluss::ScalarType::UInt8));
  const auto sample = insight::PairedFolder("pairs").get(0);
  std::cout << shape(sample.at(0)) << " " << shape(sample.at(1)) << "\n";
}
```

Output

```text
[1, 3, 4, 6] [1, 3, 8, 12]
```
<!-- /example -->

### Example 4

An index that is refused.

<!-- example: NodeV/reference/datasets/PairedFolder_get_4.cpp -->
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
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  // Two inputs and their targets of the same names.
  make_pictures("pairs/inputs", 2);
  make_pictures("pairs/targets", 2, 1, 80.0);
  const insight::PairedFolder folder("pairs");
  attempt([&] { (void)folder.get(2); });
}
```

Output

```text
insight::PairedFolder::get: index out of range. A position counts from 0 up to the length minus 1; size() gives the length.
```
<!-- /example -->

## See Also

- [`PairedFolder::spoiled`](spoiled.md)
- [`PairedOptions`](../PairedOptions.md)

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
