<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 59259c283f48 -->

# `pluss::ai::sonic::AudioFolder::size`

[Back to `pluss::ai::sonic::AudioFolder`](../AudioFolder.md)

How many clips there are.

## Signature

```cpp
std::int64_t pluss::ai::sonic::AudioFolder::size() const override;
```

## What It Does

Counts every WAV file under every class.

## Parameters

It takes none.

## Returns

The count.

## Errors

It does not fail.

## Practical Examples

### Example 1

The count.

<!-- example: NodeA/reference/datasets/size_1.cpp -->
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
  std::cout << folder.size() << "\n";
}
```

Output

```text
3
```
<!-- /example -->

### Example 2

Walking the samples.

<!-- example: NodeA/reference/datasets/size_2.cpp -->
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
  for (std::int64_t i = 0; i < folder.size(); ++i) std::cout << folder.get(i).at(1).items<std::int64_t>()[0] << " ";
  std::cout << "\n";
}
```

Output

```text
0 1 1
```
<!-- /example -->

### Example 3

With a loader.

<!-- example: NodeA/reference/datasets/size_3.cpp -->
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
  pluss::loader::DataLoader loader(folder, {.batch_size = 1});
  std::int64_t batches = 0;
  for (const auto& batch : loader) batches += 1;
  std::cout << folder.size() << " clips in " << batches << " batches of one\n";
}
```

Output

```text
3 clips in 3 batches of one
```
<!-- /example -->

## See Also

- [`get`](get.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sample_rate.html">
    <span class="label">Previous</span>
    <span class="title">sample_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
