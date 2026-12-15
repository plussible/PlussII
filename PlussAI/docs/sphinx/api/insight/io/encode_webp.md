<!-- pluss-hand-authored -->

# `pluss::ai::insight::encode_webp`

Encodes an image as a WebP file.

## Signature

```cpp
pluss::Series pluss::ai::insight::encode_webp(
    const pluss::Series& image, int quality = 75, bool lossless = false);
```

## What It Does

WebP has a lossy form, like JPEG and often smaller for the same look, and a lossless one that keeps every value, like PNG. Choose with `lossless`. A WebP file always holds colour, so a one-channel image is read back with three equal channels unless you ask for `Gray`.

## Parameters

`const pluss::Series& image`
: `[1 or 3, height, width]`, `UInt8`.

`int quality`
: 1 to 100. For the lossy form, higher keeps more detail. For the lossless form the values are the same at every quality.

`bool lossless`
: `true` keeps every value; `false` (the default) is lossy.

## Returns

The bytes of the file, a one-dimensional `UInt8` Series.

## Errors

A `pluss::Error` when `quality` is outside 1 to 100, `image` is not `[1 or 3, height, width]`, or it is not `UInt8`.

## Practical Examples

### Example 1

Quality of the lossy form.

<!-- example: NodeV/reference/io/encode_webp_1.cpp -->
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
  // Lossy: quality trades size for detail.
  for (const int quality : {10, 50, 95}) {
    const auto file = insight::encode_webp(scene(), quality);
    std::cout << "quality " << quality << ": " << bytes_of(file) << " bytes, mean difference "
              << error_of(insight::decode(file), scene()) << "\n";
  }
}
```

Output

```text
quality 10: 150 bytes, mean difference 2.86898
quality 50: 246 bytes, mean difference 2.68962
quality 95: 394 bytes, mean difference 0.809489
```
<!-- /example -->

### Example 2

Lossy and lossless.

<!-- example: NodeV/reference/io/encode_webp_2.cpp -->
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
  // Lossless keeps every value; quality then only affects the effort spent on size.
  const auto file = insight::encode_webp(scene(), 75, true);
  std::cout << bytes_of(file) << " bytes, same values " << insight::decode(file).equal(scene()) << "\n";
  const auto lossy = insight::encode_webp(scene(), 75, false);
  std::cout << bytes_of(lossy) << " bytes, same values " << insight::decode(lossy).equal(scene()) << "\n";
  for (const int quality : {10, 100}) {
    const auto file = insight::encode_webp(scene(), quality, true);
    std::cout << "lossless, quality " << quality << ": " << bytes_of(file) << " bytes, same values " << insight::decode(file).equal(scene()) << "\n";
  }
}
```

Output

```text
92 bytes, same values 1
258 bytes, same values 0
lossless, quality 10: 92 bytes, same values 1
lossless, quality 100: 92 bytes, same values 1
```
<!-- /example -->

### Example 3

A grey image.

<!-- example: NodeV/reference/io/encode_webp_3.cpp -->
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
  // WebP stores colour: a grey image comes back with three equal channels.
  const auto grey = scene().slice(0, 0, 1);
  const auto back = insight::decode(insight::encode_webp(grey, 75, true));
  std::cout << shape(back) << ", channels equal " << (back.select(0, 0).equal(back.select(0, 2))) << "\n";
  std::cout << "as Gray " << shape(insight::decode(insight::encode_webp(grey, 75, true), insight::ImageReadMode::Gray)) << "\n";
}
```

Output

```text
[3, 64, 64], channels equal 1
as Gray [1, 64, 64]
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/io/encode_webp_4.cpp -->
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
  attempt([] { (void)insight::encode_webp(picture(), 0); });
  attempt([] { (void)insight::encode_webp(picture(), 101); });
  attempt([] { (void)insight::encode_webp(picture().to(pluss::ScalarType::Float32)); });
}
```

Output

```text
insight::encode_webp: quality must be between 1 and 100
insight::encode_webp: quality must be between 1 and 100
insight::encode_webp: expected a UInt8 image; convert it with to_dtype
```
<!-- /example -->

## See Also

- [`decode`](decode.md)
- [`encode_jpeg`](encode_jpeg.md)
- [`encode_png`](encode_png.md)
