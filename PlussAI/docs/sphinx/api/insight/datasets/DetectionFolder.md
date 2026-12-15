# `pluss::ai::insight::DetectionFolder`

A dataset of pictures with YOLO labels.

## Signature

```cpp
explicit pluss::ai::insight::DetectionFolder::DetectionFolder(
    const std::string& root, pluss::ai::insight::DetectionOptions options = {});
```

## Construction

Point it at a folder with `images/`: `root/images/7.jpg` goes with `root/labels/7.txt`, one object per line as `class centre_x centre_y width height`, the last four as shares of the picture's width and height. A picture without a label file has no objects. `root/classes.txt`, one name per line, names the classes; without it they are named by their numbers. It raises a `pluss::Error` when `images/` is missing or empty, a line is not understood, or a label names a class beyond `classes.txt`.

## State

It has the methods of [`DetectionSet`](DetectionSet.md). Pictures are sorted by file name.

## Methods

| Method | What it gives |
| --- | --- |


## Changelog

- **0.0.7** -- first documented.

## Practical Examples

### Example 1

Listing a folder.

<!-- example: NodeV/reference/datasets/DetectionFolder_1.cpp -->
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
  const insight::DetectionFolder folder("yolo");
  std::cout << folder.size() << " pictures, classes:";
  for (const auto& name : folder.classes()) std::cout << " " << name;
  std::cout << "\n";
}
```

Output

```text
3 pictures, classes: cat dog
```
<!-- /example -->

### Example 2

Labels in pixels.

<!-- example: NodeV/reference/datasets/DetectionFolder_2.cpp -->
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
  // The centre and size of the labels, in shares of the picture, become corners in pixels: 0.5 0.5 0.5 0.5 on a 6 x 4 picture.
  std::cout << values(insight::DetectionFolder("yolo").objects(0).boxes) << "\n";
}
```

Output

```text
1.5 1 4.5 3
```
<!-- /example -->

### Example 3

Folders that are refused.

<!-- example: NodeV/reference/datasets/DetectionFolder_3.cpp -->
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
  std::ofstream("yolo/labels/3.txt") << "zero not a number\n";
  attempt([] { const insight::DetectionFolder folder("no_such_folder"); });
  attempt([] { const insight::DetectionFolder folder("yolo"); });
}
```

Output

```text
insight::DetectionFolder: no_such_folder needs an images/ subfolder
insight::DetectionFolder: bad line in yolo/labels/3.txt: zero not a number
```
<!-- /example -->

## See Also

- [`DetectionSet`](DetectionSet.md)
- [`DetectionOptions`](DetectionOptions.md)
- [`CocoDetection`](CocoDetection.md)

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->
