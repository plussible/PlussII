<!-- pluss-hand-authored -->

# `pluss::ai::insight::grayscale`

Turns a colour image into grey.

## Signature

```cpp
pluss::Series pluss::ai::insight::grayscale(
    const pluss::Series& image, std::int64_t channels = 1);
```

## What It Does

Replaces each pixel by its luma, 0.2989 red + 0.587 green + 0.114 blue, in the image's own type. With `channels` 3 the grey is repeated over three channels, so that a colour model can take the result. A fraction in an integer type is cut, not rounded. A one-channel image is taken to be grey already and is returned as it is. To get grey when reading a file, use `ImageReadMode::Gray` in [`decode`](../io/decode.md).

## Parameters

`const pluss::Series& image`
: `[3, height, width]` or `[1, height, width]`, or a batch with a leading dimension.

`std::int64_t channels`
: 1 (the default) gives one channel; 3 repeats the grey over three.

## Returns

A new Series of the type of `image` with `channels` channels.

## Errors

A `pluss::Error` when `channels` is not 1 or 3, or `image` does not have 1 or 3 channels.

## Practical Examples

### Example 1

The luma of two pixels.

<!-- example: NodeV/reference/color/grayscale_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // The luma of each pixel: 0.2989 red + 0.587 green + 0.114 blue.
  std::cout << values(pixels()) << "\n";
  std::cout << shape(insight::grayscale(pixels())) << " " << values(insight::grayscale(pixels())) << "\n";
}
```

Output

```text
200 30 90 20 40 230
[1, 1, 2] 117 46
```
<!-- /example -->

### Example 2

Three equal channels.

<!-- example: NodeV/reference/color/grayscale_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // channels = 3 repeats the grey over three channels, for a model that wants colour input.
  const auto grey = insight::grayscale(pixels(), 3);
  std::cout << shape(grey) << "\n" << values(grey) << "\n";
}
```

Output

```text
[3, 1, 2]
117 46 117 46 117 46
```
<!-- /example -->

### Example 3

Grey input and batches.

<!-- example: NodeV/reference/color/grayscale_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // An image that is already grey is returned as it is; a batch converts all its pictures.
  const auto grey = insight::grayscale(pixels());
  std::cout << "already grey: " << insight::grayscale(grey).equal(grey) << "\n";
  const auto batch = pixels().unsqueeze(0);
  std::cout << "batch " << shape(insight::grayscale(batch)) << "\n";
}
```

Output

```text
already grey: 1
batch [1, 1, 1, 2]
```
<!-- /example -->

### Example 4

A float image.

<!-- example: NodeV/reference/color/grayscale_4.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Float images keep their type and range.
  const auto image = insight::to_dtype(pixels(), pluss::ScalarType::Float32, true);
  std::cout << values(insight::grayscale(image)) << "\n";
}
```

Output

```text
0.45949024 0.18402746
```
<!-- /example -->

### Example 5

Calls that are refused.

<!-- example: NodeV/reference/color/grayscale_5.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt([] { (void)insight::grayscale(pixels(), 2); });
  attempt([] { (void)insight::grayscale(pixels().slice(0, 0, 2)); });
}
```

Output

```text
insight::grayscale: channels must be 1 or 3
insight::grayscale: expected an image with 1 or 3 channels
```
<!-- /example -->

## See Also

- [`adjust_saturation`](adjust_saturation.md)
- [`ImageReadMode`](../io/ImageReadMode.md)
