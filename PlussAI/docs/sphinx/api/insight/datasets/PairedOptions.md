# `pluss::ai::insight::PairedOptions`

How [`PairedFolder`](PairedFolder.md) reads its pictures.

## Fields

### `mode`

`pluss::ai::insight::ImageReadMode`, default `Rgb`. The channels of inputs and targets.

### `transform`

`std::function<std::pair<pluss::Series, pluss::Series>(const pluss::Series&, const pluss::Series&)>`, default none. Applied to each input and its target together, both `Float32` in 0 to 1, e.g. a flip of both or a matching crop.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeV/reference/datasets/PairedOptions_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const insight::PairedOptions defaults;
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

<!-- example: NodeV/reference/datasets/PairedOptions_2.cpp -->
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
  const insight::PairedFolder folder("pairs", {.mode = insight::ImageReadMode::Gray});
  std::cout << shape(folder.get(0).at(0)) << " " << shape(folder.get(0).at(1)) << "\n";
}
```

Output

```text
[1, 1, 4, 6] [1, 1, 4, 6]
```
<!-- /example -->

### Example 3

A matching crop.

<!-- example: NodeV/reference/datasets/PairedOptions_3.cpp -->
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

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Two inputs and their targets of the same names.
  make_pictures("pairs/inputs", 2);
  make_pictures("pairs/targets", 2, 1, 80.0);
  // transform takes the input and the target together: here the same crop of both.
  const insight::PairedFolder folder("pairs", {.transform = [](const pluss::Series& input, const pluss::Series& target) {
    return std::make_pair(insight::crop(input, 0, 0, 2, 3), insight::crop(target, 0, 0, 2, 3));
  }});
  std::cout << shape(folder.get(0).at(0)) << " " << shape(folder.get(0).at(1)) << "\n";
}
```

Output

```text
[1, 3, 2, 3] [1, 3, 2, 3]
```
<!-- /example -->

## See Also

- [`PairedFolder`](PairedFolder.md)
