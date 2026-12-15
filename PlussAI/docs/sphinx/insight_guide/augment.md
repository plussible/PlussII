# Varying training pictures

A model sees the same pictures many times, and it generalizes better when each time they differ a little. This page applies random crops, mirrors, warps and colour changes to a picture, keeps a picture and its boxes in step, and looks at the result.

## How it works

Each function in `pluss::ai::insight::random` draws its settings, applies them, and returns a new picture. Every one has a `seed`. With the default 0 it uses the next draw of pluss's own sequence, so a single call of `pluss::rng_seed` at the start makes a whole program repeat. With a seed of your own the call is fixed: the same seed draws the same settings. That is how a picture and its mask or boxes are changed alike: give both the same seed. Each draw applies to everything passed in at once, so a batch is changed alike and varied per picture only by calling once per picture.

## Worked tour

### Random crops, and repeating a run

A crop's window is a random place; seeds make it repeatable.

<!-- example: NodeV/guide/augment_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <cstdint>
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

int main() {
  // A picture whose values say where each pixel is, so that a crop shows where it came from.
  const auto where = pluss::series::arange(0, 48 * 64, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 48, 64});

  // A random crop of 16 x 24: the number at its top left corner is row * 64 + column.
  const auto origin = [&](std::uint64_t seed) {
    const auto corner = static_cast<int>(insight::random::crop(where, {16, 24}, seed).flatten().items<float>()[0]);
    return std::to_string(corner / 64) + "," + std::to_string(corner % 64);
  };
  std::cout << "seeds 1 2 3 1: " << origin(1) << " " << origin(2) << " " << origin(3) << " " << origin(1) << "\n";

  // With no seed of its own, a call takes the next draw of pluss's sequence, which one call of rng_seed fixes for the program.
  pluss::rng_seed(11);
  const auto first = origin(0) + " " + origin(0);
  pluss::rng_seed(11);
  const auto again = origin(0) + " " + origin(0);
  std::cout << first << " | " << again << " | repeatable: " << std::boolalpha << (first == again) << "\n";
}
```

Output

```text
seeds 1 2 3 1: 4,5 29,34 18,8 4,5
22,7 20,12 | 22,7 20,12 | repeatable: true
```
<!-- /example -->

The same seed gives the same window, and `rng_seed` repeats the unseeded calls.

### A picture and its boxes

Warp a picture and the box around its red square with one seed and check the box still holds the square.

<!-- example: NodeV/guide/augment_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <cstdint>
#include <iostream>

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

int main() {
  // A picture and the box around its red square, changed alike by giving both the same seed.
  const auto image = scene();
  const insight::Boxes box{pluss::make_series({24.0f, 16.0f, 44.0f, 32.0f}).reshape({1, 4}), 48, 64};

  // How much red lies inside the box and outside it: it should stay inside however the picture is changed.
  const auto red_inside = [](const pluss::Series& picture, const insight::Boxes& b) {
    const auto v = b.xyxy.to(pluss::ScalarType::Float32).flatten().items<float>();
    const auto window = picture.select(0, 0).slice(0, static_cast<std::int64_t>(v[1]), static_cast<std::int64_t>(v[3])).slice(1, static_cast<std::int64_t>(v[0]), static_cast<std::int64_t>(v[2]));
    return window.to(pluss::ScalarType::Float32).mean().item<float>();
  };
  const auto whole = [](const pluss::Series& picture) { return picture.select(0, 0).to(pluss::ScalarType::Float32).mean().item<float>(); };

  for (const std::uint64_t seed : {3, 4, 5}) {
    const auto moved = insight::random::affine(image, {.degrees = 15.0, .translate = {0.1, 0.1}, .scale = {0.8, 1.2}}, {}, seed);
    const auto moved_box = insight::random::affine(box, {.degrees = 15.0, .translate = {0.1, 0.1}, .scale = {0.8, 1.2}}, {}, seed);
    std::cout << "seed " << seed << ": the box holds the red square: " << std::boolalpha << (red_inside(moved, moved_box) > 2 * whole(moved)) << "\n";
  }
}
```

Output

```text
seed 3: the box holds the red square: true
seed 4: the box holds the red square: true
seed 5: the box holds the red square: true
```
<!-- /example -->

The `Boxes` forms make the same draw as the picture forms, so the box follows the square. After a rotation the box is the upright box around the turned corners, so it grows.

### Looking at the result

Four colour variations of a picture in one sheet.

<!-- example: NodeV/guide/augment_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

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
  // Colour jitter on four copies of a picture, laid side by side to look at them.
  const auto image = scene();
  std::vector<pluss::Series> copies;
  for (const std::uint64_t seed : {1, 2, 3, 4}) copies.push_back(insight::random::color_jitter(image, {.brightness = 0.4, .contrast = 0.4, .saturation = 0.4, .hue = 0.05}, seed));
  const auto batch = pluss::series::pile(copies, 0);
  const auto sheet = insight::draw::grid(batch, 2);
  std::cout << shape(batch) << " -> " << shape(sheet) << "\n";
  insight::save("jittered.png", sheet);
  std::cout << "written: " << std::boolalpha << std::filesystem::exists("jittered.png") << "\n";
}
```

Output

```text
[4, 3, 48, 64] -> [3, 102, 134]
written: true
```
<!-- /example -->

`draw::grid` lays a batch out in rows; save it to look at what the model will see.

## Decisions

- **Draw from the sequence or give a seed:** the sequence for training, where each epoch should differ; a seed of your own when two things must be changed alike or when one call must be exactly repeatable.
- **How strong:** start small. A rotation of a few degrees and a colour change of a few tenths vary the data; large ones change what the picture means.
- **`Jitter` or the four `adjust_*` calls:** `color_jitter` when the amounts should be random, the `adjust_*` calls when they are fixed.

## Pitfalls

### Pitfall: two draws for one pair

Crop a picture and its mask with the default seed, and then with one seed for both.

<!-- example: NodeV/guide/augment_4.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <cstdint>
#include <iostream>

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

int main() {
  // A picture and its class mask must be cropped alike. Two calls with the default seed draw two different windows.
  const auto where = pluss::series::arange(0, 48 * 64, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 48, 64});
  const auto same_window = [&](std::uint64_t seed_image, std::uint64_t seed_mask) {
    const auto a = insight::random::crop(where, {16, 24}, seed_image);
    const auto b = insight::random::crop(where, {16, 24}, seed_mask);
    return a.equal(b);
  };
  pluss::rng_seed(5);
  int agree = 0;
  for (int i = 0; i < 20; ++i) agree += same_window(0, 0);
  std::cout << "default seeds agree " << agree << " of 20\n";
  int fixed = 0;
  for (std::uint64_t i = 1; i <= 20; ++i) fixed += same_window(i, i);
  std::cout << "one seed for both agrees " << fixed << " of 20\n";
}
```

Output

```text
default seeds agree 0 of 20
one seed for both agrees 20 of 20
```
<!-- /example -->

With the default seed each call draws its own window, so the picture and its mask rarely agree. Give both calls one seed.

## Where next

- [`crop`](../api/insight/random/crop.md), [`affine`](../api/insight/random/affine.md), [`color_jitter`](../api/insight/random/color_jitter.md), [`AffineRange`](../api/insight/random/AffineRange.md), [`Jitter`](../api/insight/random/Jitter.md)
- [`Boxes`](../api/insight/geometry/Boxes.md)
- [`grid`](../api/insight/draw/grid.md), [`save`](../api/insight/io/save.md)
- Back: [Preparing pictures for a model](pictures.md); next: [Boxes, detections and scores](detect.md)
