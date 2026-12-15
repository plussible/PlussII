<!-- pluss-hand-authored -->

# `pluss::ai::sonic::lfcc`

Linear-frequency cepstral coefficients.

## Signature

```cpp
pluss::Series pluss::ai::sonic::lfcc(
    const pluss::Series& waveform, std::int64_t sample_rate, const pluss::ai::sonic::LfccOptions& options = {},
    const pluss::ai::sonic::SpectrogramOptions& spectrum = {});
```

## What It Does

Like [`mfcc`](mfcc.md), with evenly spaced filters in place of mel bands. Choose it when detail at high frequencies
matters, as it can for telling machine-made speech from recorded speech. It is differentiable.

## Parameters

`const pluss::Series& waveform`
: A floating waveform, `[..., samples]`.

`std::int64_t sample_rate`
: The waveform's rate.

`const pluss::ai::sonic::LfccOptions& options`
: Filters and coefficients. See [`LfccOptions`](LfccOptions.md).

`const pluss::ai::sonic::SpectrogramOptions& spectrum`
: The frames. `power` must be set.

## Returns

`[..., n_lfcc, frames]` in the waveform's type.

## Errors

A `pluss::Error` when `n_lfcc` is not between 1 and `n_filters`, `power` is none, or the waveform is not floating.

## Practical Examples

### Example 1

Thirteen coefficients per frame.

<!-- example: NodeA/reference/features/lfcc_1.cpp -->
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

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// The shape as text, e.g. [2, 40, 51].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  const pluss::Series c = sonic::lfcc(tone(440.0, 8000), 8000, {.n_lfcc = 13, .n_filters = 40}, {.n_fft = 256});

  std::cout << shape(c) << "\n";
  std::cout << values(c.select(-1, 10).slice(0, 0, 4)) << "\n";
}
```

Output

```text
[13, 63]
-280.95456 56.14543 46.944965 33.107075
```
<!-- /example -->

### Example 2

What the two switches change.

<!-- example: NodeA/reference/features/lfcc_2.cpp -->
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

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  const pluss::Series wave = tone(440.0, 8000);
  const auto first = [&](const sonic::LfccOptions& o) {
    return values(sonic::lfcc(wave, 8000, o, {.n_fft = 256}).select(-1, 10));
  };
  std::cout << "decibels, orthonormal " << first({.n_lfcc = 3, .n_filters = 40}) << "\n";
  std::cout << "natural logarithm     " << first({.n_lfcc = 3, .n_filters = 40, .log_linear = true}) << "\n";
  std::cout << "not orthonormal       " << first({.n_lfcc = 3, .n_filters = 40, .ortho = false}) << "\n";
}
```

Output

```text
decibels, orthonormal -280.95456 56.14543 46.944965
natural logarithm     -74.65053 16.835533 13.668798
not orthonormal       -3553.8271 502.18008 419.88852
```
<!-- /example -->

### Example 3

Beside `mfcc` on two high tones.

<!-- example: NodeA/reference/features/lfcc_3.cpp -->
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
  // Two tones near the top of the range, which linear bands keep apart better than mel bands.
  const auto difference = [](const pluss::Series& a, const pluss::Series& b) { return (a - b).abs().mean().item<float>(); };
  const pluss::Series x = tone(3200.0, 8000), y = tone(3400.0, 8000);
  std::cout << "lfcc " << difference(sonic::lfcc(x, 8000, {.n_lfcc = 20, .n_filters = 40}), sonic::lfcc(y, 8000, {.n_lfcc = 20, .n_filters = 40})) << "\n";
  std::cout << "mfcc " << difference(sonic::mfcc(x, 8000, {.n_mfcc = 20}, {}, {.n_mels = 40}), sonic::mfcc(y, 8000, {.n_mfcc = 20}, {}, {.n_mels = 40})) << "\n";
}
```

Output

```text
lfcc 24.6202
mfcc 14.8343
```
<!-- /example -->

### Example 4

The errors.

<!-- example: NodeA/reference/features/lfcc_4.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <optional>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

int main() {
  const auto attempt = [](std::int64_t n, const sonic::SpectrogramOptions& o) {
    try {
      sonic::lfcc(tone(440.0, 800), 8000, {.n_lfcc = n, .n_filters = 40}, o);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(0, {});
  attempt(41, {});
  attempt(13, {.power = std::nullopt});
}
```

Output

```text
sonic::lfcc: needs 0 < n_lfcc <= n_filters.
sonic::lfcc: needs 0 < n_lfcc <= n_filters.
sonic::lfcc: needs real energies or magnitudes; set a power.
```
<!-- /example -->

## See Also

- [`LfccOptions`](LfccOptions.md)
- [`mfcc`](mfcc.md)
