# `pluss::ai::insight::PairedFolder`

A dataset of pairs of pictures: an input and the target a model should make from it.

## Signature

```cpp
explicit pluss::ai::insight::PairedFolder::PairedFolder(
    const std::string& root, pluss::ai::insight::PairedOptions options = {});
static pluss::ai::insight::PairedFolder pluss::ai::insight::PairedFolder::spoiled(
    const std::string& root,
    std::function<pluss::Series(const pluss::Series&)> spoil,
    pluss::ai::insight::PairedOptions options = {});
```

## Construction

The constructor takes ready pairs: `root/inputs/7.png` goes with the file of the same name, whatever its extension, in `root/targets`. [`spoiled`](PairedFolder/spoiled.md) takes only targets and makes each input from its target as it is read. It raises a `pluss::Error` when a subfolder is missing, there is no picture, an input has no target, or two targets have the same name.

## State

Inputs are sorted by file name. A sample is its input `[1, channels, height, width]` and its target `[1, channels, height', width']`, both `Float32` in 0 to 1; their sizes may differ.

## Methods

| Method | What it gives |
| --- | --- |
| [`size`](PairedFolder/size.md) | The number of pairs. |
| [`get`](PairedFolder/get.md) | One input and its target. |
| [`files`](PairedFolder/files.md) | The target files, in order. |
| [`spoiled`](PairedFolder/spoiled.md) | Pairs made from targets alone. |

## Changelog

- **0.0.7** -- first documented.

## Practical Examples

### Example 1

Listing pairs.

<!-- example: NodeV/reference/datasets/PairedFolder_1.cpp -->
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
  const insight::PairedFolder folder("pairs");
  std::cout << folder.size() << " pairs\n";
  const auto sample = folder.get(0);
  std::cout << values(sample.at(0).select(3, 0).select(2, 0)) << " -> " << values(sample.at(1).select(3, 0).select(2, 0)) << "\n";
}
```

Output

```text
2 pairs
0.15686275 0.15686275 0.15686275 -> 0.3137255 0.3137255 0.3137255
```
<!-- /example -->

### Example 2

In batches.

<!-- example: NodeV/reference/datasets/PairedFolder_2.cpp -->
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
  const insight::PairedFolder data("pairs");
  pluss::loader::DataLoader loader(data, {.batch_size = 2});
  for (const auto& batch : loader) std::cout << "inputs " << shape(batch.at(0)) << " targets " << shape(batch.at(1)) << "\n";
}
```

Output

```text
inputs [2, 3, 4, 6] targets [2, 3, 4, 6]
```
<!-- /example -->

### Example 3

Other extensions.

<!-- example: NodeV/reference/datasets/PairedFolder_3.cpp -->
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
  // Targets may be named with any extension: the input 1.png goes with targets/1.jpg.
  std::filesystem::remove("pairs/targets/1.png");
  insight::save("pairs/targets/1.jpg", pluss::series::full({3, 4, 6}, 90.0, pluss::ScalarType::UInt8));
  std::cout << insight::PairedFolder("pairs").size() << "\n";
}
```

Output

```text
2
```
<!-- /example -->

### Example 4

Folders that are refused.

<!-- example: NodeV/reference/datasets/PairedFolder_4.cpp -->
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
  make_pictures("lonely/inputs", 1);
  std::filesystem::create_directories("lonely/targets");
  attempt([] { const insight::PairedFolder folder("no_such_folder"); });
  attempt([] { const insight::PairedFolder folder("lonely"); });
}
```

Output

```text
insight::PairedFolder: no_such_folder needs inputs/ and targets/ subfolders
insight::PairedFolder: lonely/inputs/1.png has no target
```
<!-- /example -->

## See Also

- [`PairedOptions`](PairedOptions.md)
- [`random::resized_crop`](../random/resized_crop.md)

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 1
:hidden:

PairedFolder/Introduction
PairedFolder/files
PairedFolder/get
PairedFolder/size
PairedFolder/spoiled
```
<!-- apiref:toctree:end -->
