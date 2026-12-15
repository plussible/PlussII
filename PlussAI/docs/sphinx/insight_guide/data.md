# Datasets of pictures

You have pictures in folders and want batches for a model: classes sorted into folders, pictures with masks, noisy inputs with clean targets, or pictures with boxes. This page builds each kind of folder and reads it through a `DataLoader`.

## How it works

A dataset in `pluss::ai::insight` is a `pluss::loader::Dataset`: it lists the files when it is made and reads and decodes a picture only when a batch asks for it, so a folder larger than memory is fine. Each kind reads a layout: `ImageFolder` one subfolder per class; `SegmentationFolder` `images/` and `masks/` of the same names; `PairedFolder` `inputs/` and `targets/`, or `spoiled` for inputs made from the targets; `DetectionFolder` `images/` and YOLO `labels/`; `CocoDetection` a COCO file. Pictures arrive as `Float32` in 0 to 1. Each takes options: the channels to read with, and a `transform` that acts on the picture and whatever goes with it, so a flip or a resize keeps masks and boxes in step. A batch needs pictures of one size, so resize in the transform when files differ. Because pictures hold different numbers of objects, a detection batch keeps all objects in one list with a count per picture, and `split_objects` takes it apart.

## Worked tour

### Pictures in class folders

Two classes, a resize to a common size, and shuffled batches.

<!-- example: NodeV/guide/data_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <filesystem>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A colour picture of 48 x 64: a grey gradient with a red square in the middle (columns 24 to 44, rows 16 to 32).
pluss::Series scene() {
  const pluss::Config f32 = pluss::Config{}.with_dtype(pluss::ScalarType::Float32);
  const auto rows = pluss::series::arange(0, 48, f32).reshape({1, 48, 1});
  const auto cols = pluss::series::arange(0, 64, f32).reshape({1, 1, 64});
  const auto ground = ((rows * 2.0f + cols) * 0.6f).expand({3, 48, 64});
  const auto inside = rows.ge(16.0).logical_and(rows.lt(32.0)).logical_and(cols.ge(24.0)).logical_and(cols.lt(44.0)).to(pluss::ScalarType::Float32);
  const auto red = pluss::make_series({255.0f, 0.0f, 0.0f}).reshape({3, 1, 1});
  return (ground * (inside * -1.0f + 1.0f) + red * inside).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 48, 64].
std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

// The values as text, in one line.
std::string values(const pluss::Series& x) { return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " "); }

int main() {
  // Two classes of pictures in folders: the red square is "marked", the plain ground is "plain".
  std::filesystem::create_directories("photos/marked");
  std::filesystem::create_directories("photos/plain");
  for (int i = 1; i <= 3; ++i) {
    insight::save("photos/marked/" + std::to_string(i) + ".png", scene());
    insight::save("photos/plain/" + std::to_string(i) + ".png", scene().mul(0).add(60 * i).to(pluss::ScalarType::UInt8));
  }

  // The pictures are 48 x 64; a transform brings every one to 24 x 32 so that they batch.
  const insight::ImageFolder folder("photos", {.transform = [](const pluss::Series& picture) { return insight::resize(picture, {24, 32}); }});
  std::cout << folder.size() << " pictures, classes";
  for (const auto& name : folder.classes()) std::cout << " " << name;
  std::cout << "\n";

  pluss::loader::DataLoader loader(folder, {.batch_size = 4, .shuffle = true, .seed = 3});
  for (const auto& batch : loader) std::cout << "batch " << shape(batch.at(0)) << " classes " << values(batch.at(1)) << "\n";
}
```

Output

```text
6 pictures, classes marked plain
batch [4, 3, 24, 32] classes 1 1 0 1
batch [2, 3, 24, 32] classes 0 0
```
<!-- /example -->

Class numbers follow the sorted folder names; `shuffle` with a `seed` makes the order repeatable.

### Pictures with masks

A picture and its mask, mirrored together, and painted over each other.

<!-- example: NodeV/guide/data_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <filesystem>
#include <iostream>
#include <string>
#include <utility>

namespace insight = pluss::ai::insight;

// A colour picture of 48 x 64: a grey gradient with a red square in the middle (columns 24 to 44, rows 16 to 32).
pluss::Series scene() {
  const pluss::Config f32 = pluss::Config{}.with_dtype(pluss::ScalarType::Float32);
  const auto rows = pluss::series::arange(0, 48, f32).reshape({1, 48, 1});
  const auto cols = pluss::series::arange(0, 64, f32).reshape({1, 1, 64});
  const auto ground = ((rows * 2.0f + cols) * 0.6f).expand({3, 48, 64});
  const auto inside = rows.ge(16.0).logical_and(rows.lt(32.0)).logical_and(cols.ge(24.0)).logical_and(cols.lt(44.0)).to(pluss::ScalarType::Float32);
  const auto red = pluss::make_series({255.0f, 0.0f, 0.0f}).reshape({3, 1, 1});
  return (ground * (inside * -1.0f + 1.0f) + red * inside).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 48, 64].
std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

int main() {
  // Pictures and masks: the mask holds 1 on the red square and 0 elsewhere.
  std::filesystem::create_directories("seg/images");
  std::filesystem::create_directories("seg/masks");
  const auto image = scene();
  const auto mask = image.select(0, 0).eq(255.0).to(pluss::ScalarType::UInt8).unsqueeze(0);
  insight::save("seg/images/1.png", image);
  insight::save("seg/masks/1.png", mask);

  // A transform acts on both: mirroring the picture mirrors its mask.
  const insight::SegmentationFolder folder("seg", {.transform = [](const pluss::Series& picture, const pluss::Series& labels) {
    return std::make_pair(insight::hflip(picture), insight::hflip(labels));
  }});
  const auto sample = folder.get(0);
  std::cout << shape(sample.at(0)) << " " << shape(sample.at(1)) << "\n";

  // Check they still agree: red where the mask says 1.
  const auto red = sample.at(0).select(1, 0).select(0, 0).gt(0.99).to(pluss::ScalarType::Int64);
  std::cout << "mask matches the red square: " << std::boolalpha << red.equal(sample.at(1).select(0, 0)) << "\n";

  // Paint the mask over the picture and save it.
  const auto overlay = insight::draw::masks(insight::to_dtype(sample.at(0).select(0, 0), pluss::ScalarType::UInt8, true), sample.at(1).to(pluss::ScalarType::Bool), 0.5);
  insight::save("overlay.png", overlay);
  std::cout << shape(overlay) << "\n";
}
```

Output

```text
[1, 3, 48, 64] [1, 48, 64]
mask matches the red square: true
[3, 48, 64]
```
<!-- /example -->

The transform receives both. The check shows the mask still lies on the red square after the flip.

### Noisy inputs and clean targets

Inputs made on the fly, scored against their targets.

<!-- example: NodeV/guide/data_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <filesystem>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A colour picture of 48 x 64: a grey gradient with a red square in the middle (columns 24 to 44, rows 16 to 32).
pluss::Series scene() {
  const pluss::Config f32 = pluss::Config{}.with_dtype(pluss::ScalarType::Float32);
  const auto rows = pluss::series::arange(0, 48, f32).reshape({1, 48, 1});
  const auto cols = pluss::series::arange(0, 64, f32).reshape({1, 1, 64});
  const auto ground = ((rows * 2.0f + cols) * 0.6f).expand({3, 48, 64});
  const auto inside = rows.ge(16.0).logical_and(rows.lt(32.0)).logical_and(cols.ge(24.0)).logical_and(cols.lt(44.0)).to(pluss::ScalarType::Float32);
  const auto red = pluss::make_series({255.0f, 0.0f, 0.0f}).reshape({3, 1, 1});
  return (ground * (inside * -1.0f + 1.0f) + red * inside).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 48, 64].
std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

// The values as text, in one line.
std::string values(const pluss::Series& x) { return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " "); }

int main() {
  // Pictures to denoise: the clean ones are the targets and the model's input is made by adding noise as each is read.
  std::filesystem::create_directories("clean");
  insight::save("clean/1.png", scene());
  const auto noisy = insight::PairedFolder::spoiled("clean", [](const pluss::Series& target) {
    return (target + pluss::series::randn(target.sizes()) * 0.1f).clamp(0.0, 1.0);
  });

  pluss::rng_seed(2);
  const auto sample = noisy.get(0);
  const auto input = sample.at(0).squeeze(0);
  const auto target = sample.at(1).squeeze(0);
  std::cout << shape(input) << " " << shape(target) << "\n";

  // How far the noisy input is from the clean picture: the floor a denoising model has to beat.
  std::cout << "psnr of the input " << values(insight::psnr(input, target)) << " dB, ssim " << values(insight::ssim(input, target)) << "\n";

  // Reading again draws fresh noise.
  std::cout << "second read differs: " << std::boolalpha << !noisy.get(0).at(0).equal(sample.at(0)) << "\n";
}
```

Output

```text
[3, 48, 64] [3, 48, 64]
psnr of the input 20.740128 dB, ssim 0.22814733
second read differs: true
```
<!-- /example -->

`spoiled` calls your function on each target as it is read, so every read has fresh noise. `psnr` and `ssim` say how close the input is to the target, which is what a denoising model improves on.

### Pictures with boxes

A YOLO folder, resized, in a batch, taken apart and scored.

<!-- example: NodeV/guide/data_4.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>

namespace insight = pluss::ai::insight;

// A colour picture of 48 x 64: a grey gradient with a red square in the middle (columns 24 to 44, rows 16 to 32).
pluss::Series scene() {
  const pluss::Config f32 = pluss::Config{}.with_dtype(pluss::ScalarType::Float32);
  const auto rows = pluss::series::arange(0, 48, f32).reshape({1, 48, 1});
  const auto cols = pluss::series::arange(0, 64, f32).reshape({1, 1, 64});
  const auto ground = ((rows * 2.0f + cols) * 0.6f).expand({3, 48, 64});
  const auto inside = rows.ge(16.0).logical_and(rows.lt(32.0)).logical_and(cols.ge(24.0)).logical_and(cols.lt(44.0)).to(pluss::ScalarType::Float32);
  const auto red = pluss::make_series({255.0f, 0.0f, 0.0f}).reshape({3, 1, 1});
  return (ground * (inside * -1.0f + 1.0f) + red * inside).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 48, 64].
std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

// The values as text, in one line.
std::string values(const pluss::Series& x) { return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " "); }

int main() {
  // Three copies of the picture with a YOLO label each: class 0, the square's centre and size as shares of the picture.
  std::filesystem::create_directories("yolo/images");
  std::filesystem::create_directories("yolo/labels");
  for (int i = 1; i <= 3; ++i) {
    insight::save("yolo/images/" + std::to_string(i) + ".png", scene());
    std::ofstream("yolo/labels/" + std::to_string(i) + ".txt") << "0 0.53125 0.5 0.3125 0.333333\n";
  }
  std::ofstream("yolo/classes.txt") << "square\n";

  // A resize moves the boxes with the picture.
  const insight::DetectionFolder folder("yolo", {.transform = [](const pluss::Series& picture, const insight::Boxes& boxes) {
    return std::make_pair(insight::resize(picture, {24, 32}), insight::resize(boxes, {24, 32}));
  }});
  pluss::loader::DataLoader loader(folder, {.batch_size = 3});
  insight::DetectionMetric metric;
  for (const auto& batch : loader) {
    std::cout << "pictures " << shape(batch.at(0)) << ", objects " << shape(batch.at(1)) << ", counts " << values(batch.at(2)) << "\n";
    for (const auto& truth : insight::split_objects(batch.at(1), batch.at(2))) {
      // Pretend the detector found exactly the true boxes, each with a score of 0.9.
      metric.add({truth.boxes, truth.labels, pluss::series::full({truth.labels.size(0)}, 0.9, pluss::ScalarType::Float32)}, truth);
      std::cout << "box " << values(truth.boxes) << "\n";
    }
  }
  std::cout << "map " << metric.compute().map << "\n";
}
```

Output

```text
pictures [3, 3, 24, 32], objects [3, 5], counts 1 1 1
box 12 8.000004 22 15.999996
box 12 8.000004 22 15.999996
box 12 8.000004 22 15.999996
map 1
```
<!-- /example -->

The boxes follow the resize. A batch is `[3, 3, 24, 32]` pictures and one list of objects with counts; `split_objects` returns each picture's boxes.

## Decisions

- **Folders or a file:** `DetectionFolder` for one text file per picture, `CocoDetection` when the annotations are already one COCO file.
- **Where to resize:** in the dataset transform when files differ, so batches are rectangles; with `random::resized_crop` when training pictures should vary as well.
- **One transform for pairs:** put flips and crops in the dataset's transform, which is called once for the pair, rather than calling `random` functions on the batch.

## Pitfalls

### Pitfalls

Class numbers and batches with mixed sizes.

<!-- example: NodeV/guide/data_5.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <filesystem>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A colour picture of 48 x 64: a grey gradient with a red square in the middle (columns 24 to 44, rows 16 to 32).
pluss::Series scene() {
  const pluss::Config f32 = pluss::Config{}.with_dtype(pluss::ScalarType::Float32);
  const auto rows = pluss::series::arange(0, 48, f32).reshape({1, 48, 1});
  const auto cols = pluss::series::arange(0, 64, f32).reshape({1, 1, 64});
  const auto ground = ((rows * 2.0f + cols) * 0.6f).expand({3, 48, 64});
  const auto inside = rows.ge(16.0).logical_and(rows.lt(32.0)).logical_and(cols.ge(24.0)).logical_and(cols.lt(44.0)).to(pluss::ScalarType::Float32);
  const auto red = pluss::make_series({255.0f, 0.0f, 0.0f}).reshape({3, 1, 1});
  return (ground * (inside * -1.0f + 1.0f) + red * inside).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 48, 64].
std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

// The values as text, in one line.
std::string values(const pluss::Series& x) { return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " "); }

int main() {
  // Class numbers follow sorted names, not the order the folders were made in.
  std::filesystem::create_directories("zoo/zebra");
  std::filesystem::create_directories("zoo/ant");
  insight::save("zoo/zebra/1.png", scene());
  insight::save("zoo/ant/1.png", scene().mul(0).to(pluss::ScalarType::UInt8));
  const insight::ImageFolder zoo("zoo");
  for (const auto& name : zoo.classes()) std::cout << name << " ";
  std::cout << "\nfirst file " << zoo.files()[0] << " is class " << values(zoo.get(0).at(1)) << "\n";

  // Pictures of different sizes cannot join one batch.
  std::filesystem::create_directories("mixed/a");
  insight::save("mixed/a/1.png", scene());
  insight::save("mixed/a/2.png", insight::resize(scene(), {24, 32}));
  const insight::ImageFolder mixed("mixed");
  try {
    pluss::loader::DataLoader loader(mixed, {.batch_size = 2});
    for (const auto& batch : loader) std::cout << shape(batch.at(0)) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "refused: " << e.message() << "\n";
  }
}
```

Output

```text
ant zebra 
first file zoo/ant/1.png is class 0
refused: cat: shape mismatch
```
<!-- /example -->

Class numbers come from sorted names, so check `classes()`; and pictures of different sizes in one batch are refused.

## Where next

- [`ImageFolder`](../api/insight/datasets/ImageFolder.md), [`SegmentationFolder`](../api/insight/datasets/SegmentationFolder.md), [`PairedFolder`](../api/insight/datasets/PairedFolder.md), [`DetectionFolder`](../api/insight/datasets/DetectionFolder.md), [`CocoDetection`](../api/insight/datasets/CocoDetection.md), [`split_objects`](../api/insight/datasets/split_objects.md)
- [`ImageFolderOptions`](../api/insight/datasets/ImageFolderOptions.md), [`SegmentationOptions`](../api/insight/datasets/SegmentationOptions.md), [`PairedOptions`](../api/insight/datasets/PairedOptions.md), [`DetectionOptions`](../api/insight/datasets/DetectionOptions.md)
- [`masks`](../api/insight/draw/masks.md), [`psnr`](../api/insight/metrics/psnr.md), [`ssim`](../api/insight/metrics/ssim.md), [`DetectionMetric`](../api/insight/metrics/DetectionMetric.md)
- Back: [Boxes, detections and scores](detect.md)
