<!-- pluss-hand-authored -->

# `pluss::ai::sonic::loudness`

Perceived loudness, as broadcasters measure it.

## Signature

```cpp
pluss::Series pluss::ai::sonic::loudness(const pluss::Series& waveform, std::int64_t sample_rate);
```

## What It Does

Implements ITU-R BS.1770: the signal is weighted the way hearing is, measured in overlapping blocks of 0.4 seconds,
and blocks that are silent or much quieter than the rest are left out. The unit is LKFS; a step of 1 is one decibel. Use
it to bring recordings to the same level with [`gain`](../augment/gain.md). It is differentiable.

## Parameters

`const pluss::Series& waveform`
: `[..., channels, samples]` with 1 to 5 channels in the order left, right, centre, left surround, right surround, at
  least 0.4 seconds long. A mono signal still needs its channel dimension.

`std::int64_t sample_rate`
: The waveform's rate.

## Returns

One value for each item of the leading dimensions, `[...]`.

## Errors

A `pluss::Error` for a one-dimensional input, more than 5 channels, less than 0.4 seconds, or a waveform that is not floating.

## Practical Examples

### Example 1

A tone of known height.

<!-- example: NodeA/reference/features/loudness_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

int main() {
  // One second of a 1000 Hz tone of height 0.5 at 48000 samples a second.
  const auto at = pluss::series::arange(0, 48000, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  const pluss::Series wave = ((at * (2.0 * std::numbers::pi * 1000.0 / 48000.0)).sin() * 0.5).reshape({1, 48000});

  std::cout << sonic::loudness(wave, 48000).item<float>() << " LKFS\n";
}
```

Output

```text
-9.06561 LKFS
```
<!-- /example -->

### Example 2

Set a recording to a chosen level.

<!-- example: NodeA/reference/features/loudness_2.cpp -->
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
  // Bringing a recording to a target level.
  const pluss::Series wave = tone(1000.0, 8000).reshape({1, 8000});
  const float now = sonic::loudness(wave, 8000).item<float>();

  const pluss::Series set = sonic::gain(wave, -23.0 - now);

  std::cout << "before " << now << ", after " << sonic::loudness(set, 8000).item<float>() << " LKFS\n";
}
```

Output

```text
before -9.20678, after -23 LKFS
```
<!-- /example -->

### Example 3

Channels and batches.

<!-- example: NodeA/reference/features/loudness_3.cpp -->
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
  // More channels add loudness, and the two surround channels count for more. A batch gives one value each.
  const pluss::Series one = tone(1000.0, 8000).reshape({1, 8000});
  const pluss::Series two = one.expand({2, 8000});
  const pluss::Series silence = one * 0.0;
  const pluss::Series surround = silence.unite({silence, silence, one}, 0, true);

  std::cout << "one channel " << sonic::loudness(one, 8000).item<float>() << "\n";
  std::cout << "two         " << sonic::loudness(two, 8000).item<float>() << "\n";
  std::cout << "surround    " << sonic::loudness(surround, 8000).item<float>() << "\n";
  std::cout << "batch " << shape(sonic::loudness(one.unsqueeze(0).expand({3, 1, 8000}), 8000)) << "\n";
}
```

Output

```text
one channel -9.20678
two         -6.19648
surround    -7.71459
batch [3]
```
<!-- /example -->

### Example 4

The errors.

<!-- example: NodeA/reference/features/loudness_4.cpp -->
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
  const auto attempt = [](const pluss::Series& x) {
    try {
      sonic::loudness(x, 8000);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(tone(1000.0, 8000));
  attempt(tone(1000.0, 48000).reshape({6, 8000}));
  attempt(tone(1000.0, 3000).reshape({1, 3000}));
  attempt(tone(1000.0, 8000).reshape({1, 8000}).to(pluss::ScalarType::Int16));
}
```

Output

```text
sonic::loudness: expected [..., channels, samples] with at most 5 channels.
sonic::loudness: expected [..., channels, samples] with at most 5 channels.
sonic::loudness: needs at least 0.4 seconds of signal.
sonic::loudness: the waveform is int16; it must be floating. Load it normalised, or convert and scale it yourself.
```
<!-- /example -->

## See Also

- [`gain`](../augment/gain.md)
