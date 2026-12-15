<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0f0a06db6794 -->

# `pluss::ai::sonic::SpeechFolder::size`

[Back to `pluss::ai::sonic::SpeechFolder`](../SpeechFolder.md)

How many recordings there are.

## Signature

```cpp
std::int64_t pluss::ai::sonic::SpeechFolder::size() const override;
```

## What It Does

Counts the WAV files in the folder.

## Parameters

It takes none.

## Returns

The count.

## Errors

It does not fail.

## Practical Examples

### Example 1

The count.

<!-- example: NodeA/reference/datasets/ssize_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

// Two recordings at 8000 samples a second, each with what is said in it.
void make_speech() {
  std::filesystem::create_directories("speech");
  sonic::save("speech/1.wav", tone(300.0, 4000).reshape({1, 4000}), 8000);
  std::ofstream("speech/1.txt") << "go left\n";
  sonic::save("speech/2.wav", tone(500.0, 2400).reshape({1, 2400}), 8000);
  std::ofstream("speech/2.txt") << "Stop\n";
}

int main() {
  make_speech();
  const sonic::SpeechFolder folder("speech", {.sample_rate = 8000});
  std::cout << folder.size() << "\n";
}
```

Output

```text
2
```
<!-- /example -->

### Example 2

Walking the samples.

<!-- example: NodeA/reference/datasets/ssize_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

// Two recordings at 8000 samples a second, each with what is said in it.
void make_speech() {
  std::filesystem::create_directories("speech");
  sonic::save("speech/1.wav", tone(300.0, 4000).reshape({1, 4000}), 8000);
  std::ofstream("speech/1.txt") << "go left\n";
  sonic::save("speech/2.wav", tone(500.0, 2400).reshape({1, 2400}), 8000);
  std::ofstream("speech/2.txt") << "Stop\n";
}

int main() {
  make_speech();
  const sonic::SpeechFolder folder("speech", {.sample_rate = 8000});
  for (std::int64_t i = 0; i < folder.size(); ++i) std::cout << folder.get(i).at(3).items<std::int64_t>()[0] << " letters\n";
}
```

Output

```text
7 letters
4 letters
```
<!-- /example -->

### Example 3

With a loader.

<!-- example: NodeA/reference/datasets/ssize_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

// Two recordings at 8000 samples a second, each with what is said in it.
void make_speech() {
  std::filesystem::create_directories("speech");
  sonic::save("speech/1.wav", tone(300.0, 4000).reshape({1, 4000}), 8000);
  std::ofstream("speech/1.txt") << "go left\n";
  sonic::save("speech/2.wav", tone(500.0, 2400).reshape({1, 2400}), 8000);
  std::ofstream("speech/2.txt") << "Stop\n";
}

int main() {
  make_speech();
  const sonic::SpeechFolder folder("speech", {.sample_rate = 8000});
  pluss::loader::DataLoader loader(folder, {.batch_size = 1});
  std::int64_t batches = 0;
  for (const auto& batch : loader) batches += 1;
  std::cout << batches << " batches of one\n";
}
```

Output

```text
2 batches of one
```
<!-- /example -->

## See Also

- [`get`](get.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="get.html">
    <span class="label">Previous</span>
    <span class="title">get</span>
  </a>
  <a class="next-link" href="texts.html">
    <span class="label">Next</span>
    <span class="title">texts</span>
  </a>
</div>
<!-- apiref:nav:end -->
