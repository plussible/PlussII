<!-- pluss-hand-authored -->

# `pluss::ai::sonic::linear_filters`

Builds evenly spaced triangular filters.

## Signature

```cpp
pluss::Series pluss::ai::sonic::linear_filters(
    std::int64_t n_freqs, std::int64_t sample_rate, const pluss::ai::sonic::LfccOptions& options = {},
    const pluss::Config& config = {});
```

## What It Does

The same triangles as [`mel_filters`](mel_filters.md), spaced evenly in hertz, so high frequencies keep as much detail
as low ones. [`lfcc`](lfcc.md) uses them; call this when you want the matrix.

## Parameters

`std::int64_t n_freqs`
: The rows of the spectrogram, `n_fft / 2 + 1`.

`std::int64_t sample_rate`
: The waveform's rate.

`const pluss::ai::sonic::LfccOptions& options`
: `n_filters`, `f_min` and `f_max` are used here.

`const pluss::Config& config`
: The type and device of the matrix.

## Returns

A `[n_freqs, n_filters]` Series.

## Errors

A `pluss::Error` when `n_freqs` is below 2, the rate or `n_filters` is not positive, or the range is not `0 <= f_min < f_max`.

## Practical Examples

### Example 1

Eight filters and their even peaks.

<!-- example: NodeA/reference/features/linear_filters_1.cpp -->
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
  const pluss::Series bank = sonic::linear_filters(201, 8000, {.n_filters = 8});

  std::cout << shape(bank) << "\n";
  std::cout << "peaks " << values(bank.argmax(0).to(pluss::ScalarType::Float32) * 20.0) << "\n";
}
```

Output

```text
[201, 8]
peaks 440 880 1340 1780 2220 2660 3120 3560
```
<!-- /example -->

### Example 2

A range, in Float64.

<!-- example: NodeA/reference/features/linear_filters_2.cpp -->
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
  const pluss::Series bank = sonic::linear_filters(201, 8000, {.n_filters = 4, .f_min = 1000.0, .f_max = 3000.0},
                                                   pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
  std::cout << bank.dtype() << " " << shape(bank) << "\n";
  std::cout << "peaks " << values(bank.argmax(0).to(pluss::ScalarType::Float32) * 20.0) << "\n";
}
```

Output

```text
float64 [201, 4]
peaks 1400 1800 2200 2600
```
<!-- /example -->

### Example 3

The errors.

<!-- example: NodeA/reference/features/linear_filters_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](std::int64_t n_freqs, const sonic::LfccOptions& o) {
    try {
      sonic::linear_filters(n_freqs, 8000, o);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(1, {});
  attempt(201, {.n_filters = 0});
  attempt(201, {.f_min = 3000.0, .f_max = 1000.0});
}
```

Output

```text
sonic::linear_filters: n_freqs, sample_rate and n_filters must be positive.
sonic::linear_filters: n_freqs, sample_rate and n_filters must be positive.
sonic::linear_filters: needs 0 <= f_min < f_max.
```
<!-- /example -->

## See Also

- [`lfcc`](lfcc.md)
- [`mel_filters`](mel_filters.md)
