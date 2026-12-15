<!-- pluss-hand-authored -->

# `pluss::ai::sonic::to_db`

Converts energies or magnitudes to decibels.

## Signature

```cpp
pluss::Series pluss::ai::sonic::to_db(
    const pluss::Series& spectrum, double power = 2.0, double reference = 1.0, double floor = 1e-10,
    std::optional<double> top_db = std::nullopt);
```

## What It Does

Decibels are a logarithmic scale that matches how loudness is heard and gives models values of a manageable range.
Energies become `10 log10(x / reference)` and magnitudes `20 log10(x / reference)`. Use it on the result of
[`spectrogram`](spectrogram.md) or [`mel_spectrogram`](mel_spectrogram.md). It is differentiable.

## Parameters

`const pluss::Series& spectrum`
: Non-negative floating values.

`double power`
: What the values are: 2 for energies (the default), 1 for magnitudes.

`double reference`
: The value that becomes 0 dB.

`double floor`
: Smaller values are raised to this first, which keeps the logarithm finite.

`std::optional<double> top_db`
: When given, nothing is left more than this many decibels below the loudest value of its
  `[channels, frequencies, frames]` group. Needs at least two dimensions.

## Returns

A Series of the input's shape and type, in decibels.

## Errors

A `pluss::Error` when `power` is neither 1 nor 2, `floor` or `reference` is not positive, `top_db` is negative or is used on fewer than two dimensions, or the input is not floating.

## Practical Examples

### Example 1

Energies and magnitudes of the same numbers.

<!-- example: NodeA/reference/features/to_db_1.cpp -->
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
  const pluss::Series values_in = pluss::make_series({0.001f, 0.1f, 1.0f, 10.0f, 100.0f});

  std::cout << "energies   " << values(sonic::to_db(values_in)) << "\n";
  std::cout << "magnitudes " << values(sonic::to_db(values_in, 1.0)) << "\n";
}
```

Output

```text
energies   -30 -10 0 10 20
magnitudes -60 -20 0 20 40
```
<!-- /example -->

### Example 2

A different reference and floor.

<!-- example: NodeA/reference/features/to_db_2.cpp -->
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
  const pluss::Series x = pluss::make_series({0.0f, 0.01f, 1.0f, 100.0f});

  std::cout << "relative to 100 " << values(sonic::to_db(x, 2.0, 100.0)) << "\n";
  std::cout << "floor 0.01      " << values(sonic::to_db(x, 2.0, 1.0, 0.01)) << "\n";
}
```

Output

```text
relative to 100 -120 -40 -20 0
floor 0.01      -20 -20 0 20
```
<!-- /example -->

### Example 3

`top_db` applied to each item of a batch on its own.

<!-- example: NodeA/reference/features/to_db_3.cpp -->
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
  // Two spectrograms in a batch, [2, 1, 2, 2]: each keeps 30 dB below its own loudest value.
  const pluss::Series x = pluss::make_series({1000.0f, 1.0f, 0.001f, 10.0f, 1.0f, 0.1f, 0.00001f, 0.01f}).reshape({2, 1, 2, 2});

  const pluss::Series db = sonic::to_db(x, 2.0, 1.0, 1e-10, 30.0);

  std::cout << values(db.select(0, 0)) << "\n";
  std::cout << values(db.select(0, 1)) << "\n";
}
```

Output

```text
30 0 0 10
0 -10 -30 -20
```
<!-- /example -->

### Example 4

The errors.

<!-- example: NodeA/reference/features/to_db_4.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>
#include <optional>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](const pluss::Series& x, double power, double floor, std::optional<double> top_db) {
    try {
      sonic::to_db(x, power, 1.0, floor, top_db);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(pluss::make_series({1.0f}), 3.0, 1e-10, std::nullopt);
  attempt(pluss::make_series({1.0f}), 2.0, 0.0, std::nullopt);
  attempt(pluss::make_series({1.0f}), 2.0, 1e-10, -1.0);
  attempt(pluss::make_series({1.0f}), 2.0, 1e-10, 30.0);
  attempt(pluss::make_series({1}), 2.0, 1e-10, std::nullopt);
}
```

Output

```text
sonic::to_db: power is 2 for energies and 1 for magnitudes.
sonic::to_db: floor and reference must be positive.
sonic::to_db: top_db must not be negative.
sonic::to_db: top_db needs [..., freqs, frames].
sonic::to_db: the waveform is int64; it must be floating. Load it normalised, or convert and scale it yourself.
```
<!-- /example -->

## See Also

- [`spectrogram`](spectrogram.md)
