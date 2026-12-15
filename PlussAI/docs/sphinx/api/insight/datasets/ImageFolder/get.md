<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 362d9e6be7d1 -->

# `pluss::ai::insight::ImageFolder::get`

[Back to `pluss::ai::insight::ImageFolder`](../ImageFolder.md)

One picture and its class number.

## Signature

```cpp
pluss::loader::DataBatch pluss::ai::insight::ImageFolder::get(std::int64_t index) const override;
```

## What It Does

Reads the file at `index`, in the channels of the options, converts it to `Float32` in 0 to 1, applies the transform, and pairs it with its class number. A `DataLoader` calls it for each sample of a batch.

## Parameters

`std::int64_t index`
: 0 to `size() - 1`.

## Returns

A `pluss::loader::DataBatch` of two fields: the picture `[1, channels, height, width]` and the class number `[1]`, `Int64`.

## Errors

A `pluss::Error` when `index` is out of range or the file cannot be read.

## Practical Examples

### Example 1

A sample.

<!-- example: NodeV/reference/datasets/ImageFolder_get_1.cpp -->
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

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Two classes of pictures: cat has 1.png and 2.png, dog has 3.png.
  make_pictures("photos/cat", 2);
  make_pictures("photos/dog", 1, 3);
  const insight::ImageFolder folder("photos");
  const auto sample = folder.get(2);
  std::cout << shape(sample.at(0)) << " class " << values(sample.at(1)) << "\n";
}
```

Output

```text
[1, 3, 4, 6] class 1
```
<!-- /example -->

### Example 2

Its values.

<!-- example: NodeV/reference/datasets/ImageFolder_get_2.cpp -->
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
  // Two classes of pictures: cat has 1.png and 2.png, dog has 3.png.
  make_pictures("photos/cat", 2);
  make_pictures("photos/dog", 1, 3);
  // The picture is Float32 in 0 to 1: picture 3 is flat grey 120 of 255.
  const insight::ImageFolder folder("photos");
  std::cout << values(folder.get(2).at(0).select(3, 0).select(2, 0)) << " " << 120.0 / 255.0 << "\n";
}
```

Output

```text
0.47058827 0.47058827 0.47058827 0.470588
```
<!-- /example -->

### Example 3

Every class number.

<!-- example: NodeV/reference/datasets/ImageFolder_get_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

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

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Two classes of pictures: cat has 1.png and 2.png, dog has 3.png.
  make_pictures("photos/cat", 2);
  make_pictures("photos/dog", 1, 3);
  // The class number of each sample.
  const insight::ImageFolder folder("photos");
  for (std::int64_t i = 0; i < folder.size(); ++i) std::cout << folder.files()[i] << " -> " << values(folder.get(i).at(1)) << "\n";
}
```

Output

```text
photos/cat/1.png -> 0
photos/cat/2.png -> 0
photos/dog/3.png -> 1
```
<!-- /example -->

### Example 4

Indices that are refused.

<!-- example: NodeV/reference/datasets/ImageFolder_get_4.cpp -->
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
  // Two classes of pictures: cat has 1.png and 2.png, dog has 3.png.
  make_pictures("photos/cat", 2);
  make_pictures("photos/dog", 1, 3);
  const insight::ImageFolder folder("photos");
  attempt([&] { (void)folder.get(3); });
  attempt([&] { (void)folder.get(-1); });
}
```

Output

```text
insight::ImageFolder::get: index out of range. A position counts from 0 up to the length minus 1; size() gives the length.
insight::ImageFolder::get: index out of range. A position counts from 0 up to the length minus 1; size() gives the length.
```
<!-- /example -->

## See Also

- [`ImageFolder::classes`](classes.md)
- [`read_input`](../read_input.md)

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
