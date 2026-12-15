<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: cabce693216d -->

# `pluss::ai::sonic::AudioFolder::sample_rate`

[Back to `pluss::ai::sonic::AudioFolder`](../AudioFolder.md)

The rate of every clip the dataset gives.

## Signature

```cpp
std::int64_t pluss::ai::sonic::AudioFolder::sample_rate() const noexcept;
```

## What It Does

The rate set in the options, or else the one rate all the files share.

## Parameters

It takes none.

## Returns

Samples a second.

## Errors

It does not fail.

## Practical Examples

### Example 1

The files' own rate.

<!-- example: NodeA/reference/datasets/sample_rate_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <filesystem>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

// Two classes of half-second sounds at 8000 samples a second, written as WAV files.
void make_sounds() {
  std::filesystem::create_directories("sounds/high");
  std::filesystem::create_directories("sounds/low");
  sonic::save("sounds/high/1.wav", tone(2000.0, 4000).reshape({1, 4000}), 8000);
  sonic::save("sounds/low/1.wav", tone(200.0, 4000).reshape({1, 4000}), 8000);
  sonic::save("sounds/low/2.wav", tone(300.0, 3000).reshape({1, 3000}), 8000);
}

int main() {
  make_sounds();
  const sonic::AudioFolder folder("sounds");
  std::cout << folder.sample_rate() << "\n";
}
```

Output

```text
8000
```
<!-- /example -->

### Example 2

A rate set in the options.

<!-- example: NodeA/reference/datasets/sample_rate_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <filesystem>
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

// Two classes of half-second sounds at 8000 samples a second, written as WAV files.
void make_sounds() {
  std::filesystem::create_directories("sounds/high");
  std::filesystem::create_directories("sounds/low");
  sonic::save("sounds/high/1.wav", tone(2000.0, 4000).reshape({1, 4000}), 8000);
  sonic::save("sounds/low/1.wav", tone(200.0, 4000).reshape({1, 4000}), 8000);
  sonic::save("sounds/low/2.wav", tone(300.0, 3000).reshape({1, 3000}), 8000);
}

int main() {
  make_sounds();
  const sonic::AudioFolder folder("sounds", {.sample_rate = 16000});
  std::cout << folder.sample_rate() << ": " << shape(folder.get(0).at(0)) << "\n";
}
```

Output

```text
16000: [1, 1, 8000]
```
<!-- /example -->

### Example 3

Passing it on.

<!-- example: NodeA/reference/datasets/sample_rate_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <filesystem>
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

// Two classes of half-second sounds at 8000 samples a second, written as WAV files.
void make_sounds() {
  std::filesystem::create_directories("sounds/high");
  std::filesystem::create_directories("sounds/low");
  sonic::save("sounds/high/1.wav", tone(2000.0, 4000).reshape({1, 4000}), 8000);
  sonic::save("sounds/low/1.wav", tone(200.0, 4000).reshape({1, 4000}), 8000);
  sonic::save("sounds/low/2.wav", tone(300.0, 3000).reshape({1, 3000}), 8000);
}

int main() {
  make_sounds();
  const sonic::AudioFolder folder("sounds");
  // What features need to know.
  const pluss::Series mel = sonic::mel_spectrogram(folder.get(0).at(0), folder.sample_rate(), {.n_fft = 256}, {.n_mels = 20});
  std::cout << shape(mel) << "\n";
}
```

Output

```text
[1, 1, 20, 32]
```
<!-- /example -->

## See Also

- [`AudioFolderOptions`](../AudioFolderOptions.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="get.html">
    <span class="label">Previous</span>
    <span class="title">get</span>
  </a>
  <a class="next-link" href="size.html">
    <span class="label">Next</span>
    <span class="title">size</span>
  </a>
</div>
<!-- apiref:nav:end -->
