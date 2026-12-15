# `pluss::ai::insight::CocoDetection`

A dataset of pictures with a COCO annotation file.

## Signature

```cpp
pluss::ai::insight::CocoDetection::CocoDetection(
    const std::string& images, const std::string& annotations,
    pluss::ai::insight::DetectionOptions options = {});
```

## Construction

Give the folder of the pictures and the annotation file. The classes are the file's categories in the order of their ids, the pictures are its images in the order of the file, and annotations marked as crowds are left out. It raises a `pluss::Error` when the file cannot be read, a picture is missing, an annotation names a picture or category that is not there, or a box does not have four numbers.

## State

It has the methods of [`DetectionSet`](DetectionSet.md).

## Methods

| Method | What it gives |
| --- | --- |


## Changelog

- **0.0.7** -- first documented.

## Practical Examples

### Example 1

Listing a dataset.

<!-- example: NodeV/reference/datasets/CocoDetection_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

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

int main() {
  // Two pictures and a COCO annotation file.
  make_coco("coco");
  const insight::CocoDetection folder("coco/images", "coco/annotations.json");
  std::cout << folder.size() << " pictures, classes:";
  for (const auto& name : folder.classes()) std::cout << " " << name;
  std::cout << "\n";
}
```

Output

```text
2 pictures, classes: dog cat
```
<!-- /example -->

### Example 2

Boxes in pixels.

<!-- example: NodeV/reference/datasets/CocoDetection_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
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

int main() {
  // Two pictures and a COCO annotation file.
  make_coco("coco");
  // COCO writes boxes as x, y, width, height; they come as corners in pixels. Picture 1 has a cat at (1, 1), 3 wide and 2 tall.
  const insight::CocoDetection folder("coco/images", "coco/annotations.json");
  const auto objects = folder.objects(0);
  std::cout << values(objects.boxes) << " class " << values(objects.labels) << " = " << folder.classes()[objects.labels.items<std::int64_t>()[0]] << "\n";
}
```

Output

```text
1 1 4 3 class 1 = cat
```
<!-- /example -->

### Example 3

Files that are refused.

<!-- example: NodeV/reference/datasets/CocoDetection_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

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

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  // Two pictures and a COCO annotation file.
  make_coco("coco");
  attempt([] { const insight::CocoDetection folder("coco/images", "no_such_file.json"); });
  attempt([] { const insight::CocoDetection folder("elsewhere", "coco/annotations.json"); });
}
```

Output

```text
insight::CocoDetection: cannot read no_such_file.json
insight::CocoDetection: no picture elsewhere/1.png
```
<!-- /example -->

## See Also

- [`DetectionSet`](DetectionSet.md)
- [`DetectionOptions`](DetectionOptions.md)
- [`DetectionFolder`](DetectionFolder.md)

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->
