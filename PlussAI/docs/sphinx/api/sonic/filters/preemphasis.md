<!-- pluss-hand-authored -->

# `pluss::ai::sonic::preemphasis`

Lifts high frequencies before analysis.

## Signature

```cpp
pluss::Series pluss::ai::sonic::preemphasis(const pluss::Series& waveform, double coefficient = 0.97);
```

## What It Does

Returns `x[t] - coefficient * x[t-1]`, with silence before the first sample. Speech loses energy toward high frequencies; lifting them before computing features evens this out. [`deemphasis`](deemphasis.md) undoes it. It is differentiable.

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

What it does to a steady signal, with three coefficients.

<!-- example: NodeA/reference/filters/preemphasis_1.cpp -->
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
  const pluss::Series wave = pluss::make_series({1.0f, 1.0f, 1.0f, 1.0f, 1.0f});

  // Each sample less 0.97 of the one before: a steady signal almost vanishes.
  std::cout << values(sonic::preemphasis(wave)) << "\n";
  std::cout << values(sonic::preemphasis(wave, 0.5)) << "\n";
  std::cout << values(sonic::preemphasis(wave, 0.0)) << "\n";
}
```

Output

```text
1 0.029999971 0.029999971 0.029999971 0.029999971
1 0.5 0.5 0.5 0.5
1 1 1 1 1
```
<!-- /example -->

### Example 2

The height of low, middle and high tones afterwards.

<!-- example: NodeA/reference/filters/preemphasis_2.cpp -->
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
  // Low tones are lowered, high tones raised.
  for (const double hertz : {100.0, 1000.0, 3900.0}) {
    std::cout << hertz << " Hz -> " << level(sonic::preemphasis(tone(hertz))) << "\n";
  }
}
```

Output

```text
100 Hz -> 0.0829485
1000 Hz -> 0.707312
3900 Hz -> 1.96705
```
<!-- /example -->

### Example 3

Each row of a batch on its own, and an integer input.

<!-- example: NodeA/reference/filters/preemphasis_3.cpp -->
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
  const pluss::Series batch = pluss::make_series({1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f}).reshape({2, 3});
  std::cout << values(sonic::preemphasis(batch)) << "\n";
  try {
    sonic::preemphasis(batch.to(pluss::ScalarType::Int16));
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
```

Output

```text
1 -0.97 0 0 1 -0.97
sonic::preemphasis: the waveform is int16; it must be floating. Load it normalised, or convert and scale it yourself.
```
<!-- /example -->

## See Also

- [`deemphasis`](deemphasis.md)
