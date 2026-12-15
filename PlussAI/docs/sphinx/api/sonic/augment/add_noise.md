<!-- pluss-hand-authored -->

# `pluss::ai::sonic::add_noise`

Adds noise at a chosen signal-to-noise ratio.

## Signature

```cpp
pluss::Series pluss::ai::sonic::add_noise(
    const pluss::Series& waveform, const pluss::Series& noise, double snr_db);
pluss::Series pluss::ai::sonic::add_noise(
    const pluss::Series& waveform, const pluss::Series& noise, const pluss::Series& snr_db);
```

## What It Does

Scales the noise so that the signal's energy stands `snr_db` decibels above it, and adds the two. Use it to train on,
or test against, conditions worse than your recordings. It is differentiable.

## Parameters

`const pluss::Series& waveform`
: A floating waveform, `[..., samples]`.

`const pluss::Series& noise`
: The noise, of the waveform's shape. Cut or repeat it first.

`double snr_db` or `const pluss::Series& snr_db`
: The ratio in decibels: large is nearly clean, 0 is equal energies, negative is more noise than signal. A Series gives
  one value per leading dimension.

## Returns

`waveform + scaled noise`, in the waveform's type.

## Errors

A `pluss::Error` when the shapes differ, the inputs are on different devices, `snr_db` has the wrong number of dimensions, or the waveform is not floating.

## Practical Examples

### Example 1

Asking for a ratio and measuring it.

<!-- example: NodeA/reference/augment/add_noise_1.cpp -->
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

// Faint noise, the same on every run.
pluss::Series quiet(std::int64_t samples) {
  return pluss::series::randn({samples}, pluss::ScalarType::Float32, 3) * 0.001;
}

int main() {
  const pluss::Series clean = tone(440.0, 8000), noise = quiet(8000);

  for (const double snr_db : {20.0, 0.0}) {
    const pluss::Series noisy = sonic::add_noise(clean, noise, snr_db);
    std::cout << "asked " << snr_db << " dB, got " << sonic::snr(noisy, clean).item<float>() << " dB\n";
  }
}
```

Output

```text
asked 20 dB, got 20 dB
asked 0 dB, got 1.13898e-05 dB
```
<!-- /example -->

### Example 2

A ratio per row.

<!-- example: NodeA/reference/augment/add_noise_2.cpp -->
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

// Faint noise, the same on every run.
pluss::Series quiet(std::int64_t samples) {
  return pluss::series::randn({samples}, pluss::ScalarType::Float32, 3) * 0.001;
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // One ratio for each row of a batch.
  const pluss::Series clean = tone(440.0, 8000).reshape({2, 4000});
  const pluss::Series noise = quiet(8000).reshape({2, 4000});

  const pluss::Series noisy = sonic::add_noise(clean, noise, pluss::make_series({30.0f, 5.0f}));

  std::cout << values(sonic::snr(noisy, clean)) << "\n";
}
```

Output

```text
30.000002 4.9999995
```
<!-- /example -->

### Example 3

Noise shorter than the signal.

<!-- example: NodeA/reference/augment/add_noise_3.cpp -->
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

// Faint noise, the same on every run.
pluss::Series quiet(std::int64_t samples) {
  return pluss::series::randn({samples}, pluss::ScalarType::Float32, 3) * 0.001;
}

int main() {
  // A shorter noise is repeated to the waveform's length first.
  const pluss::Series clean = tone(440.0, 8000);
  const pluss::Series short_noise = quiet(3000);
  const pluss::Series noise = short_noise.unite({short_noise, short_noise}, 0, true).slice(0, 0, 8000);
  std::cout << sonic::snr(sonic::add_noise(clean, noise, 10.0), clean).item<float>() << " dB\n";
}
```

Output

```text
9.99999 dB
```
<!-- /example -->

### Example 4

The errors.

<!-- example: NodeA/reference/augment/add_noise_4.cpp -->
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

// Faint noise, the same on every run.
pluss::Series quiet(std::int64_t samples) {
  return pluss::series::randn({samples}, pluss::ScalarType::Float32, 3) * 0.001;
}

int main() {
  const auto attempt = [](const pluss::Series& noise, const pluss::Series& ratio) {
    try {
      sonic::add_noise(tone(440.0, 800), noise, ratio);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(quiet(400), pluss::make_series({1.0f}));
  attempt(quiet(800), pluss::make_series({1.0f, 2.0f}));
}
```

Output

```text
sonic::add_noise: the noise must have the waveform's shape [..., samples]; cut or repeat it first.
sonic::add_noise: snr_db is one number or shaped like the waveform's leading dimensions.
```
<!-- /example -->

## See Also

- [`snr`](../metrics/snr.md)
- [`fft_convolve`](fft_convolve.md)
