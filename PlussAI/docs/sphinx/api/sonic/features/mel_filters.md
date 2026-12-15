<!-- pluss-hand-authored -->

# `pluss::ai::sonic::mel_filters`

Builds the triangular filters that gather frequencies into mel bands.

## Signature

```cpp
pluss::Series pluss::ai::sonic::mel_filters(
    std::int64_t n_freqs, std::int64_t sample_rate, const pluss::ai::sonic::MelOptions& options = {},
    const pluss::Config& config = {});
```

## What It Does

The mel scale spaces bands the way pitch is heard: close together at low frequencies, wide apart at high ones. Each
column of the result is a triangle over the rows of a spectrogram. [`mel_spectrogram`](mel_spectrogram.md) builds and
applies it for you; call `mel_filters` when you want the matrix itself. If a filter falls between two rows and is all
zeros, a warning says so: use fewer bands or a longer transform.

## Parameters

`std::int64_t n_freqs`
: The rows of the spectrogram it will be applied to, `n_fft / 2 + 1`.

`std::int64_t sample_rate`
: The waveform's rate.

`const pluss::ai::sonic::MelOptions& options`
: The number of bands, their range and formula. See [`MelOptions`](MelOptions.md).

`const pluss::Config& config`
: The type and device of the matrix.

## Returns

A `[n_freqs, n_mels]` Series.

## Errors

A `pluss::Error` when `n_freqs` is below 2, the rate or `n_mels` is not positive, or the range is not `0 <= f_min < f_max`.

## Practical Examples

### Example 1

The shape, and where each of ten filters peaks.

<!-- example: NodeA/reference/features/mel_filters_1.cpp -->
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
  const pluss::Series bank = sonic::mel_filters(201, 8000, {.n_mels = 10});

  std::cout << "shape " << shape(bank) << "\n";
  // the row (frequency) where each filter peaks, in hertz
  std::cout << "peaks " << values(bank.argmax(0).to(pluss::ScalarType::Float32) * 20.0) << "\n";
}
```

Output

```text
shape [201, 10]
peaks 140 300 480 700 960 1280 1660 2100 2620 3260
```
<!-- /example -->

### Example 2

The two scales and the two norms.

<!-- example: NodeA/reference/features/mel_filters_2.cpp -->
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
  // Two ways to space the bands, and dividing each filter by its width.
  const auto peaks = [](const sonic::MelOptions& o) {
    return values(sonic::mel_filters(201, 8000, o).argmax(0).to(pluss::ScalarType::Float32) * 20.0);
  };
  std::cout << "Htk    " << peaks({.n_mels = 8}) << "\n";
  std::cout << "Slaney " << peaks({.n_mels = 8, .scale = sonic::MelScale::Slaney}) << "\n";

  const auto tallest = [](sonic::MelNorm norm) {
    return values(sonic::mel_filters(201, 8000, {.n_mels = 8, .norm = norm}).amax(0));
  };
  std::cout << "heights, none   " << tallest(sonic::MelNorm::None) << "\n";
  std::cout << "heights, Slaney " << tallest(sonic::MelNorm::Slaney) << "\n";
}
```

Output

```text
Htk    160 360 620 940 1320 1800 2380 3100
Slaney 260 520 780 1040 1360 1780 2340 3060
heights, none   0.97003883 0.95707154 0.9976977 0.97854203 0.99208724 0.9852308 0.99774605 0.9948661
heights, Slaney 0.00526124 0.004201018 0.0035442163 0.0028132729 0.0023083058 0.0018552081 0.0015204977 0.0012269914
```
<!-- /example -->

### Example 3

A narrower range in Float64.

<!-- example: NodeA/reference/features/mel_filters_3.cpp -->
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
  // Only the range you care about, typed by a Config.
  const pluss::Series bank = sonic::mel_filters(201, 8000, {.n_mels = 6, .f_min = 300.0, .f_max = 3400.0},
                                                pluss::Config{}.with_dtype(pluss::ScalarType::Float64));

  std::cout << bank.dtype() << " " << shape(bank) << "\n";
  std::cout << "peaks " << values(bank.argmax(0).to(pluss::ScalarType::Float32) * 20.0) << "\n";
}
```

Output

```text
float64 [201, 6]
peaks 520 800 1140 1540 2040 2660
```
<!-- /example -->

### Example 4

The errors.

<!-- example: NodeA/reference/features/mel_filters_4.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](std::int64_t n_freqs, const sonic::MelOptions& o) {
    try {
      sonic::mel_filters(n_freqs, 8000, o);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(1, {});
  attempt(201, {.n_mels = 0});
  attempt(201, {.f_min = 500.0, .f_max = 400.0});
}
```

Output

```text
sonic::mel_filters: n_freqs, sample_rate and n_mels must be positive.
sonic::mel_filters: n_freqs, sample_rate and n_mels must be positive.
sonic::mel_filters: needs 0 <= f_min < f_max.
```
<!-- /example -->

## See Also

- [`MelOptions`](MelOptions.md)
- [`mel_spectrogram`](mel_spectrogram.md)
