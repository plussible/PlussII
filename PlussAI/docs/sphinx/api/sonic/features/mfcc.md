<!-- pluss-hand-authored -->

# `pluss::ai::sonic::mfcc`

Mel-frequency cepstral coefficients: the shape of the spectrum in a few numbers per frame.

## Signature

```cpp
pluss::Series pluss::ai::sonic::mfcc(
    const pluss::Series& waveform, std::int64_t sample_rate, const pluss::ai::sonic::MfccOptions& options = {},
    const pluss::ai::sonic::SpectrogramOptions& spectrum = {}, const pluss::ai::sonic::MelOptions& mel = {});
```

## What It Does

Takes a [`mel_spectrogram`](mel_spectrogram.md), puts it on a logarithmic scale and applies a cosine transform across
the bands. The first few coefficients describe the broad shape of the spectrum, which carries most of what tells sounds
apart, so they make compact features for small models. It is differentiable.

## Parameters

`const pluss::Series& waveform`
: A floating waveform, `[..., samples]`.

`std::int64_t sample_rate`
: The waveform's rate.

`const pluss::ai::sonic::MfccOptions& options`
: How many coefficients and how they are formed. See [`MfccOptions`](MfccOptions.md).

`const pluss::ai::sonic::SpectrogramOptions& spectrum`
: The frames. `power` must be set.

`const pluss::ai::sonic::MelOptions& mel`
: The bands the coefficients are taken from.

## Returns

`[..., n_mfcc, frames]` in the waveform's type.

## Errors

A `pluss::Error` when `n_mfcc` is not between 1 and `n_mels`, `power` is none, or the waveform is not floating.

## Practical Examples

### Example 1

Thirteen coefficients per frame.

<!-- example: NodeA/reference/features/mfcc_1.cpp -->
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
  const pluss::Series wave = tone(440.0, 8000);

  const pluss::Series coefficients = sonic::mfcc(wave, 8000, {.n_mfcc = 13}, {.n_fft = 256}, {.n_mels = 40});

  std::cout << shape(coefficients) << "\n";
  std::cout << values(coefficients.select(-1, 10).slice(0, 0, 4)) << "\n";
}
```

Output

```text
[13, 63]
-259.5499 63.98503 2.0722508 -54.831543
```
<!-- /example -->

### Example 2

What the two switches change.

<!-- example: NodeA/reference/features/mfcc_2.cpp -->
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
  const auto first = [&](const sonic::MfccOptions& o) {
    return values(sonic::mfcc(wave, 8000, o, {.n_fft = 256}, {.n_mels = 40}).select(-1, 10));
  };
  std::cout << "decibels, orthonormal " << first({.n_mfcc = 3}) << "\n";
  std::cout << "natural logarithm     " << first({.n_mfcc = 3, .log_mels = true}) << "\n";
  std::cout << "not orthonormal       " << first({.n_mfcc = 3, .ortho = false}) << "\n";
}
```

Output

```text
decibels, orthonormal -259.5499 63.98503 2.0722508
natural logarithm     -67.21946 19.935694 1.0284606
not orthonormal       -3283.0752 572.2996 18.53469
```
<!-- /example -->

### Example 3

With their first and second differences.

<!-- example: NodeA/reference/features/mfcc_3.cpp -->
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
  // Coefficients and how they change, stacked for a model.
  const pluss::Series clips = tone(440.0, 16000).reshape({2, 8000});

  const pluss::Series c = sonic::mfcc(clips, 8000, {.n_mfcc = 13}, {.n_fft = 256}, {.n_mels = 40});
  const pluss::Series d = sonic::deltas(c);
  const pluss::Series all = c.unite({d, sonic::deltas(d)}, 1, true);

  std::cout << shape(c) << " -> " << shape(all) << "\n";
}
```

Output

```text
[2, 13, 63] -> [2, 39, 63]
```
<!-- /example -->

### Example 4

The errors.

<!-- example: NodeA/reference/features/mfcc_4.cpp -->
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
      sonic::mfcc(tone(440.0, 800), 8000, {.n_mfcc = n}, o, {.n_mels = 40});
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
sonic::mfcc: needs 0 < n_mfcc <= n_mels.
sonic::mfcc: needs 0 < n_mfcc <= n_mels.
sonic::mfcc: needs real energies or magnitudes; set a power.
```
<!-- /example -->

## See Also

- [`MfccOptions`](MfccOptions.md)
- [`lfcc`](lfcc.md)
- [`deltas`](deltas.md)
