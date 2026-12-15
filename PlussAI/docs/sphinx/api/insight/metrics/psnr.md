<!-- pluss-hand-authored -->

# `pluss::ai::insight::psnr`

Peak signal to noise ratio of pictures against the true ones.

## Signature

```cpp
pluss::Series pluss::ai::insight::psnr(
    const pluss::Series& pictures, const pluss::Series& truth, double peak = 1.0);
```

## What It Does

The error between a model's pictures and the true ones, in decibels: ```{math}
10 \log_{10} \frac{\text{peak}^2}{\text{mean squared error}}
```
Higher is better; equal pictures give infinity. Both compare pictures with the true ones: `[channels, height, width]` gives one number, `[N, channels, height, width]` one for each picture. Values are `Float32` or `Float64` running from 0 to `peak`. Both are differentiable, so `1 - ssim(out, truth).mean()` can be trained on.

PSNR compares each pixel alone; [`ssim`](ssim.md) also looks at the structure around it.

## Parameters

`const pluss::Series& pictures`
: What a model made. `[channels, height, width]` or `[N, channels, height, width]`, `Float32` or `Float64`.

`const pluss::Series& truth`
: The true pictures, of the same shape and type.

`double peak`
: The largest value a pixel can take: 1 for pictures in 0 to 1, 255 for pictures in 0 to 255.

## Returns

A `Float` Series: a single number for one picture, `[N]` for a batch.

## Errors

A `pluss::Error` when the pictures are not `[channels, height, width]` or `[N, channels, height, width]`, differ in size from the truth, are not both `Float32` or both `Float64`, or `peak` is not positive.

## Practical Examples

### Example 1

A picture.

<!-- example: NodeV/reference/metrics/psnr_1.cpp -->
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
  // A picture and a dimmed copy of it: the noise is one tenth of each value.
  const auto dimmed = truth * 0.9f;
  std::cout << values(insight::psnr(dimmed, truth)) << " dB\n";
}
```

Output

```text
25.028965 dB
```
<!-- /example -->

### Example 2

A batch.

<!-- example: NodeV/reference/metrics/psnr_2.cpp -->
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
  // A batch gives a number for each picture: a copy off by 0.1 of each value, and one off by 0.3.
  const auto batch = pluss::series::pile({truth * 0.9f, truth * 0.7f}, 0);
  const auto reference = pluss::series::pile({truth, truth}, 0);
  std::cout << shape(insight::psnr(batch, reference)) << " " << values(insight::psnr(batch, reference)) << "\n";
}
```

Output

```text
[2] 25.028965 15.486544
```
<!-- /example -->

### Example 3

The peak.

<!-- example: NodeV/reference/metrics/psnr_3.cpp -->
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
  // peak says where the values end: pictures of 0 to 255 give the same number as the same pictures scaled to 0 to 1, up to rounding.
  const auto dimmed = truth * 0.9f;
  std::cout << values(insight::psnr(dimmed, truth, 1.0)) << " " << values(insight::psnr(dimmed * 255.0f, truth * 255.0f, 255.0)) << "\n";
}
```

Output

```text
25.028965 25.028969
```
<!-- /example -->

### Example 4

Equal pictures.

<!-- example: NodeV/reference/metrics/psnr_4.cpp -->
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
  // Equal pictures have no error at all.
  std::cout << values(insight::psnr(truth, truth)) << "\n";
}
```

Output

```text
inf
```
<!-- /example -->

### Example 5

Calls that are refused.

<!-- example: NodeV/reference/metrics/psnr_5.cpp -->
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

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  const auto truth = insight::to_dtype(scene(), pluss::ScalarType::Float32, true);
  attempt([&] { (void)insight::psnr(truth, truth.slice(1, 0, 32)); });
  attempt([&] { (void)insight::psnr(scene(), scene()); });
  attempt([&] { (void)insight::psnr(truth, truth, 0.0); });
}
```

Output

```text
insight::psnr: the pictures and the truth differ in size
insight::psnr: both must be Float32 or both Float64
insight::psnr: peak must be positive
```
<!-- /example -->

## See Also

- [`ssim`](ssim.md)
- [`to_dtype`](../convert/to_dtype.md)
