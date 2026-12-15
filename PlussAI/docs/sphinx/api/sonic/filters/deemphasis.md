<!-- pluss-hand-authored -->

# `pluss::ai::sonic::deemphasis`

Undoes pre-emphasis.

## Signature

```cpp
pluss::Series pluss::ai::sonic::deemphasis(const pluss::Series& waveform, double coefficient = 0.97);
```

## What It Does

Returns `y[t] = x[t] + coefficient * y[t-1]`. Apply it, with the same coefficient, to sound that was pre-emphasized. It is differentiable.

## Parameters

`const pluss::Series& waveform`
: A floating waveform, `[..., samples]`.

`double coefficient`
: How much of the previous sample is used. Default 0.97.

## Returns

A waveform of the input's shape and type.

## Errors

A `pluss::Error` when the waveform is not floating.

## Practical Examples

### Example 1

The response to a single click.

<!-- example: NodeA/reference/filters/deemphasis_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  const pluss::Series impulse = pluss::make_series({1.0f, 0.0f, 0.0f, 0.0f, 0.0f});

  std::cout << values(sonic::deemphasis(impulse)) << "\n";
  std::cout << values(sonic::deemphasis(impulse, 0.5)) << "\n";
}
```

Output

```text
1 0.97 0.9409 0.91267306 0.8852928
1 0.5 0.25 0.125 0.0625
```
<!-- /example -->

### Example 2

A round trip with `preemphasis`.

<!-- example: NodeA/reference/filters/deemphasis_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // It undoes preemphasis made with the same coefficient.
  const pluss::Series wave = pluss::make_series({0.1f, -0.4f, 0.8f, 0.2f});
  const pluss::Series lifted = sonic::preemphasis(wave, 0.9);

  std::cout << values(lifted) << "\n";
  std::cout << values(sonic::deemphasis(lifted, 0.9)) << "\n";
}
```

Output

```text
0.1 -0.49 1.16 -0.52
0.1 -0.4 0.79999995 0.19999993
```
<!-- /example -->

### Example 3

Its effect on tones, and an integer input.

<!-- example: NodeA/reference/filters/deemphasis_3.cpp -->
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
  for (const double hertz : {100.0, 1000.0, 3900.0}) {
    std::cout << hertz << " Hz -> " << level(sonic::deemphasis(tone(hertz))) << "\n";
  }
  try {
    sonic::deemphasis(tone(100.0).to(pluss::ScalarType::Int32));
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
```

Output

```text
100 Hz -> 12.0542
1000 Hz -> 1.2429
3900 Hz -> 0.508448
sonic::deemphasis: the waveform is int32; it must be floating. Load it normalised, or convert and scale it yourself.
```
<!-- /example -->

## See Also

- [`preemphasis`](preemphasis.md)
