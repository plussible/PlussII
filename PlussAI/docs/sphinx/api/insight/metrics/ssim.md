<!-- pluss-hand-authored -->

# `pluss::ai::insight::ssim`

Structural similarity of pictures to the true ones.

## Signature

```cpp
pluss::Series pluss::ai::insight::ssim(
    const pluss::Series& pictures, const pluss::Series& truth,
    const pluss::ai::insight::SsimOptions& options = {});
```

## What It Does

Compares, around each pixel, the brightness, contrast and structure of the model's picture with the true one, and averages over the positions and the channels. 1 means equal pictures. The window stays inside the picture, which must be at least as large as it. Both compare pictures with the true ones: `[channels, height, width]` gives one number, `[N, channels, height, width]` one for each picture. Values are `Float32` or `Float64` running from 0 to `peak`. Both are differentiable, so `1 - ssim(out, truth).mean()` can be trained on.

## Parameters

`const pluss::Series& pictures`
: What a model made. `[channels, height, width]` or `[N, channels, height, width]`, `Float32` or `Float64`.

`const pluss::Series& truth`
: The true pictures, of the same shape and type.

`const pluss::ai::insight::SsimOptions& options`
: Peak, window and constants. See [`SsimOptions`](SsimOptions.md).

## Returns

A `Float` Series: a single number for one picture, `[N]` for a batch.

## Errors

A `pluss::Error` when the pictures are not `[channels, height, width]` or `[N, channels, height, width]`, differ in size from the truth, are not both `Float32` or both `Float64`, are smaller than the window, or the peak, window or sigma is not positive.

## Practical Examples

### Example 1

Equal and different pictures.

<!-- example: NodeV/reference/metrics/ssim_1.cpp -->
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

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  const auto truth = insight::to_dtype(scene(), pluss::ScalarType::Float32, true);
  std::cout << values(insight::ssim(truth, truth)) << "\n";
  std::cout << values(insight::ssim(truth * 0.9f, truth)) << "\n";
}
```

Output

```text
1
0.9918892
```
<!-- /example -->

### Example 2

A batch.

<!-- example: NodeV/reference/metrics/ssim_2.cpp -->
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

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  const auto truth = insight::to_dtype(scene(), pluss::ScalarType::Float32, true);
  // A batch gives a number for each picture.
  const auto batch = pluss::series::pile({truth * 0.9f, truth * 0.5f}, 0);
  const auto reference = pluss::series::pile({truth, truth}, 0);
  std::cout << shape(insight::ssim(batch, reference)) << " " << values(insight::ssim(batch, reference)) << "\n";
}
```

Output

```text
[2] 0.9918892 0.7391148
```
<!-- /example -->

### Example 3

The window.

<!-- example: NodeV/reference/metrics/ssim_3.cpp -->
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

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  const auto truth = insight::to_dtype(scene(), pluss::ScalarType::Float32, true);
  // A smaller window looks at less around each pixel.
  const auto dimmed = truth * 0.9f;
  std::cout << "window 11: " << values(insight::ssim(dimmed, truth)) << "\n";
  std::cout << "window 7:  " << values(insight::ssim(dimmed, truth, {.window = 7, .sigma = 1.0})) << "\n";
}
```

Output

```text
window 11: 0.9918892
window 7:  0.99291086
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/metrics/ssim_4.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// A small colour picture of 4 x 6 pixels: a ramp in each of three channels.
pluss::Series picture() {
  const auto at = pluss::series::arange(0, 72, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * 3.0f).reshape({3, 4, 6}).to(pluss::ScalarType::UInt8);
}

// A colour picture of 64 x 64 pixels: red grows to the right, blue downwards, green is half of each.
pluss::Series scene() {
  const auto ramp = pluss::series::arange(0, 64, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)) * 4.0f;
  const auto share = pluss::make_series({1.0f, 0.5f, 0.0f}).reshape({3, 1, 1});
  return (ramp.reshape({1, 1, 64}) * share + ramp.reshape({1, 64, 1}) * (share * -1.0f + 1.0f)).to(pluss::ScalarType::UInt8);
}

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  const auto truth = insight::to_dtype(scene(), pluss::ScalarType::Float32, true);
  attempt([&] { (void)insight::ssim(picture().to(pluss::ScalarType::Float32), picture().to(pluss::ScalarType::Float32)); });
  attempt([&] { (void)insight::ssim(truth, truth.slice(1, 0, 32)); });
  attempt([&] { (void)insight::ssim(truth, truth, {.sigma = 0.0}); });
}
```

Output

```text
insight::ssim: the pictures are smaller than the window
insight::ssim: the pictures and the truth differ in size
insight::ssim: the window and sigma must be positive
```
<!-- /example -->

## See Also

- [`SsimOptions`](SsimOptions.md)
- [`psnr`](psnr.md)
