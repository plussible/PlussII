<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 27d918dba932 -->

# `pluss::ai::sonic::SpeechFolder::files`

[Back to `pluss::ai::sonic::SpeechFolder`](../SpeechFolder.md)

The recordings, in sample order.

## Signature

```cpp
const std::vector<std::string>& pluss::ai::sonic::SpeechFolder::files() const noexcept;
```

## What It Does

Sample `i` comes from `files()[i]`.

## Parameters

It takes none.

## Returns

A reference to the paths.

## Errors

It does not fail.

## Practical Examples

### Example 1

The list.

<!-- example: NodeA/reference/datasets/sfiles_1.cpp -->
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
  for (const auto& file : folder.files()) std::cout << file << "\n";
}
```

Output

```text
speech/1.wav
speech/2.wav
```
<!-- /example -->

### Example 2

Looking at one file.

<!-- example: NodeA/reference/datasets/sfiles_2.cpp -->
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
  std::cout << sonic::info(folder.files()[0]).samples << " samples in " << folder.files()[0] << "\n";
}
```

Output

```text
4000 samples in speech/1.wav
```
<!-- /example -->

### Example 3

Extensions.

<!-- example: NodeA/reference/datasets/sfiles_3.cpp -->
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
  // Any WAV extension is picked up, in either case.
  make_speech();
  std::filesystem::rename("speech/2.wav", "speech/2.WAV");
  const sonic::SpeechFolder folder("speech", {.sample_rate = 8000});
  for (const auto& file : folder.files()) std::cout << file << "\n";
}
```

Output

```text
speech/1.wav
speech/2.WAV
```
<!-- /example -->

## See Also

- [`texts`](texts.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="Introduction.html">
    <span class="label">Previous</span>
    <span class="title">Introduction</span>
  </a>
  <a class="next-link" href="get.html">
    <span class="label">Next</span>
    <span class="title">get</span>
  </a>
</div>
<!-- apiref:nav:end -->
