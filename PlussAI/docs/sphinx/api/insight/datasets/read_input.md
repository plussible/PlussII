<!-- pluss-hand-authored -->

# `pluss::ai::insight::read_input`

Reads a picture as a model takes it.

## Signature

```cpp
pluss::Series pluss::ai::insight::read_input(
    const std::string& file, const pluss::ai::insight::ImageFolderOptions& options = {});
```

## What It Does

Reads one still picture, in the channels of `options.mode`, as `Float32` in 0 to 1, and applies `options.transform` when there is one. It is what [`ImageFolder`](ImageFolder.md) does for each sample, so use it to feed one picture to a model the way the dataset would.

## Parameters

`const std::string& file`
: A JPEG, PNG or WebP file.

`const pluss::ai::insight::ImageFolderOptions& options`
: The channels and an optional transform. See [`ImageFolderOptions`](ImageFolderOptions.md).

## Returns

A `Float32` Series `[channels, height, width]` in 0 to 1, or what the transform returns.

## Errors

A `pluss::Error` when the file cannot be read or decoded.

## Practical Examples

### Example 1

One picture.

<!-- example: NodeV/reference/datasets/read_input_1.cpp -->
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
  // A picture as a model takes it: Float32 in 0 to 1, [channels, height, width]. Picture 1 is flat grey 40 of 255.
  const auto image = insight::read_input("photos/cat/1.png");
  std::cout << shape(image) << " " << values(image.select(2, 0).select(1, 0)) << "\n";
}
```

Output

```text
[3, 4, 6] 0.15686275 0.15686275 0.15686275
```
<!-- /example -->

### Example 2

Grey.

<!-- example: NodeV/reference/datasets/read_input_2.cpp -->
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
  // Two classes of pictures: cat has 1.png and 2.png, dog has 3.png.
  make_pictures("photos/cat", 2);
  make_pictures("photos/dog", 1, 3);
  // mode decides the channels: one grey channel instead of three colours.
  const auto image = insight::read_input("photos/cat/1.png", {.mode = insight::ImageReadMode::Gray});
  std::cout << shape(image) << "\n";
}
```

Output

```text
[1, 4, 6]
```
<!-- /example -->

### Example 3

A transform.

<!-- example: NodeV/reference/datasets/read_input_3.cpp -->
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
  // Two classes of pictures: cat has 1.png and 2.png, dog has 3.png.
  make_pictures("photos/cat", 2);
  make_pictures("photos/dog", 1, 3);
  // transform is applied to the picture after it is read, here a resize so that files of different sizes can batch.
  const auto image = insight::read_input("photos/cat/1.png", {.transform = [](const pluss::Series& picture) { return insight::resize(picture, {2, 3}); }});
  std::cout << shape(image) << "\n";
}
```

Output

```text
[3, 2, 3]
```
<!-- /example -->

### Example 4

A file that is missing.

<!-- example: NodeV/reference/datasets/read_input_4.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt([] { (void)insight::read_input("no_such_file.png"); });
}
```

Output

```text
insight::load: cannot open 'no_such_file.png'
```
<!-- /example -->

## See Also

- [`ImageFolderOptions`](ImageFolderOptions.md)
- [`ImageFolder`](ImageFolder.md)
- [`load`](../io/load.md)
