<!-- pluss-hand-authored -->

# `pluss::ai::sonic::spectrogram`

Measures how much of each frequency a waveform holds, frame by frame.

## Signature

```cpp
pluss::Series pluss::ai::sonic::spectrogram(
    const pluss::Series& waveform, const pluss::ai::sonic::SpectrogramOptions& options = {});
```

## What It Does

Cuts the waveform into overlapping frames, multiplies each by a window and takes its Fourier transform. The result has
one row for each of `n_fft / 2 + 1` frequencies, evenly spaced from 0 to half the sample rate, and one column for each
frame. It is the starting point of most features; call [`mel_spectrogram`](mel_spectrogram.md) or [`mfcc`](mfcc.md) when a
model wants those, and set `power` to none when you need to rebuild the sound afterwards. It is differentiable.

## Parameters

`const pluss::Series& waveform`
: A floating waveform, `[..., samples]`.

`const pluss::ai::sonic::SpectrogramOptions& options`
: Frame sizes, window, scaling and what to return. See [`SpectrogramOptions`](SpectrogramOptions.md).

## Returns

`[..., n_fft / 2 + 1, frames]`, in the waveform's type, or complex when `power` is none. With `center` on there are
`1 + samples / hop_length` frames.

## Errors

A `pluss::Error` when the window is longer than `n_fft`, `pad` is negative, or the waveform is not floating.

## Practical Examples

### Example 1

A 1000 Hz tone shows up in the row for 1000 Hz.

<!-- example: NodeA/reference/features/spectrogram_1.cpp -->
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
  const pluss::Series wave = tone(1000.0, 8000);

  const pluss::Series power = sonic::spectrogram(wave);

  std::cout << "shape " << shape(power) << "\n";
  const std::int64_t bin = power.mean(-1).argmax().item<std::int64_t>();
  std::cout << "strongest bin " << bin << " = " << bin * 8000.0 / 400 << " Hz\n";
}
```

Output

```text
shape [201, 41]
strongest bin 50 = 1000 Hz
```
<!-- /example -->

### Example 2

How the sizes follow from the options.

<!-- example: NodeA/reference/features/spectrogram_2.cpp -->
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
  // Frame length, window length, hop and padding set the size of the result.
  const pluss::Series wave = tone(1000.0, 8000);

  std::cout << shape(sonic::spectrogram(wave)) << "\n";
  std::cout << shape(sonic::spectrogram(wave, {.n_fft = 256})) << "\n";
  std::cout << shape(sonic::spectrogram(wave, {.n_fft = 512, .win_length = 200})) << "\n";
  std::cout << shape(sonic::spectrogram(wave, {.n_fft = 256, .hop_length = 64})) << "\n";
  std::cout << shape(sonic::spectrogram(wave, {.n_fft = 256, .pad = 400})) << "\n";
}
```

Output

```text
[201, 41]
[129, 63]
[257, 81]
[129, 126]
[129, 69]
```
<!-- /example -->

### Example 3

The three kinds of result.

<!-- example: NodeA/reference/features/spectrogram_3.cpp -->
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
  // Energies, magnitudes, or the complex values themselves.
  const pluss::Series wave = tone(1000.0, 8000);

  const pluss::Series energy = sonic::spectrogram(wave);
  const pluss::Series magnitude = sonic::spectrogram(wave, {.power = 1.0});
  const pluss::Series complex = sonic::spectrogram(wave, {.power = std::nullopt});

  std::cout << energy.dtype() << " largest " << energy.max().item<float>() << "\n";
  std::cout << magnitude.dtype() << " largest " << magnitude.max().item<float>() << "\n";
  std::cout << complex.dtype() << " largest " << complex.abs().max().item<float>() << "\n";
}
```

Output

```text
float32 largest 2500.01
float32 largest 50.0001
complex64 largest 50.0001
```
<!-- /example -->

### Example 4

The three ways of scaling.

<!-- example: NodeA/reference/features/spectrogram_4.cpp -->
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
  const pluss::Series wave = tone(1000.0, 8000);
  const auto largest = [&](sonic::Normalize normalize) {
    return sonic::spectrogram(wave, {.power = 1.0, .normalize = normalize}).max().item<float>();
  };

  std::cout << "none   " << largest(sonic::Normalize::None) << "\n";
  std::cout << "window " << largest(sonic::Normalize::Window) << "\n";
  std::cout << "frame  " << largest(sonic::Normalize::Frame) << "\n";
}
```

Output

```text
none   50.0001
window 4.08249
frame  2.5
```
<!-- /example -->

### Example 5

Centred and uncentred frames, and the two end modes.

<!-- example: NodeA/reference/features/spectrogram_5.cpp -->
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
  // Where frames sit, and how the two ends are filled.
  const pluss::Series wave = tone(1000.0, 8000);

  const pluss::Series centred = sonic::spectrogram(wave);
  const pluss::Series inside = sonic::spectrogram(wave, {.center = false});
  const pluss::Series zeros = sonic::spectrogram(wave, {.edges = sonic::EdgeMode::Zero});

  std::cout << "centred " << centred.size(-1) << " frames, inside only " << inside.size(-1) << "\n";
  std::cout << "first frame, reflected ends " << centred.select(-1, 0).max().item<float>() << "\n";
  std::cout << "first frame, zero ends      " << zeros.select(-1, 0).max().item<float>() << "\n";
}
```

Output

```text
centred 41 frames, inside only 39
first frame, reflected ends 1029.4
first frame, zero ends      625.015
```
<!-- /example -->

### Example 6

A batch, and the errors.

<!-- example: NodeA/reference/features/spectrogram_6.cpp -->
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
  const pluss::Series batch = tone(1000.0, 16000).reshape({2, 1, 8000});
  std::cout << shape(sonic::spectrogram(batch)) << "\n";

  const auto attempt = [](const pluss::Series& x, const sonic::SpectrogramOptions& o) {
    try {
      sonic::spectrogram(x, o);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(batch, {.n_fft = 256, .win_length = 400});
  attempt(batch, {.pad = -1});
  attempt(batch.to(pluss::ScalarType::Int16), {});
}
```

Output

```text
[2, 1, 201, 41]
sonic::spectrogram: needs 0 < win_length <= n_fft, hop_length > 0 and pad >= 0.
sonic::spectrogram: needs 0 < win_length <= n_fft, hop_length > 0 and pad >= 0.
sonic::spectrogram: the waveform is int16; it must be floating. Load it normalised, or convert and scale it yourself.
```
<!-- /example -->

## See Also

- [`SpectrogramOptions`](SpectrogramOptions.md)
- [`to_db`](to_db.md)
- [`inverse_spectrogram`](../synthesis/inverse_spectrogram.md)
