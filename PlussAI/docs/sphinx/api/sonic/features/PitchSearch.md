# `pluss::ai::sonic::PitchSearch`

The settings of [`detect_pitch`](detect_pitch.md).

## Fields

### `frame_seconds`

`double`, default 0.01. The length of each frame. Longer frames are steadier, shorter ones follow changes.

### `smoothing`

`std::int64_t`, default 30. Frames in the running median that removes stray values.

### `low_hz`

`std::int64_t`, default 85. The lowest pitch looked for. Raise it to stop halved readings.

### `high_hz`

`std::int64_t`, default 3400. The highest pitch looked for.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeA/reference/features/PitchSearch_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::PitchSearch s;
  std::cout << s.frame_seconds << " s frames, median of " << s.smoothing << ", " << s.low_hz << " to " << s.high_hz << " Hz\n";
}
```

Output

```text
0.01 s frames, median of 30, 85 to 3400 Hz
```
<!-- /example -->

### Example 2

The frame length.

<!-- example: NodeA/reference/features/PitchSearch_2.cpp -->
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
  // Shorter frames give more values.
  for (const double seconds : {0.01, 0.02, 0.05}) {
    const pluss::Series p = sonic::detect_pitch(tone(200.0, 8000), 8000, {.frame_seconds = seconds, .smoothing = 5});
    std::cout << seconds << " s: " << p.size(-1) << " frames\n";
  }
}
```

Output

```text
0.01 s: 98 frames
0.02 s: 48 frames
0.05 s: 18 frames
```
<!-- /example -->

### Example 3

The search range.

<!-- example: NodeA/reference/features/PitchSearch_3.cpp -->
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
  // A range that excludes the true pitch finds something else.
  const pluss::Series wave = tone(200.0, 8000);
  std::cout << sonic::detect_pitch(wave, 8000, {.low_hz = 85, .high_hz = 1000}).mean().item<float>() << " Hz\n";
  std::cout << sonic::detect_pitch(wave, 8000, {.low_hz = 250, .high_hz = 1000}).mean().item<float>() << " Hz\n";
}
```

Output

```text
200 Hz
250 Hz
```
<!-- /example -->

## See Also

- [`detect_pitch`](detect_pitch.md)
