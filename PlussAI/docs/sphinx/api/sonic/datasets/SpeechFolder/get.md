<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 12389fedf103 -->

# `pluss::ai::sonic::SpeechFolder::get`

[Back to `pluss::ai::sonic::SpeechFolder`](../SpeechFolder.md)

Reads one sample.

## Signature

```cpp
pluss::loader::DataBatch pluss::ai::sonic::SpeechFolder::get(std::int64_t index) const override;
```

## What It Does

Reads the recording, resamples and pads it, and returns it with its transcript as class numbers.

## Parameters

`std::int64_t index`
: From 0 to `size() - 1`.

## Returns

Four fields: the clip `[1, 1, samples]`, the class numbers `[1, longest]`, the clip's own length `[1]` and the transcript's length `[1]`.

## Errors

A `pluss::Error` when `index` is out of range or the file cannot be read.

## Practical Examples

### Example 1

The four fields.

<!-- example: NodeA/reference/datasets/sget_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>
#include <string>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// The shape as text, e.g. [2, 40, 51].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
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
  const auto sample = folder.get(0);
  std::cout << "clip " << shape(sample.at(0)) << "\n";
  std::cout << "letters " << values(sample.at(1)) << "\n";
  std::cout << "heard " << sample.at(2).items<std::int64_t>()[0] << " samples, " << sample.at(3).items<std::int64_t>()[0] << " letters\n";
}
```

Output

```text
clip [1, 1, 4000]
letters 7 15 27 12 5 6 20
heard 4000 samples, 7 letters
```
<!-- /example -->

### Example 2

Padding.

<!-- example: NodeA/reference/datasets/sget_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>
#include <string>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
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
  // The shorter recording is padded; its true length and text length say where it ends.
  const auto sample = folder.get(1);
  const auto count = sample.at(3).items<std::int64_t>()[0];
  std::cout << sample.at(2).items<std::int64_t>()[0] << " of " << sample.at(0).size(-1) << " samples\n";
  std::cout << count << " of " << sample.at(1).size(-1) << " letter places\n";
  std::cout << values(sample.at(1)) << "\n";
}
```

Output

```text
2400 of 4000 samples
4 of 7 letter places
19 20 15 16 0 0 0
```
<!-- /example -->

### Example 3

An index out of range.

<!-- example: NodeA/reference/datasets/sget_3.cpp -->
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
  try {
    folder.get(-1);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
```

Output

```text
sonic::SpeechFolder::get: index out of range. A position counts from 0 up to the length minus 1; size() gives the length.
```
<!-- /example -->

## See Also

- [`texts`](texts.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="files.html">
    <span class="label">Previous</span>
    <span class="title">files</span>
  </a>
  <a class="next-link" href="size.html">
    <span class="label">Next</span>
    <span class="title">size</span>
  </a>
</div>
<!-- apiref:nav:end -->
