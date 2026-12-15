<!-- pluss-hand-authored -->

# `pluss::ai::insight::save`

Writes an image to a file.

## Signature

```cpp
void pluss::ai::insight::save(
    const std::string& path, const pluss::Series& image, int quality = 75);
```

## What It Does

Encodes the image in the format the file name ends with, `.jpg`, `.jpeg`, `.png`, `.webp`, `.gif`, `.tif` or `.tiff`, and writes it. Other settings, such as the PNG compression level or WebP's lossless form, are reached through the `encode_*` functions and a file of your own.

## Parameters

`const std::string& path`
: The file to write. Its extension picks the format.

`const pluss::Series& image`
: `[1 or 3, height, width]`. `UInt8` for every format; PNG and TIFF also take `UInt16`, and TIFF `Float32`.

`int quality`
: 1 to 100, for JPEG and WebP; the other formats ignore it.

## Returns

Nothing.

## Errors

A `pluss::Error` when the extension is not one of those above, the file cannot be written, or the image is refused by the chosen format.

## Practical Examples

### Example 1

Every format.

<!-- example: NodeV/reference/io/save_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <filesystem>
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
  // The extension chooses the format.
  for (const std::string name : {"a.png", "a.jpg", "a.jpeg", "a.webp", "a.gif", "a.tif", "a.tiff"}) {
    insight::save(name, scene());
    std::cout << name << ": " << std::filesystem::file_size(name) << " bytes, reads as " << shape(insight::load(name)) << "\n";
  }
}
```

Output

```text
a.png: 150 bytes, reads as [3, 64, 64]
a.jpg: 973 bytes, reads as [3, 64, 64]
a.jpeg: 973 bytes, reads as [3, 64, 64]
a.webp: 258 bytes, reads as [3, 64, 64]
a.gif: 3151 bytes, reads as [3, 64, 64]
a.tif: 10354 bytes, reads as [3, 64, 64]
a.tiff: 10354 bytes, reads as [3, 64, 64]
```
<!-- /example -->

### Example 2

Where quality applies.

<!-- example: NodeV/reference/io/save_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <filesystem>
#include <iostream>

namespace insight = pluss::ai::insight;

// A colour picture of 64 x 64 pixels: red grows to the right, blue downwards, green is half of each.
pluss::Series scene() {
  const auto ramp = pluss::series::arange(0, 64, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)) * 4.0f;
  const auto share = pluss::make_series({1.0f, 0.5f, 0.0f}).reshape({3, 1, 1});
  return (ramp.reshape({1, 1, 64}) * share + ramp.reshape({1, 64, 1}) * (share * -1.0f + 1.0f)).to(pluss::ScalarType::UInt8);
}

int main() {
  // quality applies to JPEG and WebP; PNG, GIF and TIFF ignore it.
  insight::save("low.jpg", scene(), 10);
  insight::save("high.jpg", scene(), 95);
  insight::save("low.png", scene(), 10);
  insight::save("high.png", scene(), 95);
  std::cout << "jpg " << std::filesystem::file_size("low.jpg") << " < " << std::filesystem::file_size("high.jpg") << "\n";
  std::cout << "png " << std::filesystem::file_size("low.png") << " = " << std::filesystem::file_size("high.png") << "\n";
}
```

Output

```text
jpg 756 < 1308
png 150 = 150
```
<!-- /example -->

### Example 3

Extensions are not case-sensitive.

<!-- example: NodeV/reference/io/save_3.cpp -->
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
  // The extension is not case-sensitive.
  insight::save("Upper.PNG", picture());
  std::cout << shape(insight::load("Upper.PNG")) << "\n";
}
```

Output

```text
[3, 4, 6]
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/io/save_4.cpp -->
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
  attempt([] { insight::save("picture.bmp", picture()); });
  attempt([] { insight::save("picture", picture()); });
  attempt([] { insight::save("no_such_folder/picture.png", picture()); });
  attempt([] { insight::save("picture.png", picture().to(pluss::ScalarType::Float32)); });
}
```

Output

```text
insight::save: the path must end in .jpg, .jpeg, .png, .webp, .gif, .tif or .tiff, got 'picture.bmp'
insight::save: the path must end in .jpg, .jpeg, .png, .webp, .gif, .tif or .tiff, got 'picture'
insight::save: cannot write 'no_such_folder/picture.png'
insight::encode_png: expected a UInt8 or UInt16 image; convert it with to_dtype
```
<!-- /example -->

## See Also

- [`load`](load.md)
- [`encode_png`](encode_png.md)
- [`encode_jpeg`](encode_jpeg.md)
