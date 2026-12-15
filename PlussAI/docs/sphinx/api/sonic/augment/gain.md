<!-- pluss-hand-authored -->

# `pluss::ai::sonic::gain`

Makes a signal louder or quieter.

## Signature

```cpp
pluss::Series pluss::ai::sonic::gain(const pluss::Series& waveform, double db);
```

## What It Does

Multiplies by `10^(db / 20)`. 6 decibels about doubles the height, -20 divides it by 10. To reach a chosen perceived
level, measure with [`loudness`](../features/loudness.md) and apply the difference. It is differentiable.

## Parameters

`const pluss::Series& waveform`
: A floating waveform, `[..., samples]`.

`double db`
: The change in decibels; negative makes it quieter.

## Returns

A waveform of the input's shape and type. Nothing is clipped.

## Errors

A `pluss::Error` when the waveform is not floating.

## Practical Examples

### Example 1

Up, down and unchanged.

<!-- example: NodeA/reference/augment/gain_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  const pluss::Series wave = pluss::make_series({0.25f, -0.5f});

  std::cout << values(sonic::gain(wave, 6.0)) << "\n";
  std::cout << values(sonic::gain(wave, -20.0)) << "\n";
  std::cout << values(sonic::gain(wave, 0.0)) << "\n";
}
```

Output

```text
0.49881557 -0.99763113
0.025 -0.05
0.25 -0.5
```
<!-- /example -->

### Example 2

Values past the range of a sound file.

<!-- example: NodeA/reference/augment/gain_2.cpp -->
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
  // Nothing is clipped: values may leave -1..1.
  const pluss::Series loud = sonic::gain(tone(440.0, 800), 12.0);
  std::cout << "height " << loud.abs().max().item<float>() << "\n";
  std::cout << "clipped " << loud.clamp(-1.0, 1.0).abs().max().item<float>() << "\n";
}
```

Output

```text
height 1.99054
clipped 1
```
<!-- /example -->

### Example 3

The error.

<!-- example: NodeA/reference/augment/gain_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  try {
    sonic::gain(pluss::make_series({1, 2}), 6.0);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
```

Output

```text
sonic::gain: the waveform is int64; it must be floating. Load it normalised, or convert and scale it yourself.
```
<!-- /example -->

## See Also

- [`loudness`](../features/loudness.md)
