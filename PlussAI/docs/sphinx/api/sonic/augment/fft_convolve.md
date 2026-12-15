<!-- pluss-hand-authored -->

# `pluss::ai::sonic::fft_convolve`

Convolves a signal with an impulse response.

## Signature

```cpp
pluss::Series pluss::ai::sonic::fft_convolve(
    const pluss::Series& signal, const pluss::Series& response,
    pluss::ai::sonic::ConvolveMode mode = pluss::ai::sonic::ConvolveMode::Full);
```

## What It Does

Convolving a recording with the measured response of a room makes it sound recorded there, a common way to vary
training data. The product is formed in the frequency domain, so long responses are no burden, and results carry the
small rounding noise of the transforms. It is differentiable.

## Parameters

`const pluss::Series& signal`
: A floating waveform, `[..., samples]`.

`const pluss::Series& response`
: The impulse response, `[..., taps]`, on the same device and computing in the same type. Leading dimensions broadcast.

`pluss::ai::sonic::ConvolveMode mode`
: `Full`, the default, keeps every overlap: `samples + taps - 1`. `Same` keeps the signal's length, taken from the middle.
  `Valid` keeps only where the two overlap completely.

## Returns

The convolution along the last dimension, in the signal's type.

## Errors

A `pluss::Error` when the response is undefined, on another device or of another type, or the signal is not floating.

## Practical Examples

### Example 1

A two-tap response.

<!-- example: NodeA/reference/augment/fft_convolve_1.cpp -->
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

// Three decimals, so that the rounding noise of a transform does not show.
pluss::Series rounded(const pluss::Series& x) { return (x * 1000.0f).round() / 1000.0f + 0.0f; }

int main() {
  // An impulse response of two taps: the sound, and half of it again one sample later.
  const pluss::Series signal = pluss::make_series({1.0f, 2.0f, 3.0f});
  const pluss::Series response = pluss::make_series({1.0f, 0.5f});

  std::cout << values(rounded(sonic::fft_convolve(signal, response))) << "\n";
}
```

Output

```text
1 2.5 4 1.5
```
<!-- /example -->

### Example 2

The three modes.

<!-- example: NodeA/reference/augment/fft_convolve_2.cpp -->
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

// Three decimals, so that the rounding noise of a transform does not show.
pluss::Series rounded(const pluss::Series& x) { return (x * 1000.0f).round() / 1000.0f + 0.0f; }

int main() {
  const pluss::Series signal = pluss::make_series({1.0f, 2.0f, 3.0f, 4.0f, 5.0f});
  const pluss::Series response = pluss::make_series({1.0f, 1.0f, 1.0f});

  std::cout << "Full  " << values(rounded(sonic::fft_convolve(signal, response, sonic::ConvolveMode::Full))) << "\n";
  std::cout << "Same  " << values(rounded(sonic::fft_convolve(signal, response, sonic::ConvolveMode::Same))) << "\n";
  std::cout << "Valid " << values(rounded(sonic::fft_convolve(signal, response, sonic::ConvolveMode::Valid))) << "\n";
}
```

Output

```text
Full  1 3 6 9 12 9 5
Same  3 6 9 12 9
Valid 6 9 12
```
<!-- /example -->

### Example 3

An echo over a batch.

<!-- example: NodeA/reference/augment/fft_convolve_3.cpp -->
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
  // An echo a quarter of a second later, applied to a batch with one response.
  const pluss::Series clips = tone(440.0, 8000).reshape({2, 4000});
  const pluss::Series direct = pluss::make_series({1.0f}), gap = pluss::series::zeros({1999});
  const pluss::Series response = direct.unite({gap, direct * 0.5f}, 0, true);

  const pluss::Series echoed = sonic::fft_convolve(clips, response);

  std::cout << shape(clips) << " with " << response.size(-1) << " taps -> " << shape(echoed) << "\n";
}
```

Output

```text
[2, 4000] with 2001 taps -> [2, 6000]
```
<!-- /example -->

### Example 4

The errors.

<!-- example: NodeA/reference/augment/fft_convolve_4.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](const pluss::Series& response) {
    try {
      sonic::fft_convolve(pluss::make_series({1.0f, 2.0f}), response);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(pluss::make_series({1.0f}).to(pluss::ScalarType::Float64));
  attempt(pluss::make_series({1.0f}).to(pluss::ScalarType::Int32));
  attempt(pluss::Series{});
}
```

Output

```text
sonic::fft_convolve: signal and response must compute in the same type; convert one with .to().
sonic::fft_convolve: the waveform is int32; it must be floating. Load it normalised, or convert and scale it yourself.
sonic::fft_convolve: the response must be [..., taps] on the signal's platform.
```
<!-- /example -->

## See Also

- [`add_noise`](add_noise.md)
