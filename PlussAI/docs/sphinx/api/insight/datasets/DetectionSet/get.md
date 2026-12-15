<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b1e14643e376 -->

# `pluss::ai::insight::DetectionSet::get`

[Back to `pluss::ai::insight::DetectionSet`](../DetectionSet.md)

One picture, its objects and their number.

## Signature

```cpp
pluss::loader::DataBatch pluss::ai::insight::DetectionSet::get(std::int64_t index) const override;
```

## What It Does

Reads the picture, makes its boxes, applies the transform to both, drops boxes left thinner or shorter than a pixel with their classes, and returns the three fields.

## Parameters

`std::int64_t index`
: 0 to `size() - 1`.

## Returns

A `pluss::loader::DataBatch` of three fields: the picture, the objects `[M, 5]` and the number of objects `[1]`.

## Errors

A `pluss::Error` when `index` is out of range, a file cannot be read, or a transform adds or removes boxes.

## Practical Examples

### Example 1

A sample.

<!-- example: NodeV/reference/datasets/DetectionSet_get_1.cpp -->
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
  const auto sample = insight::DetectionFolder("yolo").get(0);
  std::cout << shape(sample.at(0)) << "\n" << values(sample.at(1)) << "\n" << values(sample.at(2)) << "\n";
}
```

Output

```text
[1, 3, 4, 6]
0 1.5 1 4.5 3
1
```
<!-- /example -->

### Example 2

No objects.

<!-- example: NodeV/reference/datasets/DetectionSet_get_2.cpp -->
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
  // A picture without a label file has no objects: [0, 5] and a count of 0.
  const auto sample = insight::DetectionFolder("yolo").get(2);
  std::cout << shape(sample.at(1)) << " " << values(sample.at(2)) << "\n";
}
```

Output

```text
[0, 5] 0
```
<!-- /example -->

### Example 3

A transform.

<!-- example: NodeV/reference/datasets/DetectionSet_get_3.cpp -->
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
  // A transform moves the boxes with the picture: here the picture is flipped, so the cat moves from the left to the right.
  const insight::DetectionFolder folder("yolo", {.transform = [](const pluss::Series& picture, const insight::Boxes& boxes) {
    return std::make_pair(insight::hflip(picture), insight::hflip(boxes));
  }});
  std::cout << values(insight::DetectionFolder("yolo").get(1).at(1)) << "\n" << values(folder.get(1).at(1)) << "\n";
}
```

Output

```text
1 0 0 3 4 0 3 0 6 4
1 3 0 6 4 0 0 0 3 4
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/datasets/DetectionSet_get_4.cpp -->
```cpp
#include <pluss/ai/insight.h>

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

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  // Three pictures with YOLO labels.
  make_yolo("yolo");
  const insight::DetectionFolder folder("yolo");
  attempt([&] { (void)folder.get(3); });
  const insight::DetectionFolder adding("yolo", {.transform = [](const pluss::Series& picture, const insight::Boxes& boxes) {
    return std::make_pair(picture, insight::Boxes{pluss::series::zeros({0, 4}, pluss::ScalarType::Float32), boxes.height, boxes.width});
  }});
  attempt([&] { (void)adding.get(0); });
}
```

Output

```text
insight::DetectionSet::get: index out of range. A position counts from 0 up to the length minus 1; size() gives the length.
insight::DetectionSet: a transform must move the boxes, not add or remove them
```
<!-- /example -->

## See Also

- [`DetectionSet::objects`](objects.md)
- [`split_objects`](../split_objects.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="files.html">
    <span class="label">Previous</span>
    <span class="title">files</span>
  </a>
  <a class="next-link" href="objects.html">
    <span class="label">Next</span>
    <span class="title">objects</span>
  </a>
</div>
<!-- apiref:nav:end -->
