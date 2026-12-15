<!-- pluss-hand-authored -->

# `pluss::ai::sonic::inverse_mel`

Estimates a linear-frequency spectrum from mel bands.

## Signature

```cpp
pluss::Series pluss::ai::sonic::inverse_mel(
    const pluss::Series& mel_spectrogram, std::int64_t n_freqs, std::int64_t sample_rate,
    const pluss::ai::sonic::MelOptions& options = {});
```

## What It Does

Mel bands keep less detail than the spectrum they came from, so there is no exact way back. This call takes the
smallest spectrum, by least squares, that gives the bands, and sets negative values to 0. Follow it with
[`griffin_lim`](griffin_lim.md) to hear the result. Pass the same `options` that made the bands.

## Parameters

`const pluss::Series& mel_spectrogram`
: `[..., n_mels, frames]`, not in decibels.

`std::int64_t n_freqs`
: The rows wanted, `n_fft / 2 + 1`.

`std::int64_t sample_rate`
: The waveform's rate.

`const pluss::ai::sonic::MelOptions& options`
: The bands the input was made with.

## Returns

`[..., n_freqs, frames]`.

## Errors

A `pluss::Error` when the row count is not `options.n_mels`, `n_freqs` is below 2, or the input is not floating.

## Practical Examples

### Example 1

The strongest row is where the tone was.

<!-- example: NodeA/reference/synthesis/inverse_mel_1.cpp -->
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
  const pluss::Series wave = tone(1000.0, 4000);
  const pluss::Series mel = sonic::mel_spectrogram(wave, 8000, {.n_fft = 256}, {.n_mels = 40});

  const pluss::Series linear = sonic::inverse_mel(mel, 129, 8000, {.n_mels = 40});

  std::cout << shape(mel) << " -> " << shape(linear) << "\n";
  std::cout << "strongest row " << linear.mean(-1).argmax().item<std::int64_t>() << " (1000 Hz is row 32)\n";
  std::cout << "nothing negative: " << (linear.min().item<float>() >= 0.0f) << "\n";
}
```

Output

```text
[40, 32] -> [129, 32]
strongest row 32 (1000 Hz is row 32)
nothing negative: 1
```
<!-- /example -->

### Example 2

How closely the estimate reproduces the bands.

<!-- example: NodeA/reference/synthesis/inverse_mel_2.cpp -->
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
  // The bands of the estimate, against the bands given.
  const pluss::Series mel = sonic::mel_spectrogram(tone(700.0, 4000), 8000, {.n_fft = 256}, {.n_mels = 40});
  const pluss::Series linear = sonic::inverse_mel(mel, 129, 8000, {.n_mels = 40});
  const pluss::Series bank = sonic::mel_filters(129, 8000, {.n_mels = 40});
  const pluss::Series again = bank.transpose(0, 1).matmul(linear);

  std::cout << "share of difference " << ((again - mel).abs().sum() / mel.sum()).item<float>() << "\n";
}
```

Output

```text
share of difference 0.149025
```
<!-- /example -->

### Example 3

The errors.

<!-- example: NodeA/reference/synthesis/inverse_mel_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](std::int64_t n_mels, std::int64_t n_freqs) {
    try {
      sonic::inverse_mel(pluss::series::ones({40, 5}), n_freqs, 8000, {.n_mels = n_mels});
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(80, 129);
  attempt(40, 1);
}
```

Output

```text
sonic::inverse_mel: expected [..., n_mels, frames] with n_mels = 80.
sonic::mel_filters: n_freqs, sample_rate and n_mels must be positive.
```
<!-- /example -->

## See Also

- [`mel_spectrogram`](../features/mel_spectrogram.md)
- [`griffin_lim`](griffin_lim.md)
