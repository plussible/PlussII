<!-- pluss-hand-authored -->

# `pluss::ai::sonic::detect_pitch`

Estimates the pitch of a voice or tone over time.

## Signature

```cpp
pluss::Series pluss::ai::sonic::detect_pitch(
    const pluss::Series& waveform, std::int64_t sample_rate, const pluss::ai::sonic::PitchSearch& search = {});
```

## What It Does

For each short frame it looks for the delay at which the signal best matches itself, among the delays that correspond
to pitches in the search range, and smooths the result with a running median. It tries whole numbers of samples, so a
high pitch is read in coarse steps, and it can settle on twice the true period, which reports half the pitch. Set
`low_hz` near the lowest pitch you expect.

## Parameters

`const pluss::Series& waveform`
: A floating waveform, `[..., samples]`.

`std::int64_t sample_rate`
: The waveform's rate.

`const pluss::ai::sonic::PitchSearch& search`
: Frame length, smoothing and range. See [`PitchSearch`](PitchSearch.md).

## Returns

`[..., frames]` of frequencies in hertz.

## Errors

A `pluss::Error` for settings that are not positive or a range that is empty or too narrow at this rate, a signal shorter than the smoothing window, or a waveform that is not floating.

## Practical Examples

### Example 1

The pitch of a steady tone.

<!-- example: NodeA/reference/features/detect_pitch_1.cpp -->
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
  const pluss::Series wave = tone(200.0, 8000);

  const pluss::Series pitch = sonic::detect_pitch(wave, 8000);

  std::cout << shape(pitch) << "\n";
  std::cout << pitch.mean().item<float>() << " Hz\n";
}
```

Output

```text
[85]
200 Hz
```
<!-- /example -->

### Example 2

Narrowing the range when a pitch comes out halved.

<!-- example: NodeA/reference/features/detect_pitch_2.cpp -->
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
  // A period that is not near a whole number of samples can be read as twice as long, halving the pitch.
  // A lower limit close to the pitches you expect rules that out.
  const pluss::Series wave = tone(555.0, 8000);

  std::cout << "low_hz 85  " << sonic::detect_pitch(wave, 8000).mean().item<float>() << " Hz\n";
  std::cout << "low_hz 300 " << sonic::detect_pitch(wave, 8000, {.low_hz = 300}).mean().item<float>() << " Hz\n";
}
```

Output

```text
low_hz 85  275.862 Hz
low_hz 300 571.429 Hz
```
<!-- /example -->

### Example 3

A change of pitch over time.

<!-- example: NodeA/reference/features/detect_pitch_3.cpp -->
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

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// The shape as text, e.g. [2, 40, 51].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // A pitch that changes: 320 Hz, then 500 Hz. `low_hz` is set close below them.
  const pluss::Series wave = tone(320.0, 4000).unite({tone(500.0, 4000)}, 0, true);

  const pluss::Series pitch = sonic::detect_pitch(wave, 8000, {.frame_seconds = 0.02, .smoothing = 5, .low_hz = 280});

  std::cout << shape(pitch) << "\n";
  std::cout << values(pitch) << "\n";
}
```

Output

```text
[48]
320 320 320 320 320 320 320 320 320 320 320 320 320 320 320 320 320 320 320 320 320 320 320 320 320 500 500 500 500 500 500 500 500 500 500 500 500 500 500 500 500 500 500 500 500 500 500 500
```
<!-- /example -->

### Example 4

The errors.

<!-- example: NodeA/reference/features/detect_pitch_4.cpp -->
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
  const auto attempt = [](const sonic::PitchSearch& s) {
    try {
      sonic::detect_pitch(tone(200.0, 800), 8000, s);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt({.low_hz = 0});
  attempt({.low_hz = 400, .high_hz = 300});
  attempt({.high_hz = 100});
  attempt({.smoothing = 200});
}
```

Output

```text
sonic::detect_pitch: needs positive settings with low_hz < high_hz.
sonic::detect_pitch: needs positive settings with low_hz < high_hz.
sonic::detect_pitch: high_hz is too low for this sample rate and low_hz.
sonic::detect_pitch: too few frames for this `smoothing`; lower it.
```
<!-- /example -->

## See Also

- [`PitchSearch`](PitchSearch.md)
- [`pitch_shift`](../transforms/pitch_shift.md)
