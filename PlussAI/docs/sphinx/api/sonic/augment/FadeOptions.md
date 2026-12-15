# `pluss::ai::sonic::FadeOptions`

The lengths and shape used by [`fade`](fade.md).

## Fields

### `in_samples`

`std::int64_t`, default 0. Samples over which the sound rises from silence.

### `out_samples`

`std::int64_t`, default 0. Samples over which it falls back to silence.

### `shape`

`pluss::ai::sonic::FadeShape`, default `Linear`. The other shapes are `Exponential`, which starts slowly, `Logarithmic` and `QuarterSine`, which rise quickly, and `HalfSine`, which is gentle at both ends.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeA/reference/augment/FadeOptions_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::FadeOptions o;
  std::cout << o.in_samples << " in, " << o.out_samples << " out, linear " << (o.shape == sonic::FadeShape::Linear) << "\n";
}
```

Output

```text
0 in, 0 out, linear 1
```
<!-- /example -->

### Example 2

The five shapes.

<!-- example: NodeA/reference/augment/FadeOptions_2.cpp -->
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
  const pluss::Series wave = pluss::series::ones({5});
  const auto in = [&](sonic::FadeShape shape) { return values(rounded(sonic::fade(wave, {.in_samples = 5, .shape = shape}))); };

  std::cout << "Linear      " << in(sonic::FadeShape::Linear) << "\n";
  std::cout << "Exponential " << in(sonic::FadeShape::Exponential) << "\n";
  std::cout << "Logarithmic " << in(sonic::FadeShape::Logarithmic) << "\n";
  std::cout << "QuarterSine " << in(sonic::FadeShape::QuarterSine) << "\n";
  std::cout << "HalfSine    " << in(sonic::FadeShape::HalfSine) << "\n";
}
```

Output

```text
Linear      0 0.25 0.5 0.75 1
Exponential 0 0.149 0.354 0.631 1
Logarithmic 0 0.544 0.778 0.929 1
QuarterSine 0 0.383 0.707 0.924 1
HalfSine    0 0.146 0.5 0.854 1
```
<!-- /example -->

### Example 3

Short fades on a clip.

<!-- example: NodeA/reference/augment/FadeOptions_3.cpp -->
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
  // A 10 millisecond fade at each end of a clip at 8000 samples a second.
  const pluss::Series wave = tone(440.0, 4000);
  const pluss::Series smooth = sonic::fade(wave, {.in_samples = 80, .out_samples = 80, .shape = sonic::FadeShape::HalfSine});

  std::cout << "ends " << smooth.select(0, 0).item<float>() << " " << smooth.select(0, 3999).item<float>() << "\n";
  std::cout << "middle unchanged: " << ((smooth - wave).slice(0, 80, 3920).abs().max().item<float>() == 0.0f) << "\n";
}
```

Output

```text
ends 0 -0
middle unchanged: 1
```
<!-- /example -->

## See Also

- [`fade`](fade.md)
