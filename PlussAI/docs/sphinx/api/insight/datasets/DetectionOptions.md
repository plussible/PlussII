# `pluss::ai::insight::DetectionOptions`

How [`DetectionFolder`](DetectionFolder.md) and [`CocoDetection`](CocoDetection.md) read their pictures.

## Fields

### `mode`

`pluss::ai::insight::ImageReadMode`, default `Rgb`. The channels of the pictures.

### `transform`

`std::function<std::pair<pluss::Series, pluss::ai::insight::Boxes>(const pluss::Series&, const pluss::ai::insight::Boxes&)>`, default none. Applied to each picture (`Float32` in 0 to 1) and its boxes together, e.g. a resize to one size so that pictures batch, or a flip of both. Boxes left narrower or shorter than a pixel are dropped, with their classes. It must move the boxes, not add or remove any.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeV/reference/datasets/DetectionOptions_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const insight::DetectionOptions defaults;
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

<!-- example: NodeV/reference/datasets/DetectionOptions_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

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

// Three pictures with YOLO labels: 1 has a cat in the middle, 2 has a dog on the left and a cat on the right, 3 has no label file.
void make_yolo(const std::string& root) {
  make_pictures(root + "/images", 3);
  std::filesystem::create_directories(root + "/labels");
  std::ofstream(root + "/labels/1.txt") << "0 0.5 0.5 0.5 0.5\n";
  std::ofstream(root + "/labels/2.txt") << "1 0.25 0.5 0.5 1.0\n0 0.75 0.5 0.5 1.0\n";
  std::ofstream(root + "/classes.txt") << "cat\ndog\n";
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Three pictures with YOLO labels.
  make_yolo("yolo");
  const insight::DetectionFolder folder("yolo", {.mode = insight::ImageReadMode::Gray});
  std::cout << shape(folder.get(0).at(0)) << "\n";
}
```

Output

```text
[1, 1, 4, 6]
```
<!-- /example -->

### Example 3

A resize.

<!-- example: NodeV/reference/datasets/DetectionOptions_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <filesystem>
#include <fstream>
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

// Three pictures with YOLO labels: 1 has a cat in the middle, 2 has a dog on the left and a cat on the right, 3 has no label file.
void make_yolo(const std::string& root) {
  make_pictures(root + "/images", 3);
  std::filesystem::create_directories(root + "/labels");
  std::ofstream(root + "/labels/1.txt") << "0 0.5 0.5 0.5 0.5\n";
  std::ofstream(root + "/labels/2.txt") << "1 0.25 0.5 0.5 1.0\n0 0.75 0.5 0.5 1.0\n";
  std::ofstream(root + "/classes.txt") << "cat\ndog\n";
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
  // Three pictures with YOLO labels.
  make_yolo("yolo");
  // transform takes the picture and its boxes together: here a resize to 8 x 12, which moves the boxes with it.
  const insight::DetectionFolder folder("yolo", {.transform = [](const pluss::Series& picture, const insight::Boxes& boxes) {
    return std::make_pair(insight::resize(picture, {8, 12}), insight::resize(boxes, {8, 12}));
  }});
  const auto sample = folder.get(0);
  std::cout << shape(sample.at(0)) << "\n" << values(sample.at(1)) << "\n";
}
```

Output

```text
[1, 3, 8, 12]
0 3 2 9 6
```
<!-- /example -->

### Example 4

Boxes that disappear.

<!-- example: NodeV/reference/datasets/DetectionOptions_4.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <filesystem>
#include <fstream>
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

// Three pictures with YOLO labels: 1 has a cat in the middle, 2 has a dog on the left and a cat on the right, 3 has no label file.
void make_yolo(const std::string& root) {
  make_pictures(root + "/images", 3);
  std::filesystem::create_directories(root + "/labels");
  std::ofstream(root + "/labels/1.txt") << "0 0.5 0.5 0.5 0.5\n";
  std::ofstream(root + "/labels/2.txt") << "1 0.25 0.5 0.5 1.0\n0 0.75 0.5 0.5 1.0\n";
  std::ofstream(root + "/classes.txt") << "cat\ndog\n";
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Three pictures with YOLO labels.
  make_yolo("yolo");
  // Boxes left thinner or shorter than a pixel are dropped with their classes: a resize to 1 x 1 leaves nothing.
  const insight::DetectionFolder folder("yolo", {.transform = [](const pluss::Series& picture, const insight::Boxes& boxes) {
    return std::make_pair(insight::resize(picture, {1, 1}), insight::resize(boxes, {1, 1}));
  }});
  std::cout << values(folder.get(1).at(2)) << "\n";
}
```

Output

```text
0
```
<!-- /example -->

## See Also

- [`Boxes`](../geometry/Boxes.md)
- [`DetectionSet`](DetectionSet.md)
