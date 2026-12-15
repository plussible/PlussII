<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 98eb1cf9cdbd -->

# `pluss::ai::sonic::AudioFolder::files`

[Back to `pluss::ai::sonic::AudioFolder`](../AudioFolder.md)

The files, in sample order.

## Signature

```cpp
const std::vector<std::string>& pluss::ai::sonic::AudioFolder::files() const noexcept;
```

## What It Does

Sample `i` comes from `files()[i]`. Use it to find the recording behind a wrong prediction.

## Parameters

It takes none.

## Returns

A reference to the paths.

## Errors

It does not fail.

## Practical Examples

### Example 1

The list.

<!-- example: NodeA/reference/datasets/files_1.cpp -->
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
  for (const auto& file : folder.files()) std::cout << file << "\n";
}
```

Output

```text
sounds/high/1.wav
sounds/low/1.wav
sounds/low/2.wav
```
<!-- /example -->

### Example 2

Looking at one file.

<!-- example: NodeA/reference/datasets/files_2.cpp -->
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
  // The file behind a sample.
  std::cout << folder.files()[2] << ": " << sonic::info(folder.files()[2]).samples << " samples\n";
}
```

Output

```text
sounds/low/2.wav: 3000 samples
```
<!-- /example -->

### Example 3

One file per sample.

<!-- example: NodeA/reference/datasets/files_3.cpp -->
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
  std::cout << (folder.files().size() == static_cast<std::size_t>(folder.size())) << "\n";
}
```

Output

```text
1
```
<!-- /example -->

## See Also

- [`get`](get.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="classes.html">
    <span class="label">Previous</span>
    <span class="title">classes</span>
  </a>
  <a class="next-link" href="get.html">
    <span class="label">Next</span>
    <span class="title">get</span>
  </a>
</div>
<!-- apiref:nav:end -->
