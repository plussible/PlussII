# `pluss::ai::insight::SsimOptions`

The constants of [`ssim`](ssim.md).

## Fields

### `peak`

`double`, default 1. The largest value of a pixel.

### `window`

`std::int64_t`, default 11. Pixels across of the Gaussian window. The picture must be at least this large.

### `sigma`

`double`, default 1.5. The width of the Gaussian: smaller counts the nearest pixels more.

### `k1`

`double`, default 0.01. Steadies the ratio of the means.

### `k2`

`double`, default 0.03. Steadies the ratio of the variances.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeV/reference/metrics/SsimOptions_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const insight::SsimOptions defaults;
  std::cout << defaults.peak << " " << defaults.window << " " << defaults.sigma << " " << defaults.k1 << " " << defaults.k2 << "\n";
}
```

Output

```text
1 11 1.5 0.01 0.03
```
<!-- /example -->

### Example 2

The peak.

<!-- example: NodeV/reference/metrics/SsimOptions_2.cpp -->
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
  // peak: pictures of 0 to 255 need peak 255, and give what the same pictures in 0 to 1 give with peak 1, up to rounding.
  const auto dimmed = truth * 0.9f;
  std::cout << values(insight::ssim(dimmed, truth, {.peak = 1.0})) << " " << values(insight::ssim(dimmed * 255.0f, truth * 255.0f, {.peak = 255.0})) << "\n";
}
```

Output

```text
0.9918892 0.991899
```
<!-- /example -->

### Example 3

Window and sigma.

<!-- example: NodeV/reference/metrics/SsimOptions_3.cpp -->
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
  // window and sigma: how far around a pixel is looked at, and how much the near ones weigh.
  const auto dimmed = truth * 0.9f;
  for (const auto& options : {insight::SsimOptions{.window = 11, .sigma = 1.5}, insight::SsimOptions{.window = 7, .sigma = 1.5}, insight::SsimOptions{.window = 7, .sigma = 0.5}}) {
    std::cout << "window " << options.window << ", sigma " << options.sigma << ": " << values(insight::ssim(dimmed, truth, options)) << "\n";
  }
}
```

Output

```text
window 11, sigma 1.5: 0.9918892
window 7, sigma 1.5: 0.99206185
window 7, sigma 0.5: 0.9940316
```
<!-- /example -->

### Example 4

The constants.

<!-- example: NodeV/reference/metrics/SsimOptions_4.cpp -->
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
  // k1 and k2 keep the ratios steady where a window is nearly flat, so they matter most there.
  const auto flat = pluss::series::full({1, 16, 16}, 0.5, pluss::ScalarType::Float32);
  const auto lower = pluss::series::full({1, 16, 16}, 0.4, pluss::ScalarType::Float32);
  std::cout << values(insight::ssim(lower, flat)) << " " << values(insight::ssim(lower, flat, {.k1 = 0.1, .k2 = 0.1})) << "\n";
}
```

Output

```text
0.9756157 0.9761905
```
<!-- /example -->

## See Also

- [`ssim`](ssim.md)
