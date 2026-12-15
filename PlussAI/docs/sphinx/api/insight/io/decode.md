<!-- pluss-hand-authored -->

# `pluss::ai::insight::decode`

Turns the bytes of an image file into an image.

## Signature

```cpp
pluss::Series pluss::ai::insight::decode(
    const pluss::Series& bytes,
    pluss::ai::insight::ImageReadMode mode = pluss::ai::insight::ImageReadMode::Unchanged);
```

## What It Does

Reads the format from the first bytes of the data, not from a name, so it works on anything you hold in memory: a download, a database column, the result of an `encode_*` call. JPEG, PNG, WebP, GIF and TIFF are understood. The image comes out as `[channels, height, width]` on the CPU.

The type follows the file: 16-bit PNG and TIFF files give `UInt16`, floating-point TIFF files `Float32`, everything else `UInt8`. A GIF with several frames gives `[frames, channels, height, width]`, each frame the full picture a viewer would show at that moment. Of a TIFF with several pages the first is read. To read a file from disk use [`load`](load.md).

## Parameters

`const pluss::Series& bytes`
: The file's bytes, a one-dimensional `UInt8` Series. It may be on a GPU; it is read on the CPU.

`pluss::ai::insight::ImageReadMode mode`
: The channels you want. `Unchanged` keeps the file's; the others convert. See [`ImageReadMode`](ImageReadMode.md).

## Returns

The image, `[channels, height, width]` (with a leading frames dimension for an animated GIF).

## Errors

A `pluss::Error` when `bytes` is empty, is not a one-dimensional `UInt8` Series, is not one of the five formats, or is damaged or truncated.

## Practical Examples

### Example 1

Encode, then decode.

<!-- example: NodeV/reference/io/decode_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A small colour picture of 4 x 6 pixels: a ramp in each of three channels.
pluss::Series picture() {
  const auto at = pluss::series::arange(0, 72, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * 3.0f).reshape({3, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Encode a picture to the bytes of a PNG file, and decode them again.
  const auto bytes = insight::encode_png(picture());
  const auto back = insight::decode(bytes);
  std::cout << "file of " << bytes.size(0) << " bytes -> " << shape(back) << "\n";
  std::cout << "same values: " << back.equal(picture()) << "\n";
}
```

Output

```text
file of 78 bytes -> [3, 4, 6]
same values: 1
```
<!-- /example -->

### Example 2

All five formats.

<!-- example: NodeV/reference/io/decode_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace insight = pluss::ai::insight;

// A colour picture of 64 x 64 pixels: red grows to the right, blue downwards, green is half of each.
pluss::Series scene() {
  const auto ramp = pluss::series::arange(0, 64, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)) * 4.0f;
  const auto share = pluss::make_series({1.0f, 0.5f, 0.0f}).reshape({3, 1, 1});
  return (ramp.reshape({1, 1, 64}) * share + ramp.reshape({1, 64, 1}) * (share * -1.0f + 1.0f)).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // The five formats, from the same 64 x 64 picture. Lossless ones give the values back.
  const auto image = scene();
  const std::vector<std::pair<std::string, pluss::Series>> files{
      {"PNG", insight::encode_png(image)}, {"TIFF", insight::encode_tiff(image)},
      {"WebP lossless", insight::encode_webp(image, 75, true)}, {"JPEG", insight::encode_jpeg(image, 90)},
      {"GIF", insight::encode_gif(image)}};
  for (const auto& [name, file] : files) {
    const auto back = insight::decode(file);
    std::cout << name << ": " << shape(back) << ", same values " << back.equal(image) << "\n";
  }
}
```

Output

```text
PNG: [3, 64, 64], same values 1
TIFF: [3, 64, 64], same values 1
WebP lossless: [3, 64, 64], same values 1
JPEG: [3, 64, 64], same values 0
GIF: [3, 64, 64], same values 0
```
<!-- /example -->

### Example 3

Choosing the channels.

<!-- example: NodeV/reference/io/decode_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A small colour picture of 4 x 6 pixels: a ramp in each of three channels.
pluss::Series picture() {
  const auto at = pluss::series::arange(0, 72, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * 3.0f).reshape({3, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Modes choose the channels. A colour file read as Gray has one channel, as Rgba four.
  const auto bytes = insight::encode_png(picture());
  std::cout << "Unchanged " << shape(insight::decode(bytes)) << "\n";
  std::cout << "Gray      " << shape(insight::decode(bytes, insight::ImageReadMode::Gray)) << "\n";
  std::cout << "Rgba      " << shape(insight::decode(bytes, insight::ImageReadMode::Rgba)) << "\n";
}
```

Output

```text
Unchanged [3, 4, 6]
Gray      [1, 4, 6]
Rgba      [4, 4, 6]
```
<!-- /example -->

### Example 4

An animation.

<!-- example: NodeV/reference/io/decode_4.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A small colour picture of 4 x 6 pixels: a ramp in each of three channels.
pluss::Series picture() {
  const auto at = pluss::series::arange(0, 72, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * 3.0f).reshape({3, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // An animated GIF gives one picture per frame: [frames, channels, height, width].
  const auto frames = pluss::series::full({3, 1, 4, 6}, 0.0, pluss::ScalarType::UInt8) + picture().slice(0, 0, 1).unsqueeze(0);
  const auto back = insight::decode(insight::encode_gif(frames.contiguous(), 40));
  std::cout << shape(back) << "\n";
}
```

Output

```text
[3, 3, 4, 6]
```
<!-- /example -->

### Example 5

16-bit and floating-point files.

<!-- example: NodeV/reference/io/decode_5.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A small colour picture of 4 x 6 pixels: a ramp in each of three channels.
pluss::Series picture() {
  const auto at = pluss::series::arange(0, 72, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * 3.0f).reshape({3, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // 16-bit PNG and TIFF files give UInt16, floating-point TIFF files Float32; everything else UInt8.
  const auto wide = (picture().to(pluss::ScalarType::UInt16) * 257).to(pluss::ScalarType::UInt16);
  const auto real = picture().to(pluss::ScalarType::Float32) / 255.0f;
  const auto from_png = insight::decode(insight::encode_png(wide));
  const auto from_tiff = insight::decode(insight::encode_tiff(real));
  std::cout << "16-bit PNG: UInt16 " << (from_png.scalar_type() == pluss::ScalarType::UInt16) << ", highest "
            << values(from_png.max()) << "\n";
  std::cout << "float TIFF: Float32 " << (from_tiff.scalar_type() == pluss::ScalarType::Float32) << ", same values "
            << from_tiff.equal(real) << "\n";
  std::cout << "PNG:        UInt8 " << (insight::decode(insight::encode_png(picture())).scalar_type() == pluss::ScalarType::UInt8) << "\n";
}
```

Output

```text
16-bit PNG: UInt16 1, highest 54741
float TIFF: Float32 1, same values 1
PNG:        UInt8 1
```
<!-- /example -->

### Example 6

Data that is not an image.

<!-- example: NodeV/reference/io/decode_6.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// A small colour picture of 4 x 6 pixels: a ramp in each of three channels.
pluss::Series picture() {
  const auto at = pluss::series::arange(0, 72, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * 3.0f).reshape({3, 4, 6}).to(pluss::ScalarType::UInt8);
}

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt([] { (void)insight::decode(pluss::make_series({1, 2, 3, 4}).to(pluss::ScalarType::UInt8)); });
  attempt([] { (void)insight::decode(picture()); });
  attempt([] { (void)insight::decode(pluss::series::zeros({0}, pluss::ScalarType::UInt8)); });
}
```

Output

```text
insight::decode: unsupported image encoding; JPEG, PNG, WebP, GIF and TIFF are supported
insight::decode: expected the bytes of a file as a one-dimensional UInt8 Series
insight::decode: expected the bytes of a file as a one-dimensional UInt8 Series
```
<!-- /example -->

## See Also

- [`load`](load.md)
- [`ImageReadMode`](ImageReadMode.md)
- [`encode_png`](encode_png.md)
