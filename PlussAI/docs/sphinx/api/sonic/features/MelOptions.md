# `pluss::ai::sonic::MelOptions`

The mel bands used by [`mel_filters`](mel_filters.md), [`mel_spectrogram`](mel_spectrogram.md) and [`mfcc`](mfcc.md).

## Fields

### `n_mels`

`std::int64_t`, default 128. The number of bands. Keep it well below `n_fft / 2 + 1`, or some bands are empty.

### `f_min`

`double`, default 0. The lowest frequency covered, in hertz.

### `f_max`

`double`, default 0, meaning half the sample rate. The highest frequency covered.

### `scale`

`pluss::ai::sonic::MelScale`, default `Htk`. `Htk` is one logarithmic formula over the whole range; `Slaney` is linear below 1000 Hz and logarithmic above.

### `norm`

`pluss::ai::sonic::MelNorm`, default `None`, which gives every triangle height 1. `Slaney` divides each by its width, so that wide high bands do not count for more.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeA/reference/features/MelOptions_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::MelOptions o;
  std::cout << o.n_mels << " bands, f_min " << o.f_min << ", f_max " << o.f_max << "\n";
  std::cout << "Htk " << (o.scale == sonic::MelScale::Htk) << ", no norm " << (o.norm == sonic::MelNorm::None) << "\n";
}
```

Output

```text
128 bands, f_min 0, f_max 0
Htk 1, no norm 1
```
<!-- /example -->

### Example 2

Different numbers of bands.

<!-- example: NodeA/reference/features/MelOptions_2.cpp -->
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
  // The number of bands is the number of rows a model sees.
  for (const std::int64_t bands : {20, 40, 80}) {
    std::cout << shape(sonic::mel_spectrogram(tone(440.0, 8000), 8000, {.n_fft = 512}, {.n_mels = bands})) << "\n";
  }
}
```

Output

```text
[20, 32]
[40, 32]
[80, 32]
```
<!-- /example -->

### Example 3

A narrower frequency range.

<!-- example: NodeA/reference/features/MelOptions_3.cpp -->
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
  // A range leaves out what is outside it: a 100 Hz hum is not seen above 300 Hz.
  const pluss::Series hum = tone(100.0, 8000);
  const float all = sonic::mel_spectrogram(hum, 8000, {}, {.n_mels = 20}).sum().item<float>();
  const float above = sonic::mel_spectrogram(hum, 8000, {}, {.n_mels = 20, .f_min = 300.0, .f_max = 3400.0}).sum().item<float>();
  std::cout << "share left " << above / all << "\n";
}
```

Output

```text
share left 0.00011068
```
<!-- /example -->

## See Also

- [`mel_filters`](mel_filters.md)
