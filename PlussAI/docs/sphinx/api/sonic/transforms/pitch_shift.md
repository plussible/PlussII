<!-- pluss-hand-authored -->

# `pluss::ai::sonic::pitch_shift`

Raises or lowers the pitch of a waveform without changing its duration.

## Signature

```cpp
pluss::Series pluss::ai::sonic::pitch_shift(
    const pluss::Series& waveform, std::int64_t sample_rate, std::int64_t steps,
    const pluss::ai::sonic::PitchOptions& options = {});
```

## What It Does

Moves every frequency by `steps` steps, semitones by default: it stretches the sound in time and then resamples it
back to the original number of samples. Use it to vary training material or to transpose a recording. The result has
exactly as many samples as the input.

## Parameters

`const pluss::Series& waveform`
: A floating waveform, `[..., samples]`.

`std::int64_t sample_rate`
: The waveform's rate.

`std::int64_t steps`
: How far to move. Positive is higher; with the default options, 12 is one octave.

`const pluss::ai::sonic::PitchOptions& options`
: The size of a step and the analysis frames. See [`PitchOptions`](PitchOptions.md).

## Returns

A waveform of the input's shape and type.

## Errors

A `pluss::Error` when `sample_rate` or `bins_per_octave` is not positive, or the waveform is not floating.

## Practical Examples

### Example 1

One tone moved down and up, measured from its spectrum.

<!-- example: NodeA/reference/transforms/pitch_shift_1.cpp -->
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

  for (const std::int64_t steps : {-12, -5, 0, 4, 12}) {
    const pluss::Series out = sonic::pitch_shift(wave, 8000, steps);
    std::cout << "steps " << steps << ": " << hertz_of(out) << " Hz, " << out.size(-1) << " samples\n";
  }
}
```

Output

```text
steps -12: 221 Hz, 8000 samples
steps -5: 330 Hz, 8000 samples
steps 0: 439 Hz, 8000 samples
steps 4: 555 Hz, 8000 samples
steps 12: 881 Hz, 8000 samples
```
<!-- /example -->

### Example 2

Smaller steps with more bins to the octave.

<!-- example: NodeA/reference/transforms/pitch_shift_2.cpp -->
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
  // Finer steps: with 24 bins to the octave, one step is a quarter tone.
  const pluss::Series wave = tone(440.0, 8000);

  const pluss::Series quarter = sonic::pitch_shift(wave, 8000, 1, {.bins_per_octave = 24});
  const pluss::Series semitone = sonic::pitch_shift(wave, 8000, 1);

  std::cout << "quarter tone up " << hertz_of(quarter) << " Hz\n";
  std::cout << "semitone up " << hertz_of(semitone) << " Hz\n";
}
```

Output

```text
quarter tone up 453 Hz
semitone up 467 Hz
```
<!-- /example -->

### Example 3

A batch, with chosen frame sizes.

<!-- example: NodeA/reference/transforms/pitch_shift_3.cpp -->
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
  // The analysis frames can be chosen; a batch keeps its shape.
  const pluss::Series clips = tone(440.0, 16000).reshape({2, 8000});

  const pluss::Series out = sonic::pitch_shift(clips, 8000, 12, {.n_fft = 256, .win_length = 200, .hop_length = 50});

  std::cout << "[" << out.size(0) << ", " << out.size(1) << "]\n";
  std::cout << hertz_of(out.select(0, 0)) << " Hz, " << hertz_of(out.select(0, 1)) << " Hz\n";
}
```

Output

```text
[2, 8000]
881 Hz, 881 Hz
```
<!-- /example -->

### Example 4

The errors.

<!-- example: NodeA/reference/transforms/pitch_shift_4.cpp -->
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
  const auto attempt = [](const pluss::Series& x, std::int64_t rate, sonic::PitchOptions options) {
    try {
      sonic::pitch_shift(x, rate, 2, options);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(wave, 0, {});
  attempt(wave, 8000, {.bins_per_octave = 0});
  attempt(wave.to(pluss::ScalarType::Int16), 8000, {});
}
```

Output

```text
sonic::pitch_shift: sample_rate and bins_per_octave must be positive.
sonic::pitch_shift: sample_rate and bins_per_octave must be positive.
sonic::pitch_shift: the waveform is int16; it must be floating. Load it normalised, or convert and scale it yourself.
```
<!-- /example -->

## See Also

- [`speed`](speed.md)
- [`time_stretch`](time_stretch.md)
- [`PitchOptions`](PitchOptions.md)
