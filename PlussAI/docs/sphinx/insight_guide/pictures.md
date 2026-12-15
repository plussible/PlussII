# Preparing pictures for a model

You have photographs, perhaps in several formats and sizes, and want them as one batch of numbers a model can take. This page reads a picture, writes it, converts it, brings it to one size and adjusts its colour, checking each step.

## How it works

A picture is a `Series` shaped `[channels, height, width]`; a batch adds a leading dimension. Files decode to `UInt8` with values 0 to 255 (`UInt16` for 16-bit files). Models take `Float32` in 0 to 1, usually centred with a mean and standard deviation, so the path from a file to a model is `load`, `to_dtype` with scaling, then `normalize`. Geometry calls (`resize`, `center_crop`, `pad`, `hflip`, `rotate`) work on any type and keep it; colour calls keep the type too, and convert back to integers by cutting off the fraction rather than rounding. Every call returns a new `Series` and leaves its argument alone, and works where the picture is, on the CPU or a GPU.

## Worked tour

### Write a picture and read it back

Make the test picture, save it as PNG and as JPEG, and read both back.

<!-- example: NodeV/guide/pictures_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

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

int main() {
  // Make a picture to work with and write it twice: lossless as PNG, lossy as JPEG at quality 90.
  const auto image = scene();
  insight::save("scene.png", image);
  insight::save("scene.jpg", image, 90);

  const auto png = insight::load("scene.png");
  const auto jpg = insight::load("scene.jpg");
  std::cout << shape(png) << " " << png.dtype() << "\n";
  std::cout << "png is identical: " << std::boolalpha << png.equal(image) << "\n";
  std::cout << "jpeg is identical: " << jpg.equal(image) << "\n";

  // A lower quality gives a smaller JPEG file (sizes are counts of bytes) and a less exact picture.
  std::cout << "quality 30 is smaller than quality 90: " << (insight::encode_jpeg(image, 30).size(0) < insight::encode_jpeg(image, 90).size(0)) << "\n";

  // Read the same file with one grey channel.
  std::cout << shape(insight::load("scene.png", insight::ImageReadMode::Gray)) << "\n";
}
```

Output

```text
[3, 48, 64] uint8
png is identical: true
jpeg is identical: false
quality 30 is smaller than quality 90: true
[1, 48, 64]
```
<!-- /example -->

PNG gives back exactly what was written; JPEG changes the pixels, and a lower quality changes them more and makes a smaller file. `ImageReadMode` chooses the channels a file is read with, so a colour file can come back as one grey channel.

### Make a model's input

Convert to `Float32` in 0 to 1 and centre the values, then add the batch dimension.

<!-- example: NodeV/guide/pictures_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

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
  // A model wants Float32 in 0 to 1 and values centred on 0.
  const auto image = scene();
  const auto unit = insight::to_dtype(image, pluss::ScalarType::Float32, true);
  std::cout << "UInt8 range 0 to " << values(image.max()) << ", Float32 range " << values(unit.min()) << " to " << values(unit.max()) << "\n";

  // (value - mean) / std, channel by channel: 0.5 and 0.5 map 0..1 onto -1..1.
  const auto input = insight::normalize(unit, {0.5, 0.5, 0.5}, {0.5, 0.5, 0.5});
  std::cout << "normalized range " << values(input.min()) << " to " << values(input.max()) << "\n";

  // A batch has a leading dimension.
  const auto batch = input.unsqueeze(0);
  std::cout << shape(batch) << "\n";

  // And back to a picture you can save.
  const auto back = insight::to_dtype(input * 0.5f + 0.5f, pluss::ScalarType::UInt8, true);
  std::cout << "round trip identical: " << std::boolalpha << back.equal(image) << ", differs by at most " << values((back.to(pluss::ScalarType::Float32) - image.to(pluss::ScalarType::Float32)).abs().max()) << "\n";
}
```

Output

```text
UInt8 range 0 to 255, Float32 range 0 to 1
normalized range -1 to 1
[1, 3, 48, 64]
round trip identical: true, differs by at most 0
```
<!-- /example -->

`to_dtype(..., true)` scales integers to 0 to 1 and back; `normalize` is `(value - mean) / std` for each channel. Turning a picture back into integers cuts off the fraction, which can cost a unit; here the round trip is exact.

### Bring pictures to one size

Shorter side to 32, then the middle square.

<!-- example: NodeV/guide/pictures_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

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

int main() {
  // Bring pictures of any size to the one a model takes: shorter side to 32, then the middle 32 x 32.
  const auto image = scene();
  const auto shorter = insight::resize(image, 32);
  const auto square = insight::center_crop(shorter, {32, 32});
  std::cout << shape(image) << " -> " << shape(shorter) << " -> " << shape(square) << "\n";

  // Give the size outright when the shape does not matter.
  std::cout << shape(insight::resize(image, {24, 24})) << "\n";

  // Pad to make room, mirror, and turn.
  std::cout << shape(insight::pad(image, {4, 4, 4, 4})) << "\n";
  std::cout << "mirrored twice is the picture: " << std::boolalpha << insight::hflip(insight::hflip(image)).equal(image) << "\n";
  std::cout << shape(insight::rotate(image, 90.0)) << " " << shape(insight::rotate(image, 90.0, {.expand = true})) << "\n";
}
```

Output

```text
[3, 48, 64] -> [3, 32, 42] -> [3, 32, 32]
[3, 24, 24]
[3, 56, 72]
mirrored twice is the picture: true
[3, 48, 64] [3, 64, 48]
```
<!-- /example -->

`resize` with one number keeps the shape and sets the shorter side; with two it sets both. `center_crop` takes the middle. `rotate` keeps the size unless `expand` is set.

### Adjust colour

Grey, brighter, darker and without colour.

<!-- example: NodeV/guide/pictures_4.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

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

int main() {
  const auto image = scene();
  const auto mean = [](const pluss::Series& x) { return x.to(pluss::ScalarType::Float32).mean().item<float>(); };

  // One channel, or three equal channels for a model that wants colour input.
  std::cout << shape(insight::grayscale(image)) << " " << shape(insight::grayscale(image, 3)) << "\n";

  // A factor of 1 changes nothing; below 1 darkens, above 1 brightens.
  for (const double factor : {0.5, 1.0, 1.5}) std::cout << "brightness " << factor << ": mean " << mean(insight::adjust_brightness(image, factor)) << "\n";

  // Saturation 0 is grey.
  const auto grey = insight::adjust_saturation(image, 0.0);
  std::cout << "saturation 0 leaves equal channels: " << std::boolalpha << grey.select(0, 0).equal(grey.select(0, 1)) << "\n";
}
```

Output

```text
[1, 48, 64] [3, 48, 64]
brightness 0.5: mean 25.0409
brightness 1: mean 50.5648
brightness 1.5: mean 71.196
saturation 0 leaves equal channels: true
```
<!-- /example -->

A factor of 1 changes nothing for brightness, contrast and saturation; `hue` is a shift of the colour wheel instead.

## Decisions

- **PNG or JPEG for saving:** PNG when the picture will be read again by a program, JPEG when file size matters more than exact pixels.
- **`Bilinear` or `Nearest` when resizing:** `Bilinear` for pictures, `Nearest` for anything whose values are labels.
- **Where to convert to `Float32`:** before arithmetic or normalizing, and as late as possible before saving, so a picture is kept as bytes.

## Pitfalls

### Pitfall: forgetting to scale

Three mistakes that each show in the output.

<!-- example: NodeV/guide/pictures_5.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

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

// The values as text, in one line.
std::string values(const pluss::Series& x) { return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " "); }

int main() {
  const auto image = scene();

  // A picture converted without scale keeps its numbers: 0 to 255, not 0 to 1.
  std::cout << "no scale: up to " << values(insight::to_dtype(image, pluss::ScalarType::Float32).max())
            << ", scale: up to " << values(insight::to_dtype(image, pluss::ScalarType::Float32, true).max()) << "\n";

  // A class mask resized with the default Bilinear mode invents classes between the real ones.
  const auto mask = pluss::make_series({0, 0, 2, 2, 0, 0, 2, 2}).reshape({1, 2, 4}).to(pluss::ScalarType::UInt8);
  std::cout << "bilinear: " << values(insight::resize(mask, {2, 7})) << "\n";
  std::cout << "nearest:  " << values(insight::resize(mask, {2, 7}, {.mode = insight::InterpolationMode::Nearest})) << "\n";

  // Reflecting more pixels than the picture holds is refused.
  try {
    (void)insight::pad(image, {70, 0, 0, 0}, insight::PadMode::Reflect);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
```

Output

```text
no scale: up to 255, scale: up to 1
bilinear: 0 0 0 1 2 2 2 0 0 0 1 2 2 2
nearest:  0 0 0 0 2 2 2 0 0 0 0 2 2 2
pluss::ai::pad: reflect padding must be smaller than the dimension (64)
```
<!-- /example -->

Without scaling, a conversion keeps 0 to 255; the default bilinear resize turns two class numbers into numbers that are neither; and a reflecting pad cannot reach further than the picture is wide or tall.

## Where next

- [`load`](../api/insight/io/load.md), [`save`](../api/insight/io/save.md), [`encode_png`](../api/insight/io/encode_png.md), [`encode_jpeg`](../api/insight/io/encode_jpeg.md), [`ImageReadMode`](../api/insight/io/ImageReadMode.md)
- [`to_dtype`](../api/insight/convert/to_dtype.md), [`normalize`](../api/insight/convert/normalize.md)
- [`resize`](../api/insight/geometry/resize.md), [`center_crop`](../api/insight/geometry/center_crop.md), [`pad`](../api/insight/geometry/pad.md), [`hflip`](../api/insight/geometry/hflip.md), [`rotate`](../api/insight/geometry/rotate.md), [`ResizeOptions`](../api/insight/geometry/ResizeOptions.md), [`InterpolationMode`](../api/insight/geometry/InterpolationMode.md), [`PadMode`](../api/insight/geometry/PadMode.md)
- [`grayscale`](../api/insight/color/grayscale.md), [`adjust_brightness`](../api/insight/color/adjust_brightness.md), [`adjust_saturation`](../api/insight/color/adjust_saturation.md)
- Next: [Varying training pictures](augment.md)
