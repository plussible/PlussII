<!-- pluss-hand-authored -->

# `pluss::ai::sonic::inverse_spectrogram`

Turns a complex spectrum back into sound.

## Signature

```cpp
pluss::Series pluss::ai::sonic::inverse_spectrogram(
    const pluss::Series& spectrum, const pluss::ai::sonic::SpectrogramOptions& options = {}, std::int64_t length = -1);
```

## What It Does

The inverse of [`spectrogram`](../features/spectrogram.md) with `power` set to none. Use it after changing a spectrum,
for instance to remove part of it. When only magnitudes or energies are left, use [`griffin_lim`](griffin_lim.md).
It is differentiable.

## Parameters

`const pluss::Series& spectrum`
: The complex spectrum, `[..., n_fft / 2 + 1, frames]`.

`const pluss::ai::sonic::SpectrogramOptions& options`
: The options the spectrum was made with.

`std::int64_t length`
: Samples to return, usually the length of the original. -1 returns what the frames cover.

## Returns

A waveform `[..., samples]`, Float32 for a Complex64 spectrum and Float64 for Complex128.

## Errors

A `pluss::Error` when the input is not complex with at least two dimensions, `length` is 0 or below -1, or the options are invalid.

## Practical Examples

### Example 1

There and back.

<!-- example: NodeA/reference/synthesis/inverse_spectrogram_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <optional>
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
  const pluss::Series wave = tone(440.0, 4000);
  const sonic::SpectrogramOptions frames{.n_fft = 256, .power = std::nullopt};

  const pluss::Series spectrum = sonic::spectrogram(wave, frames);
  const pluss::Series back = sonic::inverse_spectrogram(spectrum, frames, wave.size(-1));

  std::cout << shape(wave) << " -> " << shape(spectrum) << " -> " << shape(back) << "\n";
  std::cout << "largest difference below 0.00001: " << ((back - wave).abs().max().item<float>() < 1e-5f) << "\n";
}
```

Output

```text
[4000] -> [129, 32] -> [4000]
largest difference below 0.00001: 1
```
<!-- /example -->

### Example 2

The effect of `length`.

<!-- example: NodeA/reference/synthesis/inverse_spectrogram_2.cpp -->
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
  // Without a length the result covers what the frames do, which is a little short of the original.
  const pluss::Series wave = tone(440.0, 4000);
  const sonic::SpectrogramOptions frames{.n_fft = 256, .hop_length = 96, .power = std::nullopt};
  const pluss::Series spectrum = sonic::spectrogram(wave, frames);

  std::cout << "no length   " << sonic::inverse_spectrogram(spectrum, frames).size(-1) << "\n";
  std::cout << "length 4000 " << sonic::inverse_spectrogram(spectrum, frames, 4000).size(-1) << "\n";
}
```

Output

```text
no length   3936
length 4000 4000
```
<!-- /example -->

### Example 3

Removing frequencies in between.

<!-- example: NodeA/reference/synthesis/inverse_spectrogram_3.cpp -->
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
  // Change the spectrum on the way: keep only the rows below 1000 Hz of a two-tone mixture.
  const pluss::Series low = tone(440.0, 8000), mixture = low + tone(3000.0, 8000);
  const sonic::SpectrogramOptions frames{.n_fft = 512, .power = std::nullopt};

  const pluss::Series spectrum = sonic::spectrogram(mixture, frames);
  const pluss::Series kept = spectrum.masked_fill(
      pluss::series::arange(0, 257, pluss::Config{}.with_dtype(pluss::ScalarType::Int64)).ge(64).reshape({257, 1}), 0.0);
  const pluss::Series filtered = sonic::inverse_spectrogram(kept, frames, 8000);

  std::cout << "against the low tone " << sonic::snr(filtered, low).item<float>() << " dB\n";
}
```

Output

```text
against the low tone 41.3601 dB
```
<!-- /example -->

### Example 4

A padded, scaled spectrum of a batch.

<!-- example: NodeA/reference/synthesis/inverse_spectrogram_4.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <optional>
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
  // Padding and scaling are undone by passing the same options.
  const pluss::Series batch = tone(440.0, 8000).reshape({2, 4000});
  const sonic::SpectrogramOptions frames{.n_fft = 256, .pad = 100, .power = std::nullopt,
                                         .normalize = sonic::Normalize::Window};
  const pluss::Series back = sonic::inverse_spectrogram(sonic::spectrogram(batch, frames), frames, 4000);
  std::cout << shape(back) << " " << ((back - batch).abs().max().item<float>() < 1e-5f) << "\n";
}
```

Output

```text
[2, 4000] 1
```
<!-- /example -->

### Example 5

The errors.

<!-- example: NodeA/reference/synthesis/inverse_spectrogram_5.cpp -->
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
  const auto attempt = [](const pluss::Series& x, std::int64_t length) {
    try {
      sonic::inverse_spectrogram(x, {.n_fft = 256, .power = std::nullopt}, length);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(sonic::spectrogram(tone(440.0, 800), {.n_fft = 256}), -1);
  attempt(sonic::spectrogram(tone(440.0, 800), {.n_fft = 256, .power = std::nullopt}), 0);
}
```

Output

```text
sonic::inverse_spectrogram: expected the complex spectrum, [..., n_fft / 2 + 1, frames]; make it with spectrogram() and options.power set to none. Magnitudes alone go to griffin_lim().
sonic::inverse_spectrogram: length must be -1 or positive.
```
<!-- /example -->

## See Also

- [`spectrogram`](../features/spectrogram.md)
- [`griffin_lim`](griffin_lim.md)
