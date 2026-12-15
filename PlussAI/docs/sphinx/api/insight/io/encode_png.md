<!-- pluss-hand-authored -->

# `pluss::ai::insight::encode_png`

Encodes an image as a PNG file.

## Signature

```cpp
pluss::Series pluss::ai::insight::encode_png(
    const pluss::Series& image, int compression = 6);
```

## What It Does

PNG keeps every value: decoding gives back what you encoded. It suits graphics, screenshots, masks and anything you will process further. `UInt8` images are stored with 8 bits a value and `UInt16` images with 16. The result is the file's bytes; [`save`](save.md) writes them to a file for you.

## Parameters

`const pluss::Series& image`
: `[1 or 3, height, width]`, `UInt8` or `UInt16`.

`int compression`
: 0 to 9. 0 stores the values without compressing them; 9 spends the most effort on a smaller file. The values are the same at every level.

## Returns

The bytes of the file, a one-dimensional `UInt8` Series.

## Errors

A `pluss::Error` when `compression` is outside 0 to 9, `image` is not `[1 or 3, height, width]`, or its type is not `UInt8` or `UInt16`.

## Practical Examples

### Example 1

Compression levels.

<!-- example: NodeV/reference/io/encode_png_1.cpp -->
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
  // Lossless: decoding gives the values back. Compression only changes the size.
  for (const int compression : {0, 1, 6, 9}) {
    const auto file = insight::encode_png(scene(), compression);
    std::cout << "compression " << compression << ": " << bytes_of(file) << " bytes, same values "
              << insight::decode(file).equal(scene()) << "\n";
  }
}
```

Output

```text
compression 0: 12432 bytes, same values 1
compression 1: 201 bytes, same values 1
compression 6: 150 bytes, same values 1
compression 9: 138 bytes, same values 1
```
<!-- /example -->

### Example 2

A 16-bit image.

<!-- example: NodeV/reference/io/encode_png_2.cpp -->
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
  // 16-bit values are stored as they are.
  const auto wide = (picture().to(pluss::ScalarType::UInt16) * 257).to(pluss::ScalarType::UInt16);
  const auto back = insight::decode(insight::encode_png(wide));
  std::cout << "highest " << values(back.max()) << ", same values " << back.equal(wide) << "\n";
}
```

Output

```text
highest 54741, same values 1
```
<!-- /example -->

### Example 3

A grey image.

<!-- example: NodeV/reference/io/encode_png_3.cpp -->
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
  const auto back = insight::decode(insight::encode_png(grey));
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

<!-- example: NodeV/reference/io/encode_png_4.cpp -->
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
  attempt([] { (void)insight::encode_png(picture(), 10); });
  attempt([] { (void)insight::encode_png(picture().to(pluss::ScalarType::Float32)); });
  attempt([] { (void)insight::encode_png(picture().unsqueeze(0)); });
}
```

Output

```text
insight::encode_png: compression must be between 0 and 9
insight::encode_png: expected a UInt8 or UInt16 image; convert it with to_dtype
insight::encode_png: expected an image shaped [1 or 3, height, width]
```
<!-- /example -->

## See Also

- [`decode`](decode.md)
- [`save`](save.md)
- [`encode_tiff`](encode_tiff.md)
