<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 96adadecf196 -->

# `pluss::ai::insight::DetectionSet::files`

[Back to `pluss::ai::insight::DetectionSet`](../DetectionSet.md)

The picture files, in order.

## Signature

```cpp
const std::vector<std::string>& pluss::ai::insight::DetectionSet::files() const noexcept;
```

## What It Does

The path of each picture, in the order of the samples.

## Parameters

It takes none.

## Returns

A reference to the list; it lasts as long as the dataset.

## Errors

It does not fail.

## Practical Examples

### Example 1

A folder.

<!-- example: NodeV/reference/datasets/DetectionSet_files_1.cpp -->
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

// Three pictures with YOLO labels: 1 has a cat in the middle, 2 has a dog on the left and a cat on the right, 3 has no label file.
void make_yolo(const std::string& root) {
  make_pictures(root + "/images", 3);
  std::filesystem::create_directories(root + "/labels");
  std::ofstream(root + "/labels/1.txt") << "0 0.5 0.5 0.5 0.5\n";
  std::ofstream(root + "/labels/2.txt") << "1 0.25 0.5 0.5 1.0\n0 0.75 0.5 0.5 1.0\n";
  std::ofstream(root + "/classes.txt") << "cat\ndog\n";
}

int main() {
  // Three pictures with YOLO labels.
  make_yolo("yolo");
  const insight::DetectionFolder listed("yolo");
  for (const auto& file : listed.files()) std::cout << file << "\n";
}
```

Output

```text
yolo/images/1.png
yolo/images/2.png
yolo/images/3.png
```
<!-- /example -->

### Example 2

A COCO file.

<!-- example: NodeV/reference/datasets/DetectionSet_files_2.cpp -->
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
  // From a COCO file the pictures are in the order of the file's image list.
  const insight::CocoDetection listed("coco/images", "coco/annotations.json");
  for (const auto& file : listed.files()) std::cout << file << "\n";
}
```

Output

```text
coco/images/1.png
coco/images/2.png
```
<!-- /example -->

### Example 3

A sample's file.

<!-- example: NodeV/reference/datasets/DetectionSet_files_3.cpp -->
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

int main() {
  // Three pictures with YOLO labels.
  make_yolo("yolo");
  const insight::DetectionFolder folder("yolo");
  std::cout << folder.files()[1] << " has " << values(folder.get(1).at(2)) << " objects\n";
}
```

Output

```text
yolo/images/2.png has 2 objects
```
<!-- /example -->

## See Also

- [`DetectionSet::get`](get.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="classes.html">
    <span class="label">Previous</span>
    <span class="title">classes</span>
  </a>
  <a class="next-link" href="get.html">
    <span class="label">Next</span>
    <span class="title">get</span>
  </a>
</div>
<!-- apiref:nav:end -->
