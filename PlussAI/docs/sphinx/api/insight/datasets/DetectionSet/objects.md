<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 972ea1e7668d -->

# `pluss::ai::insight::DetectionSet::objects`

[Back to `pluss::ai::insight::DetectionSet`](../DetectionSet.md)

The objects of one picture, as the file gives them.

## Signature

```cpp
pluss::ai::insight::ops::Objects pluss::ai::insight::DetectionSet::objects(std::int64_t index) const;
```

## What It Does

The boxes and class numbers of one picture in pixels, before any transform, without reading the picture itself except to learn its size when the file gives boxes as shares of it. Use it to count or look at the labels of a dataset.

## Parameters

`std::int64_t index`
: 0 to `size() - 1`.

## Returns

An [`ops::Objects`](../../ops/Objects.md) with boxes `[M, 4]` and labels `[M]`; `scores` is empty.

## Errors

A `pluss::Error` when `index` is out of range.

## Practical Examples

### Example 1

One picture's objects.

<!-- example: NodeV/reference/datasets/DetectionSet_objects_1.cpp -->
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
  // The objects of picture 2 in pixels, as the file gives them: [N, 4] corners and the class numbers.
  const auto objects = insight::DetectionFolder("yolo").objects(1);
  std::cout << values(objects.boxes) << "\n" << values(objects.labels) << "\n";
}
```

Output

```text
0 0 3 4 3 0 6 4
1 0
```
<!-- /example -->

### Example 2

Before the transform.

<!-- example: NodeV/reference/datasets/DetectionSet_objects_2.cpp -->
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
  // Unlike get, no transform has been applied and the picture is not returned.
  const insight::DetectionFolder folder("yolo", {.transform = [](const pluss::Series& picture, const insight::Boxes& boxes) {
    return std::make_pair(insight::resize(picture, {8, 12}), insight::resize(boxes, {8, 12}));
  }});
  std::cout << values(folder.objects(0).boxes) << " | " << values(folder.get(0).at(1)) << "\n";
}
```

Output

```text
1.5 1 4.5 3 | 0 3 2 9 6
```
<!-- /example -->

### Example 3

A COCO file.

<!-- example: NodeV/reference/datasets/DetectionSet_objects_3.cpp -->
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

int main() {
  // Two pictures and a COCO annotation file.
  make_coco("coco");
  // The crowd annotation of picture 2 is left out.
  const insight::CocoDetection folder("coco/images", "coco/annotations.json");
  std::cout << folder.objects(1).boxes.size(0) << " " << values(folder.objects(1).boxes) << "\n";
}
```

Output

```text
1 0 0 2 2
```
<!-- /example -->

### Example 4

An index that is refused.

<!-- example: NodeV/reference/datasets/DetectionSet_objects_4.cpp -->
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
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  // Three pictures with YOLO labels.
  make_yolo("yolo");
  attempt([] { (void)insight::DetectionFolder("yolo").objects(5); });
}
```

Output

```text
insight::DetectionSet: index out of range. A position counts from 0 up to the length minus 1; size() gives the length.
```
<!-- /example -->

## See Also

- [`DetectionSet::get`](get.md)
- [`ops::Objects`](../../ops/Objects.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="get.html">
    <span class="label">Previous</span>
    <span class="title">get</span>
  </a>
  <a class="next-link" href="size.html">
    <span class="label">Next</span>
    <span class="title">size</span>
  </a>
</div>
<!-- apiref:nav:end -->
