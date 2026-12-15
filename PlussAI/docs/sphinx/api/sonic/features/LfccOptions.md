# `pluss::ai::sonic::LfccOptions`

The filters and coefficients of [`lfcc`](lfcc.md) and [`linear_filters`](linear_filters.md).

## Fields

### `n_lfcc`

`std::int64_t`, default 40. Coefficients kept, at most `n_filters`.

### `n_filters`

`std::int64_t`, default 128. Evenly spaced filters.

### `f_min`

`double`, default 0. The lowest frequency covered, in hertz.

### `f_max`

`double`, default 0, meaning half the sample rate.

### `log_linear`

`bool`, default `false`. `false` puts the filter energies in decibels; `true` takes their natural logarithm.

### `ortho`

`bool`, default `true`. Use the orthonormal cosine transform.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeA/reference/features/LfccOptions_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::LfccOptions o;
  std::cout << o.n_lfcc << " of " << o.n_filters << " filters, f_min " << o.f_min << ", f_max " << o.f_max << "\n";
  std::cout << "natural log " << o.log_linear << ", orthonormal " << o.ortho << "\n";
}
```

Output

```text
40 of 128 filters, f_min 0, f_max 0
natural log 0, orthonormal 1
```
<!-- /example -->

### Example 2

Different numbers of coefficients.

<!-- example: NodeA/reference/features/LfccOptions_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <string>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

// The shape as text, e.g. [2, 40, 51].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  for (const std::int64_t n : {13, 40}) {
    std::cout << shape(sonic::lfcc(tone(440.0, 8000), 8000, {.n_lfcc = n, .n_filters = 64}, {.n_fft = 512})) << "\n";
  }
}
```

Output

```text
[13, 32]
[40, 32]
```
<!-- /example -->

### Example 3

A lower limit that shuts out a hum.

<!-- example: NodeA/reference/features/LfccOptions_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

int main() {
  // A range that leaves out a low hum changes the coefficients much less when the hum is added.
  const pluss::Series voice_like = tone(1500.0, 8000);
  const pluss::Series humming = voice_like + tone(60.0, 8000);
  for (const double f_min : {0.0, 300.0}) {
    const sonic::LfccOptions o{.n_lfcc = 13, .n_filters = 40, .f_min = f_min};
    const pluss::Series change = sonic::lfcc(voice_like, 8000, o) - sonic::lfcc(humming, 8000, o);
    std::cout << "f_min " << f_min << ": change " << change.abs().mean().item<float>() << "\n";
  }
}
```

Output

```text
f_min 0: change 16.3779
f_min 300: change 0.15391
```
<!-- /example -->

## See Also

- [`lfcc`](lfcc.md)
