<!-- pluss-hand-authored -->

# `pluss::ai::sonic::fade`

Fades a sound in at its start and out at its end.

## Signature

```cpp
pluss::Series pluss::ai::sonic::fade(
    const pluss::Series& waveform, const pluss::ai::sonic::FadeOptions& options);
```

## What It Does

Multiplies the first samples by a rising envelope and the last by a falling one. Use it to avoid the click of a clip
that starts or stops abruptly. It is differentiable.

## Parameters

`const pluss::Series& waveform`
: A floating waveform, `[..., samples]`.

`const pluss::ai::sonic::FadeOptions& options`
: The lengths and the shape. See [`FadeOptions`](FadeOptions.md).

## Returns

A waveform of the input's shape and type.

## Errors

A `pluss::Error` when a fade length is negative or longer than the signal, or the waveform is not floating.

## Practical Examples

### Example 1

Fading in, out, and both.

<!-- example: NodeA/reference/augment/fade_1.cpp -->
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
  const pluss::Series wave = pluss::series::ones({5});

  std::cout << values(sonic::fade(wave, {.in_samples = 5})) << "\n";
  std::cout << values(sonic::fade(wave, {.out_samples = 5})) << "\n";
  std::cout << values(sonic::fade(wave, {.in_samples = 2, .out_samples = 2})) << "\n";
}
```

Output

```text
0 0.25 0.5 0.75 1
1 0.75 0.5 0.25 0
0 1 1 1 0
```
<!-- /example -->

### Example 2

A batch.

<!-- example: NodeA/reference/augment/fade_2.cpp -->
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

// The shape as text, e.g. [2, 40, 51].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Each row of a batch is faded alike, and the type is kept.
  const pluss::Series batch = pluss::series::ones({2, 4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
  const pluss::Series faded = sonic::fade(batch, {.in_samples = 4});
  std::cout << faded.dtype() << " " << shape(faded) << "\n" << values(faded) << "\n";
}
```

Output

```text
float64 [2, 4]
0 0.33333334 0.6666667 1 0 0.33333334 0.6666667 1
```
<!-- /example -->

### Example 3

The errors.

<!-- example: NodeA/reference/augment/fade_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const pluss::Series wave = pluss::series::ones({5});
  const auto attempt = [](const pluss::Series& x, const sonic::FadeOptions& o) {
    try {
      sonic::fade(x, o);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(wave, {.in_samples = 6});
  attempt(wave, {.out_samples = -1});
  attempt(wave.to(pluss::ScalarType::Int16), {});
}
```

Output

```text
sonic::fade: the fades must be between 0 and the number of samples (5).
sonic::fade: the fades must be between 0 and the number of samples (5).
sonic::fade: the waveform is int16; it must be floating. Load it normalised, or convert and scale it yourself.
```
<!-- /example -->

## See Also

- [`FadeOptions`](FadeOptions.md)
- [`gain`](gain.md)
