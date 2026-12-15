<!-- pluss-hand-authored -->

# `pluss::ai::sonic::griffin_lim`

Builds a waveform from a spectrogram that has no phases.

## Signature

```cpp
pluss::Series pluss::ai::sonic::griffin_lim(
    const pluss::Series& spectrogram, const pluss::ai::sonic::SpectrogramOptions& options = {},
    const pluss::ai::sonic::GriffinLimOptions& search = {});
```

## What It Does

A spectrogram of energies or magnitudes says how much of each frequency is present, not where in its cycle. This call
searches for phases that are consistent from frame to frame: it starts from a guess, goes to the waveform and back
repeatedly, and keeps the given magnitudes each time. The result sounds like the original but is not sample for sample
the same. Use it to listen to what a model produces as spectrograms.

## Parameters

`const pluss::Series& spectrogram`
: Energies or magnitudes, `[..., n_fft / 2 + 1, frames]`.

`const pluss::ai::sonic::SpectrogramOptions& options`
: The options the spectrogram was made with. `power` says what the values are. It must have been made without padding or
  normalisation, with centred frames.

`const pluss::ai::sonic::GriffinLimOptions& search`
: Rounds, momentum, start and length. See [`GriffinLimOptions`](GriffinLimOptions.md).

## Returns

A waveform `[..., samples]`.

## Errors

A `pluss::Error` when `power` is none, the spectrogram was padded, normalised or not centred, `momentum` is outside `[0, 1)`, `iterations` is negative, or the input is not floating with at least two dimensions.

## Practical Examples

### Example 1

Rebuilding a two-tone signal from its magnitudes.

<!-- example: NodeA/reference/synthesis/griffin_lim_1.cpp -->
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
  // How far the spectrogram of the rebuilt sound is from the one given, as a share of it.
  const auto distance = [](const pluss::Series& rebuilt, const pluss::Series& target) {
    const pluss::Series again = sonic::spectrogram(rebuilt, {.n_fft = 256, .power = 1.0});
    return ((again - target).abs().sum() / target.sum()).item<float>();
  };
  const pluss::Series wave = tone(440.0, 4000) + tone(1230.0, 4000);
  const pluss::Series magnitude = sonic::spectrogram(wave, {.n_fft = 256, .power = 1.0});

  const pluss::Series rebuilt = sonic::griffin_lim(magnitude, {.n_fft = 256, .power = 1.0}, {.seed = 7, .length = 4000});

  std::cout << shape(magnitude) << " -> " << shape(rebuilt) << "\n";
  std::cout << "distance " << distance(rebuilt, magnitude) << "\n";
}
```

Output

```text
[129, 32] -> [4000]
distance 0.120978
```
<!-- /example -->

### Example 2

From energies, and from mel bands.

<!-- example: NodeA/reference/synthesis/griffin_lim_2.cpp -->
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
  // Energies work too: `power` tells the call what it was given.
  const pluss::Series wave = tone(440.0, 4000);
  const pluss::Series energy = sonic::spectrogram(wave, {.n_fft = 256});
  const pluss::Series rebuilt = sonic::griffin_lim(energy, {.n_fft = 256}, {.seed = 7});
  std::cout << shape(rebuilt) << " height " << rebuilt.abs().max().item<float>() << "\n";

  // A batch is handled row by row, and inverse_mel gives an input from mel bands.
  const pluss::Series clips = tone(440.0, 8000).reshape({2, 4000});
  const pluss::Series mel = sonic::mel_spectrogram(clips, 8000, {.n_fft = 256}, {.n_mels = 40});
  const pluss::Series linear = sonic::inverse_mel(mel, 129, 8000, {.n_mels = 40});
  std::cout << shape(sonic::griffin_lim(linear, {.n_fft = 256}, {.seed = 7})) << "\n";
}
```

Output

```text
[3968] height 0.755653
[2, 3968]
```
<!-- /example -->

### Example 3

The errors.

<!-- example: NodeA/reference/synthesis/griffin_lim_3.cpp -->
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
  const auto attempt = [](const pluss::Series& s, const sonic::SpectrogramOptions& o, const sonic::GriffinLimOptions& g) {
    try {
      sonic::griffin_lim(s, o, g);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(sonic::spectrogram(tone(440.0, 800), {.n_fft = 256}), {.n_fft = 256, .power = std::nullopt}, {});
  attempt(sonic::spectrogram(tone(440.0, 800), {.n_fft = 256}), {.n_fft = 256, .center = false}, {});
  attempt(sonic::spectrogram(tone(440.0, 800), {.n_fft = 256}), {.n_fft = 256}, {.momentum = 1.0});
  attempt(tone(440.0, 800), {.n_fft = 256}, {});
}
```

Output

```text
sonic::griffin_lim: options.power must say what the values are (2 for energy, 1 for magnitude); a complex spectrum goes to inverse_spectrogram().
sonic::griffin_lim: the spectrogram must be made without padding or normalisation, with centred frames.
sonic::griffin_lim: needs momentum in [0, 1) and iterations >= 0.
sonic::griffin_lim: expected [..., n_fft / 2 + 1, frames].
```
<!-- /example -->

## See Also

- [`GriffinLimOptions`](GriffinLimOptions.md)
- [`inverse_mel`](inverse_mel.md)
- [`inverse_spectrogram`](inverse_spectrogram.md)
