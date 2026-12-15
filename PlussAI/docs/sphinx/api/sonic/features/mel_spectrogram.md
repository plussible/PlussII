<!-- pluss-hand-authored -->

# `pluss::ai::sonic::mel_spectrogram`

A spectrogram gathered into mel bands.

## Signature

```cpp
pluss::Series pluss::ai::sonic::mel_spectrogram(
    const pluss::Series& waveform, std::int64_t sample_rate,
    const pluss::ai::sonic::SpectrogramOptions& spectrum = {}, const pluss::ai::sonic::MelOptions& mel = {});
```

## What It Does

Computes [`spectrogram`](spectrogram.md) and multiplies it by [`mel_filters`](mel_filters.md). It is the most common
input of speech and sound models: far fewer rows than a spectrogram, arranged as pitch is heard. Follow it with
[`to_db`](to_db.md) for a logarithmic scale. It is differentiable.

## Parameters

`const pluss::Series& waveform`
: A floating waveform, `[..., samples]`.

`std::int64_t sample_rate`
: The waveform's rate.

`const pluss::ai::sonic::SpectrogramOptions& spectrum`
: The frames. `power` must be set: the bands add up energies or magnitudes.

`const pluss::ai::sonic::MelOptions& mel`
: The bands.

## Returns

`[..., n_mels, frames]` in the waveform's type.

## Errors

A `pluss::Error` when `power` is none, the waveform is not floating, or the options of the two steps are invalid.

## Practical Examples

### Example 1

Forty bands of a tone.

<!-- example: NodeA/reference/features/mel_spectrogram_1.cpp -->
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

  const pluss::Series mel = sonic::mel_spectrogram(wave, 8000, {}, {.n_mels = 40});

  std::cout << shape(mel) << "\n";
  std::cout << "strongest band " << mel.mean(-1).argmax().item<std::int64_t>() << "\n";
}
```

Output

```text
[40, 41]
strongest band 18
```
<!-- /example -->

### Example 2

Which band different tones fall in.

<!-- example: NodeA/reference/features/mel_spectrogram_2.cpp -->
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
  // Higher tones land in higher bands.
  for (const double hertz : {200.0, 800.0, 3200.0}) {
    const pluss::Series mel = sonic::mel_spectrogram(tone(hertz, 8000), 8000, {}, {.n_mels = 20});
    std::cout << hertz << " Hz -> band " << mel.mean(-1).argmax().item<std::int64_t>() << "\n";
  }
}
```

Output

```text
200 Hz -> band 2
800 Hz -> band 7
3200 Hz -> band 18
```
<!-- /example -->

### Example 3

A batch in decibels.

<!-- example: NodeA/reference/features/mel_spectrogram_3.cpp -->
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
  // The usual input of a model: short frames, in decibels.
  const pluss::Series clips = tone(440.0, 16000).reshape({2, 1, 8000});

  const pluss::Series mel = sonic::mel_spectrogram(clips, 8000, {.n_fft = 256, .hop_length = 80}, {.n_mels = 32});
  const pluss::Series db = sonic::to_db(mel, 2.0, 1.0, 1e-10, 80.0);

  std::cout << shape(db) << "\n";
  std::cout << "range " << db.min().item<float>() << " to " << db.max().item<float>() << " dB\n";
}
```

Output

```text
[2, 1, 32, 101]
range -50.8324 to 29.1676 dB
```
<!-- /example -->

### Example 4

The errors.

<!-- example: NodeA/reference/features/mel_spectrogram_4.cpp -->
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
  const auto attempt = [](const pluss::Series& x, const sonic::SpectrogramOptions& o) {
    try {
      sonic::mel_spectrogram(x, 8000, o);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(tone(440.0, 800), {.power = std::nullopt});
  attempt(tone(440.0, 800).to(pluss::ScalarType::Int16), {});
}
```

Output

```text
sonic::mel_spectrogram: needs real energies or magnitudes; set a power.
sonic::mel_spectrogram: the waveform is int16; it must be floating. Load it normalised, or convert and scale it yourself.
```
<!-- /example -->

## See Also

- [`mel_filters`](mel_filters.md)
- [`mfcc`](mfcc.md)
- [`inverse_mel`](../synthesis/inverse_mel.md)
