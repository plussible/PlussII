<!-- pluss-hand-authored -->

# `pluss::ai::sonic::treble`

Raises or lowers everything above a corner frequency.

## Signature

```cpp
pluss::Series pluss::ai::sonic::treble(
    const pluss::Series& waveform, std::int64_t sample_rate, double gain_db,
    double corner = 3000.0, double q = 0.707);
```

## What It Does

A shelf filter: frequencies above `corner` are changed by `gain_db` decibels, the others are left nearly as they are, and there is a smooth step between. 6 decibels is about a factor of 2 in height. It is differentiable and runs where the waveform is.

## Parameters

`const pluss::Series& waveform`
: A floating waveform, `[..., samples]`. Every row is filtered on its own, starting from silence.

`std::int64_t sample_rate`
: The waveform's rate.

`double gain_db`
: The change in decibels. Positive raises, negative lowers.

`double corner`
: Where the step is, in hertz, between 0 and half the sample rate. Default 3000.0.

`double q`
: How sharp the filter's corner is. 0.707, the default, is as flat as a second-order filter can be.

## Returns

A waveform of the input's shape and type.

## Errors

A `pluss::Error` when `q`, the sample rate or the frequency is not positive, the frequency is not below half the sample rate, or the waveform is not floating.

## Practical Examples

### Example 1

Raising and lowering by 6 decibels, seen on a tone on each side.

<!-- example: NodeA/reference/filters/treble_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone of height 1 at 8000 samples a second.
pluss::Series tone(double hertz) {
  const auto at = pluss::series::arange(0, 8000, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin();
}

// The height of a tone once the filter has settled.
float level(const pluss::Series& x) { return x.slice(-1, 4000).abs().max().item<float>(); }

int main() {
  // Raise and lower one side of the default corner by 6 decibels, about a factor of 2.
  for (const double gain : {6.0, -6.0}) {
    std::cout << "gain " << gain << " dB\n";
    for (const double hertz : {100.0, 3000.0}) {
      const pluss::Series out = sonic::treble(tone(hertz), 8000, gain);
      std::cout << "  " << hertz << " Hz -> " << level(out) << "\n";
    }
  }
}
```

Output

```text
gain 6 dB
  100 Hz -> 0.99997
  3000 Hz -> 1.34859
gain -6 dB
  100 Hz -> 0.999969
  3000 Hz -> 0.67601
```
<!-- /example -->

### Example 2

The corner and `q` change what a middle tone gets.

<!-- example: NodeA/reference/filters/treble_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone of height 1 at 8000 samples a second.
pluss::Series tone(double hertz) {
  const auto at = pluss::series::arange(0, 8000, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin();
}

// The height of a tone once the filter has settled.
float level(const pluss::Series& x) { return x.slice(-1, 4000).abs().max().item<float>(); }

int main() {
  // Moving the corner changes which tones are affected.
  for (const double corner : {1500.0, 2500.0}) {
    std::cout << "corner " << corner << ": " << level(sonic::treble(tone(1000.0), 8000, 12.0, corner)) << "\n";
  }
  // q shapes the step between the two sides.
  std::cout << "q 2: " << level(sonic::treble(tone(1000.0), 8000, 12.0, 1000.0, 2.0)) << "\n";
}
```

Output

```text
corner 1500: 1.23601
corner 2500: 0.966694
q 2: 1.88397
```
<!-- /example -->

### Example 3

The errors.

<!-- example: NodeA/reference/filters/treble_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone of height 1 at 8000 samples a second.
pluss::Series tone(double hertz) {
  const auto at = pluss::series::arange(0, 8000, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin();
}

int main() {
  const auto attempt = [](std::int64_t rate, double hertz, double q) {
    try {
      sonic::treble(tone(100.0), rate, 6.0, hertz, q);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(8000, 5000.0, 0.707);
  attempt(8000, 0.0, 0.707);
  attempt(8000, 1000.0, 0.0);
  attempt(0, 1000.0, 0.707);
}
```

Output

```text
sonic::treble: needs q > 0 and a frequency between 0 and half the sample rate.
sonic::treble: needs q > 0 and a frequency between 0 and half the sample rate.
sonic::treble: needs q > 0 and a frequency between 0 and half the sample rate.
sonic::treble: needs q > 0 and a frequency between 0 and half the sample rate.
```
<!-- /example -->

## See Also

- [`bass`](bass.md) -- the other side.
