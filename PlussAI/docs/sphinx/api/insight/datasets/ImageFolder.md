# `pluss::ai::insight::ImageFolder`

A dataset of pictures sorted into one folder per class.

## Signature

```cpp
explicit pluss::ai::insight::ImageFolder::ImageFolder(
    const std::string& root, pluss::ai::insight::ImageFolderOptions options = {});
```

## Construction

Point it at a folder whose subfolders are the classes, such as `root/cat/1.png` and `root/dog/7.jpg`. JPEG, PNG and WebP files are found at any depth below a class. Construction lists the files; each picture is read when a sample is asked for. It raises a `pluss::Error` when the folder is missing, has no subfolders, or a class has no picture.

## State

Classes are the subfolder names in sorted order, and files are sorted within each class. A sample is its picture `[1, channels, height, width]`, `Float32` in 0 to 1, and its class number `[1]`.

## Methods

| Method | What it gives |
| --- | --- |
| [`size`](ImageFolder/size.md) | The number of pictures. |
| [`get`](ImageFolder/get.md) | One picture and its class number. |
| [`classes`](ImageFolder/classes.md) | The class names. |
| [`files`](ImageFolder/files.md) | The files, in order. |

## Changelog

- **0.0.7** -- first documented.

## Practical Examples

### Example 1

Listing a folder.

<!-- example: NodeV/reference/datasets/ImageFolder_1.cpp -->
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
  // Two classes of pictures: cat has 1.png and 2.png, dog has 3.png.
  make_pictures("photos/cat", 2);
  make_pictures("photos/dog", 1, 3);
  const insight::ImageFolder folder("photos");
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

In batches.

<!-- example: NodeV/reference/datasets/ImageFolder_2.cpp -->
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
  // In batches, with a loader.
  const insight::ImageFolder folder("photos");
  pluss::loader::DataLoader loader(folder, {.batch_size = 2});
  for (const auto& batch : loader) std::cout << "pictures " << shape(batch.at(0)) << " labels " << shape(batch.at(1)) << "\n";
}
```

Output

```text
pictures [2, 3, 4, 6] labels [2]
pictures [1, 3, 4, 6] labels [1]
```
<!-- /example -->

### Example 3

Reading options.

<!-- example: NodeV/reference/datasets/ImageFolder_3.cpp -->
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
  // Reading options.
  const insight::ImageFolder folder("photos", {.mode = insight::ImageReadMode::Gray, .transform = [](const pluss::Series& picture) { return insight::resize(picture, {2, 3}); }});
  std::cout << shape(folder.get(0).at(0)) << "\n";
}
```

Output

```text
[1, 1, 2, 3]
```
<!-- /example -->

### Example 4

Folders that are refused.

<!-- example: NodeV/reference/datasets/ImageFolder_4.cpp -->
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
  std::filesystem::create_directories("empty/nothing");
  std::filesystem::create_directories("flat");
  attempt([] { const insight::ImageFolder folder("no_such_folder"); });
  attempt([] { const insight::ImageFolder folder("empty"); });
  attempt([] { const insight::ImageFolder folder("flat"); });
}
```

Output

```text
insight::ImageFolder: no folder no_such_folder
insight::ImageFolder: class nothing has no images
insight::ImageFolder: flat has no class subfolders
```
<!-- /example -->

## See Also

- [`ImageFolderOptions`](ImageFolderOptions.md)
- [`read_input`](read_input.md)
- [`SegmentationFolder`](SegmentationFolder.md)

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 1
:hidden:

ImageFolder/Introduction
ImageFolder/classes
ImageFolder/files
ImageFolder/get
ImageFolder/size
```
<!-- apiref:toctree:end -->
