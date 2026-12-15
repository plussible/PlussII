<!-- pluss-hand-authored -->

# `pluss::ai::sonic::bandpass`

Keeps a band of frequencies around a centre.

## Signature

```cpp
pluss::Series pluss::ai::sonic::bandpass(
    const pluss::Series& waveform, std::int64_t sample_rate, double centre, double q = 0.707);
```

## What It Does

Use it to pick out one part of the spectrum. A tone at the centre passes at full height. It is a second-order filter, differentiable, and runs where the waveform is.

## Parameters

`const pluss::Series& waveform`
: A floating waveform, `[..., samples]`. Every row is filtered on its own, starting from silence.

`std::int64_t sample_rate`
: The waveform's rate.

`double centre`
: The middle of the band. In hertz, between 0 and half the sample rate.

`double q`
: How sharp the filter's corner is. 0.707, the default, is as flat as a second-order filter can be.

## Returns

A waveform of the input's shape and type.

## Errors

A `pluss::Error` when `q`, the sample rate or the frequency is not positive, the frequency is not below half the sample rate, or the waveform is not floating.

## Practical Examples

### Example 1

A tone at the centre passes; tones away from it are lowered.

<!-- example: NodeA/reference/filters/bandpass_1.cpp -->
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
  // Tones below, at and above a 1000 Hz centre.
  for (const double hertz : {250.0, 1000.0, 3000.0}) {
    const pluss::Series out = sonic::bandpass(tone(hertz), 8000, 1000.0);
    std::cout << hertz << " Hz -> " << level(out) << "\n";
  }
}
```

Output

```text
250 Hz -> 0.335358
1000 Hz -> 1.00004
3000 Hz -> 0.235687
```
<!-- /example -->

### Example 2

A larger `q` lowers a neighbouring tone more.

<!-- example: NodeA/reference/filters/bandpass_2.cpp -->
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
  // A larger q makes the band narrower: watch a tone beside the centre.
  for (const double q : {0.5, 0.707, 2.0, 8.0}) {
    std::cout << "q " << q << ": " << level(sonic::bandpass(tone(1200.0), 8000, 1000.0, q)) << "\n";
  }
}
```

Output

```text
q 0.5: 0.973259
q 0.707: 0.958873
q 2: 0.766173
q 8: 0.286984
```
<!-- /example -->

### Example 3

The errors.

<!-- example: NodeA/reference/filters/bandpass_3.cpp -->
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
      sonic::bandpass(tone(100.0), rate, hertz, q);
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
sonic::bandpass: needs q > 0 and a frequency between 0 and half the sample rate.
sonic::bandpass: needs q > 0 and a frequency between 0 and half the sample rate.
sonic::bandpass: needs q > 0 and a frequency between 0 and half the sample rate.
sonic::bandpass: needs q > 0 and a frequency between 0 and half the sample rate.
```
<!-- /example -->

## See Also

- [`lfilter`](lfilter.md) -- a filter from your own coefficients.
