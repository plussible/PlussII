<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7314679e6b68 -->

# `pluss::ai::insight::PairedFolder::spoiled`

[Back to `pluss::ai::insight::PairedFolder`](../PairedFolder.md)

Pairs made from targets alone.

## Signature

```cpp
static pluss::ai::insight::PairedFolder pluss::ai::insight::PairedFolder::spoiled(
    const std::string& root,
    std::function<pluss::Series(const pluss::Series&)> spoil,
    pluss::ai::insight::PairedOptions options = {});
```

## What It Does

Takes the pictures wherever they sit below `root` as the targets, and makes each input as it is read by calling `spoil` on the target, which is `Float32` in 0 to 1. Use it when the inputs can be made from the targets: noise added, a picture shrunk, colour taken away. Because the input is made at every read, random spoilers give different inputs each epoch.

## Parameters

`const std::string& root`
: A folder with pictures anywhere below it.

`std::function<pluss::Series(const pluss::Series&)> spoil`
: Makes the input from the target.

`pluss::ai::insight::PairedOptions options`
: Channels and a transform of the pair, applied after `spoil`.

## Returns

A `PairedFolder`.

## Errors

A `pluss::Error` when `spoil` is empty, `root` is not a folder, or it has no picture.

## Practical Examples

### Example 1

Dimmed inputs.

<!-- example: NodeV/reference/datasets/PairedFolder_spoiled_1.cpp -->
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
  // The pictures below the folder are the targets; the input is the target with its values halved.
  make_pictures("clean", 2);
  const auto folder = insight::PairedFolder::spoiled("clean", [](const pluss::Series& target) { return target * 0.5f; });
  const auto sample = folder.get(0);
  std::cout << values(sample.at(0).select(3, 0).select(2, 0)) << " " << values(sample.at(1).select(3, 0).select(2, 0)) << "\n";
}
```

Output

```text
0.078431375 0.078431375 0.078431375 0.15686275 0.15686275 0.15686275
```
<!-- /example -->

### Example 2

Fresh noise.

<!-- example: NodeV/reference/datasets/PairedFolder_spoiled_2.cpp -->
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
  // Noise is made fresh each time a sample is read, so reading twice gives two different inputs from one target.
  make_pictures("clean", 1);
  const auto folder = insight::PairedFolder::spoiled("clean", [](const pluss::Series& target) { return target + pluss::series::randn(target.sizes()) * 0.1f; });
  pluss::rng_seed(3);
  std::cout << folder.get(0).at(0).equal(folder.get(0).at(0)) << " " << folder.get(0).at(1).equal(folder.get(0).at(1)) << "\n";
}
```

Output

```text
0 1
```
<!-- /example -->

### Example 3

Shrinking.

<!-- example: NodeV/reference/datasets/PairedFolder_spoiled_3.cpp -->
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
  // Shrinking: the input is a quarter of the size of the target, as in super-resolution.
  make_pictures("clean", 1);
  const auto folder = insight::PairedFolder::spoiled("clean", [](const pluss::Series& target) { return insight::resize(target, {2, 3}); });
  const auto sample = folder.get(0);
  std::cout << shape(sample.at(0)) << " -> " << shape(sample.at(1)) << "\n";
}
```

Output

```text
[1, 3, 2, 3] -> [1, 3, 4, 6]
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/datasets/PairedFolder_spoiled_4.cpp -->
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
  make_pictures("clean", 1);
  std::filesystem::create_directories("bare");
  attempt([] { (void)insight::PairedFolder::spoiled("clean", {}); });
  attempt([] { (void)insight::PairedFolder::spoiled("no_such_folder", [](const pluss::Series& t) { return t; }); });
  attempt([] { (void)insight::PairedFolder::spoiled("bare", [](const pluss::Series& t) { return t; }); });
}
```

Output

```text
insight::PairedFolder::spoiled: no function to make the inputs
insight::PairedFolder: no_such_folder is not a folder
insight::PairedFolder: no images below bare
```
<!-- /example -->

## See Also

- [`PairedFolder`](../PairedFolder.md)
- [`PairedOptions`](../PairedOptions.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="size.html">
    <span class="label">Previous</span>
    <span class="title">size</span>
  </a>
</div>
<!-- apiref:nav:end -->
