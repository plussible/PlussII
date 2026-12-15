<!-- pluss-hand-authored -->

# `pluss::ai::insight::encode_tiff`

Encodes an image as a TIFF file.

## Signature

```cpp
pluss::Series pluss::ai::insight::encode_tiff(
    const pluss::Series& image, int compression = 6);
```

## What It Does

TIFF keeps every value and every type: `UInt8`, `UInt16` and `Float32` images are stored as they are, which makes it the format for scientific and medical pictures and for results you will process further. The result is the file's bytes; [`save`](save.md) writes them to a file for you.

## Parameters

`const pluss::Series& image`
: `[1 or 3, height, width]`, `UInt8`, `UInt16` or `Float32`.

`int compression`
: 0 to 9. 0 stores the values as they are; higher levels compress with deflate. The values are the same at every level.

## Returns

The bytes of the file, a one-dimensional `UInt8` Series.

## Errors

A `pluss::Error` when `compression` is outside 0 to 9, `image` is not `[1 or 3, height, width]`, or its type is not `UInt8`, `UInt16` or `Float32`.

## Practical Examples

### Example 1

Compression levels.

<!-- example: NodeV/reference/io/encode_tiff_1.cpp -->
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

int main() {
  // Lossless at every compression level; 0 stores the values as they are.
  for (const int compression : {0, 1, 6, 9}) {
    const auto file = insight::encode_tiff(scene(), compression);
    std::cout << "compression " << compression << ": " << bytes_of(file) << " bytes, same values "
              << insight::decode(file).equal(scene()) << "\n";
  }
}
```

Output

```text
compression 0: 12434 bytes, same values 1
compression 1: 10354 bytes, same values 1
compression 6: 10354 bytes, same values 1
compression 9: 10354 bytes, same values 1
```
<!-- /example -->

### Example 2

16-bit and floating-point images.

<!-- example: NodeV/reference/io/encode_tiff_2.cpp -->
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
  // 16-bit and floating-point images are stored as they are, and read back with their type.
  const auto wide = (picture().to(pluss::ScalarType::UInt16) * 257).to(pluss::ScalarType::UInt16);
  const auto real = picture().to(pluss::ScalarType::Float32) / 255.0f;
  const auto from_wide = insight::decode(insight::encode_tiff(wide));
  const auto from_real = insight::decode(insight::encode_tiff(real));
  std::cout << "UInt16: same values " << from_wide.equal(wide) << ", type kept " << (from_wide.scalar_type() == pluss::ScalarType::UInt16) << "\n";
  std::cout << "Float32: same values " << from_real.equal(real) << ", type kept " << (from_real.scalar_type() == pluss::ScalarType::Float32) << "\n";
}
```

Output

```text
UInt16: same values 1, type kept 1
Float32: same values 1, type kept 1
```
<!-- /example -->

### Example 3

A grey image.

<!-- example: NodeV/reference/io/encode_tiff_3.cpp -->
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
  const auto grey = scene().slice(0, 0, 1);
  const auto back = insight::decode(insight::encode_tiff(grey));
  std::cout << shape(back) << ", same values " << back.equal(grey) << "\n";
}
```

Output

```text
[1, 64, 64], same values 1
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/io/encode_tiff_4.cpp -->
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
  attempt([] { (void)insight::encode_tiff(picture(), 12); });
  attempt([] { (void)insight::encode_tiff(picture().to(pluss::ScalarType::Float64)); });
  attempt([] { (void)insight::encode_tiff(picture().slice(0, 0, 2)); });
}
```

Output

```text
insight::encode_tiff: compression must be between 0 and 9
insight::encode_tiff: expected a UInt8, UInt16 or Float32 image; convert it with to_dtype
insight::encode_tiff: expected an image shaped [1 or 3, height, width]
```
<!-- /example -->

## See Also

- [`decode`](decode.md)
- [`save`](save.md)
- [`encode_png`](encode_png.md)
