# `pluss::ai::sonic::VoiceOptions`

The settings of [`trim_silence`](trim_silence.md). Times are in seconds and frequencies in hertz.

## Fields

### `trigger_level`

`double`, default 7. How far above the noise a sound must measure to count as speech. Raise it if noise is taken for speech.

### `trigger_time`

`double`, default 0.25. The smoothing of that measure over time.

### `search_time`

`double`, default 1. How far back to look for a quieter beginning.

### `allowed_gap`

`double`, default 0.25. Silences this short do not end that search.

### `lead_time`

`double`, default 0. Extra audio kept before the speech.

### `boot_time`

`double`, default 0.35. The opening stretch used to learn the noise.

### `noise_up_time`

`double`, default 0.1. How slowly the noise estimate rises.

### `noise_down_time`

`double`, default 0.01. How quickly it falls.

### `noise_reduction`

`double`, default 1.35. How much of the noise estimate is subtracted.

### `measure_rate`

`double`, default 20. Measurements per second.

### `smooth_time`

`double`, default 0.4. Smoothing of each frame's spectrum.

### `highpass_hz`

`double`, default 50. The bottom of the band looked at.

### `lowpass_hz`

`double`, default 6000. The top of that band.

### `low_pitch_hz`

`double`, default 150. The lowest voice pitch that counts.

### `high_pitch_hz`

`double`, default 2000. The highest.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeA/reference/features/VoiceOptions_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::VoiceOptions o;
  std::cout << "trigger " << o.trigger_level << " after " << o.trigger_time << " s, search back " << o.search_time << " s\n";
  std::cout << "gap " << o.allowed_gap << ", lead " << o.lead_time << ", boot " << o.boot_time << "\n";
  std::cout << "noise up " << o.noise_up_time << " down " << o.noise_down_time << " reduction " << o.noise_reduction << "\n";
  std::cout << "rate " << o.measure_rate << ", smooth " << o.smooth_time << "\n";
  std::cout << "band " << o.highpass_hz << " to " << o.lowpass_hz << ", pitch " << o.low_pitch_hz << " to " << o.high_pitch_hz << "\n";
}
```

Output

```text
trigger 7 after 0.25 s, search back 1 s
gap 0.25, lead 0, boot 0.35
noise up 0.1 down 0.01 reduction 1.35
rate 20, smooth 0.4
band 50 to 6000, pitch 150 to 2000
```
<!-- /example -->

### Example 2

The trigger level.

<!-- example: NodeA/reference/features/VoiceOptions_2.cpp -->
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
  // A trigger level set too high misses the speech altogether.
  const pluss::Series wave = quiet(8000).unite({voice()}, 0, true);
  for (const double level : {3.0, 7.0, 15.0, 100.0}) {
    std::cout << level << ": " << sonic::trim_silence(wave, 8000, {.trigger_level = level}).size(-1) << "\n";
  }
}
```

Output

```text
3: 4800
7: 4800
15: 0
100: 0
```
<!-- /example -->

### Example 3

The lead.

<!-- example: NodeA/reference/features/VoiceOptions_3.cpp -->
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
  // Extra audio kept before the speech, in seconds.
  const pluss::Series wave = quiet(8000).unite({voice()}, 0, true);
  for (const double lead : {0.0, 0.1, 0.5}) {
    std::cout << lead << ": " << sonic::trim_silence(wave, 8000, {.lead_time = lead}).size(-1) << "\n";
  }
}
```

Output

```text
0: 4800
0.1: 5600
0.5: 8800
```
<!-- /example -->

## See Also

- [`trim_silence`](trim_silence.md)
