# `pluss::ai::insight::ImageFolderOptions`

How [`ImageFolder`](ImageFolder.md) and [`read_input`](read_input.md) read pictures.

## Fields

### `mode`

`pluss::ai::insight::ImageReadMode`, default `Rgb`. Every file is read with these channels, so that pictures batch.

### `transform`

`std::function<pluss::Series(const pluss::Series&)>`, default none. Applied to each picture after it is read, as `Float32` in 0 to 1, for instance a resize when the files differ in size.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeV/reference/datasets/ImageFolderOptions_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const insight::ImageFolderOptions defaults;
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

<!-- example: NodeV/reference/datasets/ImageFolderOptions_2.cpp -->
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
  // mode: every file is read with these channels, so that they batch.
  for (const auto mode : {insight::ImageReadMode::Rgb, insight::ImageReadMode::Gray}) {
    const insight::ImageFolder folder("photos", {.mode = mode});
    std::cout << shape(folder.get(0).at(0)) << "\n";
  }
}
```

Output

```text
[1, 3, 4, 6]
[1, 1, 4, 6]
```
<!-- /example -->

### Example 3

A transform.

<!-- example: NodeV/reference/datasets/ImageFolderOptions_3.cpp -->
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
  // transform: applied to each picture after it is read, as Float32 in 0 to 1.
  const insight::ImageFolder folder("photos", {.transform = [](const pluss::Series& picture) { return picture * 0.5f; }});
  std::cout << values(folder.get(2).at(0).select(3, 0).select(2, 0)) << " instead of " << values(insight::read_input("photos/dog/3.png").select(2, 0).select(1, 0)) << "\n";
}
```

Output

```text
0.23529413 0.23529413 0.23529413 instead of 0.47058827 0.47058827 0.47058827
```
<!-- /example -->

## See Also

- [`ImageFolder`](ImageFolder.md)
- [`read_input`](read_input.md)
- [`ImageReadMode`](../io/ImageReadMode.md)
