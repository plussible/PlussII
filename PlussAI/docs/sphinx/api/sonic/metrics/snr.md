<!-- pluss-hand-authored -->

# `pluss::ai::sonic::snr`

Signal-to-noise ratio of an estimate against the truth.

## Signature

```cpp
pluss::Series pluss::ai::sonic::snr(const pluss::Series& estimate, const pluss::Series& truth);
```

## What It Does

`10 log10` of the truth's energy over the energy of the difference. It counts a change of level as error; use [`si_sdr`](si_sdr.md) when level should not matter. Larger is better. It is differentiable, so its negative can serve as a training loss.

## Parameters

`const pluss::Series& estimate`
: What you produced, `[..., samples]`, floating.

`const pluss::Series& truth`
: What it should be, of the same shape, type and device.

## Returns

Decibels, one value per leading dimension, `[...]`.

## Errors

A `pluss::Error` when the two differ in shape, type or device, or are not floating.

## Practical Examples

### Example 1

A noisy estimate.

<!-- example: NodeA/reference/metrics/snr_1.cpp -->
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
  const pluss::Series truth = tone(440.0, 8000);
  const pluss::Series estimate = truth + quiet(8000) * 10.0f;

  std::cout << sonic::snr(estimate, truth).item<float>() << " dB\n";
}
```

Output

```text
30.984 dB
```
<!-- /example -->

### Example 2

What level, noise and a wrong signal do to the value.

<!-- example: NodeA/reference/metrics/snr_2.cpp -->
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
  // A right shape at the wrong level, a little noise, and a different signal.
  const pluss::Series truth = tone(440.0, 8000);
  std::cout << "half as loud " << sonic::snr(truth * 0.5f, truth).item<float>() << " dB\n";
  std::cout << "little noise " << sonic::snr(truth + quiet(8000), truth).item<float>() << " dB\n";
  std::cout << "other tone   " << sonic::snr(tone(880.0, 8000), truth).item<float>() << " dB\n";
}
```

Output

```text
half as loud 6.0206 dB
little noise 50.984 dB
other tone   -3.01027 dB
```
<!-- /example -->

### Example 3

A batch.

<!-- example: NodeA/reference/metrics/snr_3.cpp -->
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
  // One value for each row of a batch.
  const pluss::Series truth = tone(440.0, 8000).reshape({2, 4000});
  const pluss::Series noise = quiet(8000).reshape({2, 4000}) * pluss::make_series({1.0f, 50.0f}).reshape({2, 1});
  std::cout << values(sonic::snr(truth + noise, truth)) << "\n";
}
```

Output

```text
51.038895 16.950352
```
<!-- /example -->

### Example 4

The errors.

<!-- example: NodeA/reference/metrics/snr_4.cpp -->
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
  const auto attempt = [](const pluss::Series& estimate) {
    try {
      sonic::snr(estimate, tone(440.0, 800));
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(tone(440.0, 400));
  attempt(tone(440.0, 800).to(pluss::ScalarType::Float64));
  attempt(pluss::series::ones({800}, pluss::Config{}.with_dtype(pluss::ScalarType::Int32)));
}
```

Output

```text
sonic::snr: estimate and truth must match in shape, type and platform.
sonic::snr: estimate and truth must match in shape, type and platform.
sonic::snr: the waveform is int32; it must be floating. Load it normalised, or convert and scale it yourself.
```
<!-- /example -->

## See Also

- [`si_sdr`](si_sdr.md)
- [`add_noise`](../augment/add_noise.md)
