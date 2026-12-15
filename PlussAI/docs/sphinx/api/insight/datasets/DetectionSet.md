# `pluss::ai::insight::DetectionSet`

What every dataset of pictures with boxes gives.

## Signature

```cpp
explicit pluss::ai::insight::DetectionFolder::DetectionFolder(
    const std::string& root, pluss::ai::insight::DetectionOptions options = {});
pluss::ai::insight::CocoDetection::CocoDetection(
    const std::string& images, const std::string& annotations,
    pluss::ai::insight::DetectionOptions options = {});
```

## Construction

A `DetectionSet` is made through [`DetectionFolder`](DetectionFolder.md) for the YOLO layout or [`CocoDetection`](CocoDetection.md) for a COCO file; both give the methods below.

## State

A sample has three fields: the picture `[1, channels, height, width]`, `Float32` in 0 to 1; its objects `[M, 5]`, `Float32`, as `class, x1, y1, x2, y2` in pixels; and their number `[1]`, `Int64`. A batch puts the pictures side by side and the objects of all of them one after another, with the numbers telling whose are whose. Nothing is padded; [`split_objects`](split_objects.md) takes them apart again.

## Methods

| Method | What it gives |
| --- | --- |
| [`size`](DetectionSet/size.md) | The number of pictures. |
| [`get`](DetectionSet/get.md) | One picture, its objects and their number. |
| [`classes`](DetectionSet/classes.md) | The class names. |
| [`files`](DetectionSet/files.md) | The picture files, in order. |
| [`objects`](DetectionSet/objects.md) | The objects of one picture, as the file gives them. |

## Changelog

- **0.0.7** -- first documented.

## Practical Examples

### Example 1

A sample.

<!-- example: NodeV/reference/datasets/DetectionSet_1.cpp -->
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
  // The three fields of a sample: the picture, its objects (class, x1, y1, x2, y2) and their number.
  const insight::DetectionFolder folder("yolo");
  const auto sample = folder.get(1);
  std::cout << shape(sample.at(0)) << " " << shape(sample.at(1)) << " " << shape(sample.at(2)) << "\n";
  std::cout << values(sample.at(1)) << "\n" << values(sample.at(2)) << "\n";
}
```

Output

```text
[1, 3, 4, 6] [2, 5] [1]
1 0 0 3 4 0 3 0 6 4
2
```
<!-- /example -->

### Example 2

A batch, taken apart.

<!-- example: NodeV/reference/datasets/DetectionSet_2.cpp -->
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
  // A batch puts the pictures side by side and the objects one after another, with the numbers saying whose are whose.
  const insight::DetectionFolder data("yolo");
  pluss::loader::DataLoader loader(data, {.batch_size = 3});
  for (const auto& batch : loader) {
    std::cout << shape(batch.at(0)) << " " << shape(batch.at(1)) << " counts " << values(batch.at(2)) << "\n";
    for (const auto& objects : insight::split_objects(batch.at(1), batch.at(2))) std::cout << objects.boxes.size(0) << " objects\n";
  }
}
```

Output

```text
[3, 3, 4, 6] [3, 5] counts 1 2 0
1 objects
2 objects
0 objects
```
<!-- /example -->

### Example 3

From a COCO file.

<!-- example: NodeV/reference/datasets/DetectionSet_3.cpp -->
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

// Two pictures and a COCO file: categories dog (id 3) and cat (id 7); picture 10 has a cat, picture 20 a dog and a crowd.
void make_coco(const std::string& root) {
  make_pictures(root + "/images", 2);
  std::ofstream(root + "/annotations.json") << R"({
  "images": [{"id": 10, "file_name": "1.png"}, {"id": 20, "file_name": "2.png"}],
  "categories": [{"id": 7, "name": "cat"}, {"id": 3, "name": "dog"}],
  "annotations": [
    {"image_id": 10, "category_id": 7, "bbox": [1, 1, 3, 2], "iscrowd": 0},
    {"image_id": 20, "category_id": 3, "bbox": [0, 0, 2, 2], "iscrowd": 0},
    {"image_id": 20, "category_id": 3, "bbox": [0, 0, 6, 4], "iscrowd": 1}
  ]
})";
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
  // Two pictures and a COCO annotation file.
  make_coco("coco");
  // The same fields from a COCO file.
  const insight::CocoDetection folder("coco/images", "coco/annotations.json");
  const auto sample = folder.get(0);
  std::cout << shape(sample.at(0)) << " " << values(sample.at(1)) << " " << values(sample.at(2)) << "\n";
}
```

Output

```text
[1, 3, 4, 6] 1 1 1 4 3 1
```
<!-- /example -->

## See Also

- [`DetectionFolder`](DetectionFolder.md)
- [`CocoDetection`](CocoDetection.md)
- [`DetectionOptions`](DetectionOptions.md)
- [`split_objects`](split_objects.md)
- [`DetectionMetric`](../metrics/DetectionMetric.md)

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 1
:hidden:

DetectionSet/Introduction
DetectionSet/classes
DetectionSet/files
DetectionSet/get
DetectionSet/objects
DetectionSet/size
```
<!-- apiref:toctree:end -->
