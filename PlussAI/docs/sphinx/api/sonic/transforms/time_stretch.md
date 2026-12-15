<!-- pluss-hand-authored -->

# `pluss::ai::sonic::time_stretch`

Changes the duration of a sound without changing its pitch.

## Signature

```cpp
pluss::Series pluss::ai::sonic::time_stretch(
    const pluss::Series& spectrum, double rate, std::int64_t hop_length);
```

## What It Does

Works on a complex spectrum, not on the waveform: make it with [`spectrogram`](../features/spectrogram.md) with
`power` set to none, stretch it, and turn it back with [`inverse_spectrogram`](../synthesis/inverse_spectrogram.md).
It replays the frames `rate` times as fast while keeping each frequency's phase moving as it should (a phase vocoder).

The result has `ceil(frames / rate)` frames. The waveform you get back covers what those frames cover,
`(frames - 1) * hop_length` samples, which can differ from `samples / rate` by part of a frame; give
`inverse_spectrogram` a `length` when you need an exact count.

## Parameters

`const pluss::Series& spectrum`
: A Complex64 or Complex128 spectrum, `[..., frequencies, frames]`.

`double rate`
: How many times faster to replay. 2 halves the duration, 0.5 doubles it, 1 returns the spectrum as it is.

`std::int64_t hop_length`
: The hop the spectrum was made with.

## Returns

A spectrum of the same type with `ceil(frames / rate)` frames.

## Errors

A `pluss::Error` for a spectrum that is not complex, or a rate or hop that is not positive.

## Practical Examples

### Example 1

Twice as fast: half the frames, the same pitch.

<!-- example: NodeA/reference/transforms/time_stretch_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

// The strongest frequency of a sound at 8000 samples a second, in hertz.
long hertz_of(const pluss::Series& x) {
  const pluss::Series power = pluss::ai::sonic::spectrogram(x, {.n_fft = 4096}).mean(-1);
  return std::lround(power.argmax().item<std::int64_t>() * 8000.0 / 4096);
}

int main() {
  const pluss::Series wave = tone(440.0, 8000);
  sonic::SpectrogramOptions frames{.n_fft = 256, .hop_length = 64, .power = std::nullopt};

  const pluss::Series spectrum = sonic::spectrogram(wave, frames);
  const pluss::Series faster = sonic::time_stretch(spectrum, 2.0, frames.hop_length);
  const pluss::Series back = sonic::inverse_spectrogram(faster, frames);

  std::cout << "frames " << spectrum.size(-1) << " -> " << faster.size(-1) << "\n";
  std::cout << "samples " << wave.size(-1) << " -> " << back.size(-1) << "\n";
  std::cout << "hertz " << hertz_of(back) << "\n";
}
```

Output

```text
frames 126 -> 63
samples 8000 -> 3968
hertz 439
```
<!-- /example -->

### Example 2

Several rates from one spectrum.

<!-- example: NodeA/reference/transforms/time_stretch_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

// The strongest frequency of a sound at 8000 samples a second, in hertz.
long hertz_of(const pluss::Series& x) {
  const pluss::Series power = pluss::ai::sonic::spectrogram(x, {.n_fft = 4096}).mean(-1);
  return std::lround(power.argmax().item<std::int64_t>() * 8000.0 / 4096);
}

int main() {
  // Rates below 1 make the sound longer; the pitch stays.
  const pluss::Series wave = tone(440.0, 8000);
  sonic::SpectrogramOptions frames{.n_fft = 256, .hop_length = 64, .power = std::nullopt};
  const pluss::Series spectrum = sonic::spectrogram(wave, frames);

  for (const double rate : {0.5, 0.8, 1.0, 1.25}) {
    const pluss::Series out = sonic::time_stretch(spectrum, rate, frames.hop_length);
    const pluss::Series back = sonic::inverse_spectrogram(out, frames);
    std::cout << "rate " << rate << ": " << out.size(-1) << " frames, " << back.size(-1) << " samples, "
              << hertz_of(back) << " Hz\n";
  }
}
```

Output

```text
rate 0.5: 252 frames, 16064 samples, 439 Hz
rate 0.8: 158 frames, 10048 samples, 439 Hz
rate 1: 126 frames, 8000 samples, 439 Hz
rate 1.25: 101 frames, 6400 samples, 439 Hz
```
<!-- /example -->

### Example 3

The errors, including a waveform or a power spectrum passed by mistake.

<!-- example: NodeA/reference/transforms/time_stretch_3.cpp -->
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
  const pluss::Series wave = tone(440.0, 800);
  sonic::SpectrogramOptions frames{.n_fft = 256, .hop_length = 64, .power = std::nullopt};
  const pluss::Series spectrum = sonic::spectrogram(wave, frames);

  const auto attempt = [](const pluss::Series& x, double rate, std::int64_t hop) {
    try {
      sonic::time_stretch(x, rate, hop);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(wave, 2.0, 64);
  attempt(sonic::spectrogram(wave, {.n_fft = 256}), 2.0, 64);
  attempt(spectrum, 0.0, 64);
  attempt(spectrum, 2.0, 0);
}
```

Output

```text
sonic::time_stretch: expected the complex spectrum [..., frequencies, frames]; make it with spectrogram() and options.power set to none.
sonic::time_stretch: expected the complex spectrum [..., frequencies, frames]; make it with spectrogram() and options.power set to none.
sonic::time_stretch: rate and hop_length must be positive.
sonic::time_stretch: rate and hop_length must be positive.
```
<!-- /example -->

## See Also

- [`speed`](speed.md) -- duration and pitch together.
- [`pitch_shift`](pitch_shift.md)
