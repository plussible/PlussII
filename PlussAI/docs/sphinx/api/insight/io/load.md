<!-- pluss-hand-authored -->

# `pluss::ai::insight::load`

Reads an image file.

## Signature

```cpp
pluss::Series pluss::ai::insight::load(
    const std::string& path,
    pluss::ai::insight::ImageReadMode mode = pluss::ai::insight::ImageReadMode::Unchanged);
```

## What It Does

Reads the whole file and decodes it with [`decode`](decode.md); everything said there about the result's shape and type holds. The format is found from the content, so the extension does not matter.

## Parameters

`const std::string& path`
: The file to read.

`pluss::ai::insight::ImageReadMode mode`
: The channels you want. See [`ImageReadMode`](ImageReadMode.md).

## Returns

The image, `[channels, height, width]`, on the CPU.

## Errors

A `pluss::Error` when the file cannot be opened, is empty, or does not hold a readable image.

## Practical Examples

### Example 1

Save, then load.

<!-- example: NodeV/reference/io/load_1.cpp -->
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
  // Write a picture to a file, then read the file.
  insight::save("picture.png", picture());
  const auto image = insight::load("picture.png");
  std::cout << shape(image) << ", same values " << image.equal(picture()) << "\n";
}
```

Output

```text
[3, 4, 6], same values 1
```
<!-- /example -->

### Example 2

Choosing the channels.

<!-- example: NodeV/reference/io/load_2.cpp -->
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
  // The mode decides the channels, whatever the file holds.
  insight::save("picture.png", picture());
  for (const auto mode : {insight::ImageReadMode::Gray, insight::ImageReadMode::Rgb, insight::ImageReadMode::Rgba}) {
    std::cout << shape(insight::load("picture.png", mode)) << "\n";
  }
}
```

Output

```text
[1, 4, 6]
[3, 4, 6]
[4, 4, 6]
```
<!-- /example -->

### Example 3

The extension does not matter.

<!-- example: NodeV/reference/io/load_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <filesystem>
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
  // The format comes from the content: a PNG file with a wrong extension still reads.
  insight::save("picture.png", picture());
  std::filesystem::rename("picture.png", "picture.dat");
  std::cout << shape(insight::load("picture.dat")) << "\n";
}
```

Output

```text
[3, 4, 6]
```
<!-- /example -->

### Example 4

Files that cannot be read.

<!-- example: NodeV/reference/io/load_4.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <fstream>
#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  std::ofstream("empty.png").close();
  std::ofstream("notes.png") << "this is not an image";
  attempt([] { (void)insight::load("missing.png"); });
  attempt([] { (void)insight::load("empty.png"); });
  attempt([] { (void)insight::load("notes.png"); });
}
```

Output

```text
insight::load: cannot open 'missing.png'
insight::load: 'empty.png' is empty
insight::decode: unsupported image encoding; JPEG, PNG, WebP, GIF and TIFF are supported
```
<!-- /example -->

## See Also

- [`decode`](decode.md)
- [`save`](save.md)
- [`ImageReadMode`](ImageReadMode.md)
