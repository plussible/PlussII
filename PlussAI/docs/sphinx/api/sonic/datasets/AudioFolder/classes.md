<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 459a6d2bafd2 -->

# `pluss::ai::sonic::AudioFolder::classes`

[Back to `pluss::ai::sonic::AudioFolder`](../AudioFolder.md)

The class names.

## Signature

```cpp
const std::vector<std::string>& pluss::ai::sonic::AudioFolder::classes() const noexcept;
```

## What It Does

The names of the subfolders in sorted order. A sample's class number is a position in this list.

## Parameters

It takes none.

## Returns

A reference to the names.

## Errors

It does not fail.

## Practical Examples

### Example 1

The names.

<!-- example: NodeA/reference/datasets/aclasses_1.cpp -->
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
  for (const auto& name : folder.classes()) std::cout << name << "\n";
}
```

Output

```text
high
low
```
<!-- /example -->

### Example 2

From number to name.

<!-- example: NodeA/reference/datasets/aclasses_2.cpp -->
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
  const auto label = folder.get(2).at(1).items<std::int64_t>()[0];
  std::cout << "sample 2 is " << folder.classes()[label] << "\n";
}
```

Output

```text
sample 2 is low
```
<!-- /example -->

### Example 3

Sizing a model.

<!-- example: NodeA/reference/datasets/aclasses_3.cpp -->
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
  // The size of a classifier's output.
  const pluss::Series scores = pluss::series::zeros({1, static_cast<std::int64_t>(folder.classes().size())});
  std::cout << scores.size(1) << " classes\n";
}
```

Output

```text
2 classes
```
<!-- /example -->

## See Also

- [`get`](get.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="Introduction.html">
    <span class="label">Previous</span>
    <span class="title">Introduction</span>
  </a>
  <a class="next-link" href="files.html">
    <span class="label">Next</span>
    <span class="title">files</span>
  </a>
</div>
<!-- apiref:nav:end -->
