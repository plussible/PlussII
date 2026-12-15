<!-- pluss-hand-authored -->

# `pluss::ai::sonic::speed`

Plays a waveform faster or slower, which moves its pitch with it.

## Signature

```cpp
pluss::Series pluss::ai::sonic::speed(
    const pluss::Series& waveform, std::int64_t sample_rate, double factor);
```

## What It Does

Returns the waveform as it sounds at `factor` times the speed, still at `sample_rate`: a factor of 2 halves the
number of samples and raises every pitch by an octave. It is a common way to make more training material from the same
recordings. To change duration and keep the pitch, use [`time_stretch`](time_stretch.md); to change pitch and keep the
duration, use [`pitch_shift`](pitch_shift.md).

## Parameters

`const pluss::Series& waveform`
: A floating waveform, `[..., samples]`.

`std::int64_t sample_rate`
: The waveform's rate.

`double factor`
: How many times faster to play. Below 1 is slower. `factor * sample_rate` is cut to a whole number of samples a second.

## Returns

A waveform of about `samples / factor` samples, with the same leading dimensions.

## Errors

A `pluss::Error` when `sample_rate` is not positive or `factor * sample_rate` is below 1.

## Practical Examples

### Example 1

One tone at three speeds: the length and the pitch move together.

<!-- example: NodeA/reference/transforms/speed_1.cpp -->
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

  for (const double factor : {0.5, 1.0, 2.0}) {
    const pluss::Series out = sonic::speed(wave, 8000, factor);
    std::cout << "factor " << factor << ": " << out.size(-1) << " samples, " << hertz_of(out) << " Hz\n";
  }
}
```

Output

```text
factor 0.5: 16000 samples, 221 Hz
factor 1: 8000 samples, 439 Hz
factor 2: 4000 samples, 881 Hz
```
<!-- /example -->

### Example 2

A batch of clips at slightly different speeds.

<!-- example: NodeA/reference/transforms/speed_2.cpp -->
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
  // Three copies of each training clip, slightly slower, unchanged and slightly faster.
  const pluss::Series clips = tone(440.0, 16000).reshape({2, 8000});

  for (const double factor : {0.9, 1.0, 1.1}) {
    const pluss::Series out = sonic::speed(clips, 8000, factor);
    std::cout << factor << " -> [" << out.size(0) << ", " << out.size(1) << "]\n";
  }
}
```

Output

```text
0.9 -> [2, 8889]
1 -> [2, 8000]
1.1 -> [2, 7273]
```
<!-- /example -->

### Example 3

Factors that are not positive.

<!-- example: NodeA/reference/transforms/speed_3.cpp -->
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
  for (const double factor : {0.0, -1.0}) {
    try {
      sonic::speed(wave, 8000, factor);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  }
}
```

Output

```text
sonic::speed: sample_rate and factor must be positive.
sonic::speed: sample_rate and factor must be positive.
```
<!-- /example -->

## See Also

- [`time_stretch`](time_stretch.md)
- [`pitch_shift`](pitch_shift.md)
- [`resample`](resample.md)
