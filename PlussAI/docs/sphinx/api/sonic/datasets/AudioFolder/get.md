<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8e9aac611474 -->

# `pluss::ai::sonic::AudioFolder::get`

[Back to `pluss::ai::sonic::AudioFolder`](../AudioFolder.md)

Reads one sample.

## Signature

```cpp
pluss::loader::DataBatch pluss::ai::sonic::AudioFolder::get(std::int64_t index) const override;
```

## What It Does

Reads the file and prepares it with the options. A loader calls it for each sample of a batch.

## Parameters

`std::int64_t index`
: From 0 to `size() - 1`.

## Returns

Two fields: the clip `[1, channels, samples]` and the class number `[1]`.

## Errors

A `pluss::Error` when `index` is out of range or the file cannot be read.

## Practical Examples

### Example 1

One sample.

<!-- example: NodeA/reference/datasets/get_1.cpp -->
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
  const auto sample = folder.get(0);
  std::cout << shape(sample.at(0)) << " class " << sample.at(1).items<std::int64_t>()[0] << " = " << folder.classes()[0] << "\n";
}
```

Output

```text
[1, 1, 4000] class 0 = high
```
<!-- /example -->

### Example 2

Lengths as recorded.

<!-- example: NodeA/reference/datasets/get_2.cpp -->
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
  // Without `samples` each clip keeps its own length.
  for (std::int64_t i = 0; i < folder.size(); ++i) std::cout << folder.get(i).at(0).size(-1) << "\n";
}
```

Output

```text
4000
4000
3000
```
<!-- /example -->

### Example 3

An index past the end.

<!-- example: NodeA/reference/datasets/get_3.cpp -->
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
  try {
    folder.get(folder.size());
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
```

Output

```text
sonic::AudioFolder::get: index out of range. A position counts from 0 up to the length minus 1; size() gives the length.
```
<!-- /example -->

## See Also

- [`size`](size.md)
- [`files`](files.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="files.html">
    <span class="label">Previous</span>
    <span class="title">files</span>
  </a>
  <a class="next-link" href="sample_rate.html">
    <span class="label">Next</span>
    <span class="title">sample_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
