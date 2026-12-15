# `pluss::ai::sonic::Audio`

A waveform together with its sample rate. [`load`](load.md) returns one.

The samples alone do not say how fast they are to be played, so the two travel together. It is a plain value: you can
make one yourself, copy it, or take it apart with a structured binding.

## Fields

### `waveform`

`pluss::Series`, empty by default. The samples, `[channels, samples]` when loaded from a file.

### `sample_rate`

`std::int64_t`, default 0. How many samples of each channel make one second. Pass it on to every call that needs to
know about time or frequency.

## Practical Examples

### Example 1

Channels, samples and duration of a loaded sound.

<!-- example: NodeA/reference/io/Audio_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  sonic::save("half.wav", pluss::series::zeros({2, 4000}, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)), 8000);

  const sonic::Audio audio = sonic::load("half.wav");

  std::cout << "channels " << audio.waveform.size(0) << "\n";
  std::cout << "samples " << audio.waveform.size(-1) << "\n";
  std::cout << "seconds " << static_cast<double>(audio.waveform.size(-1)) / audio.sample_rate << "\n";
}
```

Output

```text
channels 2
samples 4000
seconds 0.5
```
<!-- /example -->

### Example 2

Make one yourself, save it and read it back.

<!-- example: NodeA/reference/io/Audio_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <string>
#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  using pluss::tils::OutputEngine;
  return x.is_floating_point()
             ? OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ")
             : OutputEngine::join(x.to(pluss::ScalarType::Int64).flatten().items<std::int64_t>(), " ");
}

int main() {
  // Build one yourself to keep a waveform and its rate together.
  const sonic::Audio click{pluss::make_series({1.0f, 0.0f, 0.0f}).reshape({1, 3}), 16000};

  sonic::save("click.wav", click.waveform, click.sample_rate);
  const sonic::Audio again = sonic::load("click.wav");

  std::cout << values(again.waveform) << " at " << again.sample_rate << "\n";
}
```

Output

```text
1 0 0 at 16000
```
<!-- /example -->

### Example 3

Take it apart, and pick out each channel.

<!-- example: NodeA/reference/io/Audio_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <string>
#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  using pluss::tils::OutputEngine;
  return x.is_floating_point()
             ? OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ")
             : OutputEngine::join(x.to(pluss::ScalarType::Int64).flatten().items<std::int64_t>(), " ");
}

int main() {
  sonic::save("pair.wav", pluss::make_series({0.1f, 0.2f, 0.3f, 0.4f}).reshape({2, 2}), 8000);

  const auto [waveform, sample_rate] = sonic::load("pair.wav");

  std::cout << "left  " << values(waveform.select(0, 0)) << "\n";
  std::cout << "right " << values(waveform.select(0, 1)) << "\n";
  std::cout << "rate  " << sample_rate << "\n";
}
```

Output

```text
left  0.1 0.2
right 0.3 0.4
rate  8000
```
<!-- /example -->

## See Also

- [`load`](load.md)
- [`save`](save.md)
