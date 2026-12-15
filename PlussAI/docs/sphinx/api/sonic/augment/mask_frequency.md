<!-- pluss-hand-authored -->

# `pluss::ai::sonic::mask_frequency`

Blanks a random band of frequency rows.

## Signature

```cpp
pluss::Series pluss::ai::sonic::mask_frequency(
    const pluss::Series& spectrogram, const pluss::ai::sonic::MaskOptions& options);
```

## What It Does

Sets a stretch of frequency rows, of random width and place, to a chosen value. Hiding parts of a spectrogram during
training, often together with [`mask_time`](mask_time.md), keeps a model from leaning on any one part.

## Parameters

`const pluss::Series& spectrogram`
: `[..., frequencies, frames]`.

`const pluss::ai::sonic::MaskOptions& options`
: Width, value and randomness. See [`MaskOptions`](MaskOptions.md).

## Returns

A Series of the input's shape and type. With `max_width` 0, the input itself.

## Errors

A `pluss::Error` when the input has fewer than two dimensions, or `max_width` is negative or more than the number of frequency rows.

## Practical Examples

### Example 1

A band of frequency rows blanked.

<!-- example: NodeA/reference/augment/mask_frequency_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  const pluss::Series features = pluss::series::ones({4, 8});

  const pluss::Series masked = sonic::mask_frequency(features, {.max_width = 3, .seed = 4});

  for (std::int64_t row = 0; row < 4; ++row) std::cout << values(masked.select(0, row)) << "\n";
}
```

Output

```text
0 0 0 0 0 0 0 0
0 0 0 0 0 0 0 0
1 1 1 1 1 1 1 1
1 1 1 1 1 1 1 1
```
<!-- /example -->

### Example 2

One band for a batch, or one each.

<!-- example: NodeA/reference/augment/mask_frequency_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // With `each`, every matrix of a batch gets a band of its own.
  const pluss::Series batch = pluss::series::ones({3, 6, 6});
  for (const bool each : {false, true}) {
    const pluss::Series masked = sonic::mask_frequency(batch, {.max_width = 4, .value = -1.0, .each = each, .seed = 9});
    std::cout << "each " << each << "\n";
    for (std::int64_t i = 0; i < 3; ++i) std::cout << "  " << values(masked.select(0, i).mean(-1)) << "\n";
  }
}
```

Output

```text
each 0
  1 -1 -1 1 1 1
  1 -1 -1 1 1 1
  1 -1 -1 1 1 1
each 1
  1 -1 -1 1 1 1
  1 1 -1 -1 -1 1
  1 1 1 1 1 1
```
<!-- /example -->

### Example 3

Repeating a run.

<!-- example: NodeA/reference/augment/mask_frequency_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  // Without a seed of its own, a call follows pluss's seed: seeding it repeats the run.
  const pluss::Series features = pluss::series::ones({8, 8});
  pluss::rng_seed(5);
  const pluss::Series a = sonic::mask_frequency(features, {.max_width = 6});
  const pluss::Series b = sonic::mask_frequency(features, {.max_width = 6});
  pluss::rng_seed(5);
  const pluss::Series c = sonic::mask_frequency(features, {.max_width = 6});

  std::cout << "blanked " << (a == 0.0f).sum().item<std::int64_t>() << ", " << (b == 0.0f).sum().item<std::int64_t>() << ", "
            << (c == 0.0f).sum().item<std::int64_t>() << "\n";
  std::cout << "first and third alike: " << ((a - c).abs().max().item<float>() == 0.0f) << "\n";
}
```

Output

```text
blanked 32, 40, 32
first and third alike: 1
```
<!-- /example -->

### Example 4

The errors.

<!-- example: NodeA/reference/augment/mask_frequency_4.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](const pluss::Series& x, std::int64_t width) {
    try {
      sonic::mask_frequency(x, {.max_width = width});
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(pluss::series::ones({4, 8}), 100);
  attempt(pluss::series::ones({4, 8}), -1);
  attempt(pluss::series::ones({8}), 2);
}
```

Output

```text
sonic::mask_frequency: max_width must be between 0 and 4.
sonic::mask_frequency: max_width must be between 0 and 4.
sonic::mask_frequency: expected [..., frequencies, frames].
```
<!-- /example -->

## See Also

- [`mask_time`](mask_time.md)
- [`MaskOptions`](MaskOptions.md)
