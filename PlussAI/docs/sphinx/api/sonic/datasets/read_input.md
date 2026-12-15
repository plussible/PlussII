<!-- pluss-hand-authored -->

# `pluss::ai::sonic::read_input`

Reads one sound file the way the datasets do.

## Signature

```cpp
pluss::Series pluss::ai::sonic::read_input(
    const std::string& file, const pluss::ai::sonic::AudioFolderOptions& options = {}, std::int64_t* rate = nullptr);
```

## What It Does

Loads a WAV file as Float32 in -1..1 and applies the options: average to mono, resample, cut or pad, then your
transform. Use it to prepare a new clip for a model exactly as its training clips were prepared. To get a file as it is,
use [`load`](../io/load.md).

## Parameters

`const std::string& file`
: The WAV file.

`const pluss::ai::sonic::AudioFolderOptions& options`
: See [`AudioFolderOptions`](AudioFolderOptions.md).

`std::int64_t* rate`
: When given, receives the clip's sample rate after resampling.

## Returns

`[channels, samples]`, or what the transform returns.

## Errors

A `pluss::Error` when the file cannot be read.

## Practical Examples

### Example 1

A clip and its rate.

<!-- example: NodeA/reference/datasets/read_input_1.cpp -->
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
  sonic::save("clip.wav", tone(440.0, 4000).reshape({1, 4000}), 8000);

  std::int64_t rate = 0;
  const pluss::Series clip = sonic::read_input("clip.wav", {}, &rate);

  std::cout << shape(clip) << " " << clip.dtype() << " at " << rate << "\n";
}
```

Output

```text
[1, 4000] float32 at 8000
```
<!-- /example -->

### Example 2

Resampling, fixed length and a transform.

<!-- example: NodeA/reference/datasets/read_input_2.cpp -->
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
  sonic::save("clip.wav", tone(440.0, 4000).reshape({1, 4000}), 8000);

  std::int64_t rate = 0;
  std::cout << shape(sonic::read_input("clip.wav", {.sample_rate = 16000}, &rate)) << " at " << rate << "\n";
  std::cout << shape(sonic::read_input("clip.wav", {.samples = 6000})) << "\n";
  std::cout << shape(sonic::read_input("clip.wav", {.samples = 1000})) << "\n";
  const pluss::Series features = sonic::read_input(
      "clip.wav", {.transform = [](const pluss::Series& x) { return sonic::mel_spectrogram(x, 8000, {.n_fft = 256}, {.n_mels = 20}); }});
  std::cout << shape(features) << "\n";
}
```

Output

```text
[1, 8000] at 16000
[1, 6000]
[1, 1000]
[1, 20, 32]
```
<!-- /example -->

### Example 3

A missing file.

<!-- example: NodeA/reference/datasets/read_input_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  try {
    sonic::read_input("missing.wav");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
```

Output

```text
sonic: cannot open 'missing.wav'.
```
<!-- /example -->

## See Also

- [`AudioFolderOptions`](AudioFolderOptions.md)
- [`load`](../io/load.md)
