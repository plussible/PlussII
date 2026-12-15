<!-- pluss-hand-authored -->

# `pluss::ai::insight::encode_jpeg`

Encodes an image as a JPEG file.

## Signature

```cpp
pluss::Series pluss::ai::insight::encode_jpeg(
    const pluss::Series& image, int quality = 75);
```

## What It Does

JPEG is lossy: it stores a close approximation, and the smaller the file, the coarser the approximation. It suits photographs and is a poor choice for sharp edges and flat colours, or when you will process the picture again. The result is the file's bytes, a one-dimensional `UInt8` Series; [`save`](save.md) writes them to a file for you.

## Parameters

`const pluss::Series& image`
: `[1 or 3, height, width]`, `UInt8`. Convert other types with [`to_dtype`](../convert/to_dtype.md).

`int quality`
: 1 to 100. Higher keeps more detail and makes a larger file.

## Returns

The bytes of the file, a one-dimensional `UInt8` Series.

## Errors

A `pluss::Error` when `quality` is outside 1 to 100, `image` is not `[1 or 3, height, width]`, or it is not `UInt8`.

## Practical Examples

### Example 1

Quality against size and difference.

<!-- example: NodeV/reference/io/encode_jpeg_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <cstdint>
#include <iostream>

namespace insight = pluss::ai::insight;

// A colour picture of 64 x 64 pixels: red grows to the right, blue downwards, green is half of each.
pluss::Series scene() {
  const auto ramp = pluss::series::arange(0, 64, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)) * 4.0f;
  const auto share = pluss::make_series({1.0f, 0.5f, 0.0f}).reshape({3, 1, 1});
  return (ramp.reshape({1, 1, 64}) * share + ramp.reshape({1, 64, 1}) * (share * -1.0f + 1.0f)).to(pluss::ScalarType::UInt8);
}

// How many bytes a file takes.
std::int64_t bytes_of(const pluss::Series& file) { return file.size(0); }

// How far two pictures are apart: the mean absolute difference of their values.
double error_of(const pluss::Series& a, const pluss::Series& b) {
  return (a.to(pluss::ScalarType::Float32) - b.to(pluss::ScalarType::Float32)).abs().mean().item<float>();
}

int main() {
  // Lower quality makes a smaller file and a larger difference from the original.
  for (const int quality : {10, 50, 95}) {
    const auto file = insight::encode_jpeg(scene(), quality);
    std::cout << "quality " << quality << ": " << bytes_of(file) << " bytes, mean difference "
              << error_of(insight::decode(file), scene()) << "\n";
  }
}
```

Output

```text
quality 10: 756 bytes, mean difference 8.74886
quality 50: 869 bytes, mean difference 1.71517
quality 95: 1308 bytes, mean difference 0.517253
```
<!-- /example -->

### Example 2

Grey and colour.

<!-- example: NodeV/reference/io/encode_jpeg_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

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
  // One channel gives a grey JPEG; three give colour.
  std::cout << "grey   " << shape(insight::decode(insight::encode_jpeg(scene().slice(0, 0, 1)))) << "\n";
  std::cout << "colour " << shape(insight::decode(insight::encode_jpeg(scene()))) << "\n";
}
```

Output

```text
grey   [1, 64, 64]
colour [3, 64, 64]
```
<!-- /example -->

### Example 3

It is lossy.

<!-- example: NodeV/reference/io/encode_jpeg_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// A colour picture of 64 x 64 pixels: red grows to the right, blue downwards, green is half of each.
pluss::Series scene() {
  const auto ramp = pluss::series::arange(0, 64, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)) * 4.0f;
  const auto share = pluss::make_series({1.0f, 0.5f, 0.0f}).reshape({3, 1, 1});
  return (ramp.reshape({1, 1, 64}) * share + ramp.reshape({1, 64, 1}) * (share * -1.0f + 1.0f)).to(pluss::ScalarType::UInt8);
}

// How far two pictures are apart: the mean absolute difference of their values.
double error_of(const pluss::Series& a, const pluss::Series& b) {
  return (a.to(pluss::ScalarType::Float32) - b.to(pluss::ScalarType::Float32)).abs().mean().item<float>();
}

int main() {
  // JPEG is lossy: even at the highest quality the values are not given back exactly.
  const auto back = insight::decode(insight::encode_jpeg(scene(), 100));
  std::cout << "same values " << back.equal(scene()) << ", mean difference " << error_of(back, scene()) << "\n";
}
```

Output

```text
same values 0, mean difference 0.393799
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/io/encode_jpeg_4.cpp -->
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
  attempt([] { (void)insight::encode_jpeg(picture(), 0); });
  attempt([] { (void)insight::encode_jpeg(picture(), 101); });
  attempt([] { (void)insight::encode_jpeg(picture().to(pluss::ScalarType::Float32)); });
  attempt([] { (void)insight::encode_jpeg(picture().slice(0, 0, 2)); });
}
```

Output

```text
insight::encode_jpeg: quality must be between 1 and 100
insight::encode_jpeg: quality must be between 1 and 100
insight::encode_jpeg: expected a UInt8 image; convert it with to_dtype
insight::encode_jpeg: expected an image shaped [1 or 3, height, width]
```
<!-- /example -->

## See Also

- [`decode`](decode.md)
- [`save`](save.md)
- [`encode_webp`](encode_webp.md)
