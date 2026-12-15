<!-- pluss-hand-authored -->

# `pluss::ai::sonic::lfilter`

Applies a recursive filter given by its coefficients.

## Signature

```cpp
pluss::Series pluss::ai::sonic::lfilter(
    const pluss::Series& waveform, pluss::RangeView<double> a, pluss::RangeView<double> b, bool clip = false);
```

## What It Does

Computes, along the last dimension and starting from silence,

```{math}
a_0 y_t = b_0 x_t + b_1 x_{t-1} + \dots - a_1 y_{t-1} - a_2 y_{t-2} - \dots
```

The named filters such as [`lowpass`](lowpass.md) are built on it; call it when you have coefficients of your own. It does
not loop sample by sample: it makes about `log2(samples)` passes over the whole signal, so it runs efficiently on a GPU,
and it is differentiable in the waveform. A filter whose recursion grows without bound grows here too, up to infinity.

## Parameters

`const pluss::Series& waveform`
: A floating waveform, `[..., samples]`.

`pluss::RangeView<double> a`
: The coefficients applied to the output. `a[0]` must not be 0; everything is divided by it. Pass a braced list or a
  `std::vector<double>`.

`pluss::RangeView<double> b`
: The coefficients applied to the input. The same length as `a`; pad the shorter with zeros.

`bool clip`
: Hold the result to -1..1. Off by default.

## Returns

A waveform of the input's shape and type.

## Errors

A `pluss::Error` when `a` and `b` differ in length or are empty, `a[0]` is 0, or the waveform is not floating.

## Practical Examples

### Example 1

A two-point average and a fading echo of an impulse.

<!-- example: NodeA/reference/filters/lfilter_1.cpp -->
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
  // y[t] = 0.5 x[t] + 0.5 x[t-1]: the average of two neighbours.
  const pluss::Series wave = pluss::make_series({1.0f, 0.0f, 1.0f, 0.0f, 1.0f});
  std::cout << values(sonic::lfilter(wave, {1.0, 0.0}, {0.5, 0.5})) << "\n";

  // y[t] = x[t] + 0.5 y[t-1]: what went before fades.
  const pluss::Series impulse = pluss::make_series({1.0f, 0.0f, 0.0f, 0.0f, 0.0f});
  std::cout << values(sonic::lfilter(impulse, {1.0, -0.5}, {1.0, 0.0})) << "\n";
}
```

Output

```text
0.5 0.5 0.5 0.5 0.5
1 0.5 0.25 0.125 0.0625
```
<!-- /example -->

### Example 2

Scaling by `a[0]`, and `clip`.

<!-- example: NodeA/reference/filters/lfilter_2.cpp -->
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
  // All coefficients are divided by a[0]; `clip` holds the result to -1..1.
  const pluss::Series wave = pluss::make_series({1.0f, 1.0f, 1.0f});
  std::cout << values(sonic::lfilter(wave, {2.0, -1.0}, {2.0, 0.0})) << "\n";
  std::cout << values(sonic::lfilter(wave, {1.0, -0.5}, {1.0, 0.0}, true)) << "\n";
}
```

Output

```text
1 1.5 1.75
1 1 1
```
<!-- /example -->

### Example 3

Coefficients in vectors, and a gradient.

<!-- example: NodeA/reference/filters/lfilter_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <vector>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Lists kept in vectors, and the gradient with respect to the waveform.
  const std::vector<double> a{1.0, -0.5};
  const std::vector<double> b{1.0, 0.0};

  pluss::Series wave = pluss::make_series({0.0f, 0.0f, 0.0f});
  wave.tracks_slope_(true);
  sonic::lfilter(wave, a, b).sum().reverse();

  std::cout << values(wave.sensitivity()) << "\n";
}
```

Output

```text
1.75 1.5 1
```
<!-- /example -->

### Example 4

The errors.

<!-- example: NodeA/reference/filters/lfilter_4.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  const pluss::Series wave = pluss::make_series({1.0f, 0.0f});
  const auto attempt = [](const pluss::Series& x, const std::vector<double>& a, const std::vector<double>& b) {
    try {
      sonic::lfilter(x, a, b);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(wave, {1.0, 0.5}, {1.0});
  attempt(wave, {}, {});
  attempt(wave, {0.0, 1.0}, {1.0, 0.0});
  attempt(wave.to(pluss::ScalarType::Int16), {1.0}, {1.0});
}
```

Output

```text
sonic::lfilter: a and b must have the same, non-zero length, and a[0] must not be 0.
sonic::lfilter: a and b must have the same, non-zero length, and a[0] must not be 0.
sonic::lfilter: a and b must have the same, non-zero length, and a[0] must not be 0.
sonic::lfilter: the waveform is int16; it must be floating. Load it normalised, or convert and scale it yourself.
```
<!-- /example -->

## See Also

- [`lowpass`](lowpass.md), [`highpass`](highpass.md), [`bandpass`](bandpass.md), [`bandreject`](bandreject.md)
- [`preemphasis`](preemphasis.md)
