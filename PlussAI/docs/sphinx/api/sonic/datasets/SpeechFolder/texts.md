<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 959259148b1d -->

# `pluss::ai::sonic::SpeechFolder::texts`

[Back to `pluss::ai::sonic::SpeechFolder`](../SpeechFolder.md)

The transcripts, in sample order.

## Signature

```cpp
const std::vector<std::string>& pluss::ai::sonic::SpeechFolder::texts() const noexcept;
```

## What It Does

Each transcript is the first line of its text file, without trailing spaces.

## Parameters

It takes none.

## Returns

A reference to the texts.

## Errors

It does not fail.

## Practical Examples

### Example 1

The list.

<!-- example: NodeA/reference/datasets/texts_1.cpp -->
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
  for (const auto& text : folder.texts()) std::cout << text << "\n";
}
```

Output

```text
go left
Stop
```
<!-- /example -->

### Example 2

Case is kept here.

<!-- example: NodeA/reference/datasets/texts_2.cpp -->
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
  // The transcripts as they are in the files, against what the classes decode to.
  const sonic::Alphabet alphabet;
  for (const auto& text : folder.texts()) std::cout << text << " -> " << alphabet.decode(alphabet.encode(text)) << "\n";
}
```

Output

```text
go left -> go left
Stop -> stop
```
<!-- /example -->

### Example 3

Scoring.

<!-- example: NodeA/reference/datasets/texts_3.cpp -->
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
  // The truth to score a recogniser against.
  std::cout << sonic::word_errors({"go left", "stop"}, folder.texts()) << "\n";
}
```

Output

```text
0.333333
```
<!-- /example -->

## See Also

- [`files`](files.md)
- [`word_errors`](../../text/word_errors.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="size.html">
    <span class="label">Previous</span>
    <span class="title">size</span>
  </a>
</div>
<!-- apiref:nav:end -->
