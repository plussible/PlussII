# `pluss::ai::sonic::MfccOptions`

How [`mfcc`](mfcc.md) forms its coefficients.

## Fields

### `n_mfcc`

`std::int64_t`, default 40. Coefficients kept, at most the number of mel bands.

### `log_mels`

`bool`, default `false`. `false` puts the band energies in decibels, limited to 80 dB below the loudest; `true` takes their natural logarithm.

### `ortho`

`bool`, default `true`. Use the orthonormal cosine transform. `false` leaves it unscaled.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeA/reference/features/MfccOptions_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::MfccOptions o;
  std::cout << o.n_mfcc << " coefficients, natural log " << o.log_mels << ", orthonormal " << o.ortho << "\n";
}
```

Output

```text
40 coefficients, natural log 0, orthonormal 1
```
<!-- /example -->

### Example 2

Different numbers of coefficients.

<!-- example: NodeA/reference/features/MfccOptions_2.cpp -->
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
  for (const std::int64_t n : {13, 20, 40}) {
    std::cout << shape(sonic::mfcc(tone(440.0, 8000), 8000, {.n_mfcc = n}, {.n_fft = 256}, {.n_mels = 40})) << "\n";
  }
}
```

Output

```text
[13, 63]
[20, 63]
[40, 63]
```
<!-- /example -->

### Example 3

The two logarithms.

<!-- example: NodeA/reference/features/MfccOptions_3.cpp -->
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
  // Decibels against the natural logarithm, in the first coefficient.
  const pluss::Series wave = tone(440.0, 8000);
  for (const bool natural : {false, true}) {
    const pluss::Series c = sonic::mfcc(wave, 8000, {.log_mels = natural}, {.n_fft = 256}, {.n_mels = 40});
    std::cout << natural << ": " << c.select(0, 0).mean().item<float>() << "\n";
  }
}
```

Output

```text
0: -251.444
1: -64.8853
```
<!-- /example -->

## See Also

- [`mfcc`](mfcc.md)
