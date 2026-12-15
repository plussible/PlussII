# `pluss::ai::sonic::PitchOptions`

The step size and analysis frames of [`pitch_shift`](pitch_shift.md).

## Fields

### `bins_per_octave`

`std::int64_t`, default 12. How many steps make an octave. With 12 a step is a semitone; with 24, a quarter tone.

### `n_fft`

`std::int64_t`, default 512. The frame length used for the analysis. Longer frames separate close pitches better; shorter frames follow fast changes better.

### `win_length`

`std::int64_t`, default 0, meaning `n_fft`. The part of each frame the window covers.

### `hop_length`

`std::int64_t`, default 0, meaning a quarter of `n_fft`. Samples between frames.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeA/reference/transforms/PitchOptions_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::PitchOptions defaults;
  std::cout << defaults.bins_per_octave << " " << defaults.n_fft << " " << defaults.win_length << " "
            << defaults.hop_length << "\n";
}
```

Output

```text
12 512 0 0
```
<!-- /example -->

### Example 2

One step of a whole octave, and twelve semitones.

<!-- example: NodeA/reference/transforms/PitchOptions_2.cpp -->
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
  // bins_per_octave sets the size of one step: 12 gives semitones, 1 gives octaves.
  const pluss::Series wave = tone(440.0, 8000);
  std::cout << hertz_of(sonic::pitch_shift(wave, 8000, 1, {.bins_per_octave = 1})) << " Hz\n";
  std::cout << hertz_of(sonic::pitch_shift(wave, 8000, 12)) << " Hz\n";
}
```

Output

```text
881 Hz
881 Hz
```
<!-- /example -->

### Example 3

The same shift with three frame lengths.

<!-- example: NodeA/reference/transforms/PitchOptions_3.cpp -->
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
  // Frame sizes: longer frames resolve pitch more finely, shorter ones follow changes more closely.
  const pluss::Series wave = tone(440.0, 8000);
  for (const std::int64_t n_fft : {256, 512, 1024}) {
    const pluss::Series out = sonic::pitch_shift(wave, 8000, 7, {.n_fft = n_fft});
    std::cout << "n_fft " << n_fft << ": " << hertz_of(out) << " Hz\n";
  }
}
```

Output

```text
n_fft 256: 660 Hz
n_fft 512: 660 Hz
n_fft 1024: 660 Hz
```
<!-- /example -->

## See Also

- [`pitch_shift`](pitch_shift.md)
