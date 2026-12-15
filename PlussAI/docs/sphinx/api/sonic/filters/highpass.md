<!-- pluss-hand-authored -->

# `pluss::ai::sonic::highpass`

Keeps what is above a frequency and lowers what is below it.

## Signature

```cpp
pluss::Series pluss::ai::sonic::highpass(
    const pluss::Series& waveform, std::int64_t sample_rate, double cutoff, double q = 0.707);
```

## What It Does

Use it to remove rumble and hum below the material you care about. It is a second-order filter, differentiable, and runs where the waveform is.

## Parameters

`const pluss::Series& waveform`
: A floating waveform, `[..., samples]`. Every row is filtered on its own, starting from silence.

`std::int64_t sample_rate`
: The waveform's rate.

`double cutoff`
: The corner frequency. In hertz, between 0 and half the sample rate.

`double q`
: How sharp the filter's corner is. 0.707, the default, is as flat as a second-order filter can be.

## Returns

A waveform of the input's shape and type.

## Errors

A `pluss::Error` when `q`, the sample rate or the frequency is not positive, the frequency is not below half the sample rate, or the waveform is not floating.

## Practical Examples

### Example 1

A tone above the cut-off passes, one below it is lowered.

<!-- example: NodeA/reference/filters/highpass_1.cpp -->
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
  // Tones below, at and above a 1000 Hz cut-off.
  for (const double hertz : {100.0, 1000.0, 3000.0}) {
    const pluss::Series out = sonic::highpass(tone(hertz), 8000, 1000.0);
    std::cout << hertz << " Hz -> " << level(out) << "\n";
  }
}
```

Output

```text
100 Hz -> 0.00899633
1000 Hz -> 0.707125
3000 Hz -> 0.970098
```
<!-- /example -->

### Example 2

`q` sets the height at the cut-off.

<!-- example: NodeA/reference/filters/highpass_2.cpp -->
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
  // At the cut-off itself the height is q.
  for (const double q : {0.5, 0.707, 2.0, 8.0}) {
    std::cout << "q " << q << ": " << level(sonic::highpass(tone(1000.0), 8000, 1000.0, q)) << "\n";
  }
}
```

Output

```text
q 0.5: 0.500117
q 0.707: 0.707125
q 2: 2.00013
q 8: 8.00015
```
<!-- /example -->

### Example 3

The errors.

<!-- example: NodeA/reference/filters/highpass_3.cpp -->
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
      sonic::highpass(tone(100.0), rate, hertz, q);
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
sonic::highpass: needs q > 0 and a frequency between 0 and half the sample rate.
sonic::highpass: needs q > 0 and a frequency between 0 and half the sample rate.
sonic::highpass: needs q > 0 and a frequency between 0 and half the sample rate.
sonic::highpass: needs q > 0 and a frequency between 0 and half the sample rate.
```
<!-- /example -->

## See Also

- [`lfilter`](lfilter.md) -- a filter from your own coefficients.
