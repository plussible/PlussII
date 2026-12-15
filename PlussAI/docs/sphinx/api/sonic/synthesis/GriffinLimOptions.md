# `pluss::ai::sonic::GriffinLimOptions`

How [`griffin_lim`](griffin_lim.md) searches for phases.

## Fields

### `iterations`

`std::int64_t`, default 32. Rounds of the search. More rounds come closer and take proportionally more work.

### `momentum`

`double`, default 0.99, in `[0, 1)`. Carries the last round's change forward, which usually gets closer in the same number of rounds. 0 turns it off.

### `random_start`

`bool`, default `true`. Start from random phases; `false` starts from zero phase.

### `seed`

`std::uint64_t`, default 0, meaning follow pluss's seed. Set another value to make one call repeatable on its own.

### `length`

`std::int64_t`, default -1. Samples to return; -1 gives what the frames cover.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeA/reference/synthesis/GriffinLimOptions_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::GriffinLimOptions o;
  std::cout << o.iterations << " rounds, momentum " << o.momentum << ", random start " << o.random_start << "\n";
  std::cout << "seed " << o.seed << ", length " << o.length << "\n";
}
```

Output

```text
32 rounds, momentum 0.99, random start 1
seed 0, length -1
```
<!-- /example -->

### Example 2

Rounds and momentum.

<!-- example: NodeA/reference/synthesis/GriffinLimOptions_2.cpp -->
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
  // How far the spectrogram of the rebuilt sound is from the one given, as a share of it.
  const auto distance = [](const pluss::Series& rebuilt, const pluss::Series& target) {
    const pluss::Series again = sonic::spectrogram(rebuilt, {.n_fft = 256, .power = 1.0});
    return ((again - target).abs().sum() / target.sum()).item<float>();
  };
  const pluss::Series wave = tone(440.0, 4000) + tone(1230.0, 4000);
  const pluss::Series magnitude = sonic::spectrogram(wave, {.n_fft = 256, .power = 1.0});

  // More rounds come closer; momentum speeds the approach.
  for (const std::int64_t rounds : {0, 8, 32, 128}) {
    const auto with = sonic::griffin_lim(magnitude, {.n_fft = 256, .power = 1.0}, {.iterations = rounds, .seed = 7, .length = 4000});
    const auto plain = sonic::griffin_lim(magnitude, {.n_fft = 256, .power = 1.0}, {.iterations = rounds, .momentum = 0.0, .seed = 7, .length = 4000});
    std::cout << rounds << " rounds: " << distance(with, magnitude) << ", without momentum " << distance(plain, magnitude) << "\n";
  }
}
```

Output

```text
0 rounds: 0.809271, without momentum 0.809271
8 rounds: 0.176628, without momentum 0.245847
32 rounds: 0.120978, without momentum 0.176067
128 rounds: 0.095791, without momentum 0.126202
```
<!-- /example -->

### Example 3

The start and the seed.

<!-- example: NodeA/reference/synthesis/GriffinLimOptions_3.cpp -->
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
  // How far the spectrogram of the rebuilt sound is from the one given, as a share of it.
  const auto distance = [](const pluss::Series& rebuilt, const pluss::Series& target) {
    const pluss::Series again = sonic::spectrogram(rebuilt, {.n_fft = 256, .power = 1.0});
    return ((again - target).abs().sum() / target.sum()).item<float>();
  };
  const pluss::Series wave = tone(440.0, 4000) + tone(1230.0, 4000);
  const pluss::Series magnitude = sonic::spectrogram(wave, {.n_fft = 256, .power = 1.0});

  // A start from zero phase needs no seed; the same seed gives the same result.
  const sonic::GriffinLimOptions zero{.random_start = false, .length = 4000};
  std::cout << "zero start " << distance(sonic::griffin_lim(magnitude, {.n_fft = 256, .power = 1.0}, zero), magnitude) << "\n";

  const auto a = sonic::griffin_lim(magnitude, {.n_fft = 256, .power = 1.0}, {.seed = 11});
  const auto b = sonic::griffin_lim(magnitude, {.n_fft = 256, .power = 1.0}, {.seed = 11});
  std::cout << "same seed, same sound: " << ((a - b).abs().max().item<float>() == 0.0f) << "\n";
}
```

Output

```text
zero start 0.191433
same seed, same sound: 1
```
<!-- /example -->

## See Also

- [`griffin_lim`](griffin_lim.md)
