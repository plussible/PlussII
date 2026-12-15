<!-- pluss-hand-authored -->

# `pluss::ai::sonic::trim_silence`

Cuts off what comes before speech starts.

## Signature

```cpp
pluss::Series pluss::ai::sonic::trim_silence(
    const pluss::Series& waveform, std::int64_t sample_rate, const pluss::ai::sonic::VoiceOptions& options = {});
```

## What It Does

Learns the noise from the opening of the recording, then looks for the first stretch that stands above it and has the
periodicity of a voice. Everything before that stretch is removed. It works on the front only. The frames are examined in
order, and the point to cut is decided on the CPU.

## Parameters

`const pluss::Series& waveform`
: `[samples]` or `[channels, samples]`, floating. Any channel can start the speech.

`std::int64_t sample_rate`
: The waveform's rate.

`const pluss::ai::sonic::VoiceOptions& options`
: Thresholds and timings. See [`VoiceOptions`](VoiceOptions.md).

## Returns

The waveform from where speech begins, of the same type and device. It has no samples when no speech is found.

## Errors

A `pluss::Error` for more than two dimensions, a time or rate that is not positive, frequency limits that leave nothing to measure, or a waveform that is not floating.

## Practical Examples

### Example 1

Noise before a voice-like sound is removed.

<!-- example: NodeA/reference/features/trim_silence_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// Half a second of something voice-like at 8000 samples a second: a 200 Hz tone with its overtones.
pluss::Series voice() {
  const auto at = pluss::series::arange(0, 4000, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  pluss::Series sum = (at * 0.0f);
  for (int k = 1; k <= 6; ++k) sum = sum + (at * (2.0 * std::numbers::pi * 200.0 * k / 8000.0)).sin() * (0.3 / k);
  return sum;
}

// Faint noise, the same on every run.
pluss::Series quiet(std::int64_t samples) {
  return pluss::series::randn({samples}, pluss::ScalarType::Float32, 3) * 0.001;
}

int main() {
  // One second of faint noise, then something voice-like.
  const pluss::Series wave = quiet(8000).unite({voice()}, 0, true);

  const pluss::Series speech = sonic::trim_silence(wave, 8000);

  std::cout << wave.size(-1) << " samples -> " << speech.size(-1) << "\n";
}
```

Output

```text
12000 samples -> 4800
```
<!-- /example -->

### Example 2

Keeping a lead, a stricter threshold, and noise alone.

<!-- example: NodeA/reference/features/trim_silence_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// Half a second of something voice-like at 8000 samples a second: a 200 Hz tone with its overtones.
pluss::Series voice() {
  const auto at = pluss::series::arange(0, 4000, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  pluss::Series sum = (at * 0.0f);
  for (int k = 1; k <= 6; ++k) sum = sum + (at * (2.0 * std::numbers::pi * 200.0 * k / 8000.0)).sin() * (0.3 / k);
  return sum;
}

// Faint noise, the same on every run.
pluss::Series quiet(std::int64_t samples) {
  return pluss::series::randn({samples}, pluss::ScalarType::Float32, 3) * 0.001;
}

int main() {
  const pluss::Series wave = quiet(8000).unite({voice()}, 0, true);

  std::cout << "default        " << sonic::trim_silence(wave, 8000).size(-1) << "\n";
  std::cout << "0.2 s of lead  " << sonic::trim_silence(wave, 8000, {.lead_time = 0.2}).size(-1) << "\n";
  std::cout << "very demanding " << sonic::trim_silence(wave, 8000, {.trigger_level = 100.0}).size(-1) << "\n";
  std::cout << "noise only     " << sonic::trim_silence(quiet(8000), 8000).size(-1) << "\n";
}
```

Output

```text
default        4800
0.2 s of lead  6400
very demanding 0
noise only     0
```
<!-- /example -->

### Example 3

Trimming both ends.

<!-- example: NodeA/reference/features/trim_silence_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// Half a second of something voice-like at 8000 samples a second: a 200 Hz tone with its overtones.
pluss::Series voice() {
  const auto at = pluss::series::arange(0, 4000, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  pluss::Series sum = (at * 0.0f);
  for (int k = 1; k <= 6; ++k) sum = sum + (at * (2.0 * std::numbers::pi * 200.0 * k / 8000.0)).sin() * (0.3 / k);
  return sum;
}

// Faint noise, the same on every run.
pluss::Series quiet(std::int64_t samples) {
  return pluss::series::randn({samples}, pluss::ScalarType::Float32, 3) * 0.001;
}

int main() {
  // Only the front is trimmed. For both ends, trim, reverse, trim and reverse back.
  const pluss::Series wave = quiet(8000).unite({voice(), quiet(8000)}, 0, true);

  const pluss::Series front = sonic::trim_silence(wave, 8000);
  const pluss::Series both = sonic::trim_silence(front.flip({0}), 8000).flip({0});

  std::cout << wave.size(-1) << " -> " << front.size(-1) << " -> " << both.size(-1) << "\n";
}
```

Output

```text
20000 -> 12800 -> 5600
```
<!-- /example -->

### Example 4

The errors.

<!-- example: NodeA/reference/features/trim_silence_4.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// Half a second of something voice-like at 8000 samples a second: a 200 Hz tone with its overtones.
pluss::Series voice() {
  const auto at = pluss::series::arange(0, 4000, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  pluss::Series sum = (at * 0.0f);
  for (int k = 1; k <= 6; ++k) sum = sum + (at * (2.0 * std::numbers::pi * 200.0 * k / 8000.0)).sin() * (0.3 / k);
  return sum;
}

int main() {
  const auto attempt = [](const pluss::Series& x, const sonic::VoiceOptions& o) {
    try {
      sonic::trim_silence(x, 8000, o);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(voice(), {.measure_rate = 0.0});
  attempt(voice(), {.highpass_hz = 5000.0, .lowpass_hz = 100.0});
  attempt(voice().reshape({1, 1, 4000}), {});
}
```

Output

```text
sonic::trim_silence: needs positive times and rates, with each low frequency below its high one.
sonic::trim_silence: needs positive times and rates, with each low frequency below its high one.
sonic::trim_silence: expected [samples] or [channels, samples].
```
<!-- /example -->

## See Also

- [`VoiceOptions`](VoiceOptions.md)
