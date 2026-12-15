# `pluss::ai::sonic::SpeechFolder`

A dataset of recordings with their transcripts.

## Signature

```cpp
explicit pluss::ai::sonic::SpeechFolder::SpeechFolder(
    const std::string& root, pluss::ai::sonic::SpeechFolderOptions options = {});
```

## Construction

Point it at a folder where each `7.wav` has a `7.txt` beside it holding one line of text. Construction reads every transcript; sound is read when a sample is asked for. It raises a `pluss::Error` when the folder is missing or has no WAV file, a transcript is missing or has a character outside the alphabet, or all transcripts are empty.

## State

Files are in sorted order. Audio is made mono.

## Methods

| Method | What it gives |
| --- | --- |
| [`size`](SpeechFolder/size.md) | The number of recordings. |
| [`get`](SpeechFolder/get.md) | One sample with what a CTC loss needs. |
| [`files`](SpeechFolder/files.md) | The files, in order. |
| [`texts`](SpeechFolder/texts.md) | Their transcripts. |

## Changelog

- **0.0.7** -- first documented.

## Practical Examples

### Example 1

Recordings and their text.

<!-- example: NodeA/reference/datasets/SpeechFolder_1.cpp -->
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

  for (std::int64_t i = 0; i < folder.size(); ++i) std::cout << folder.files()[i] << ": " << folder.texts()[i] << "\n";
}
```

Output

```text
speech/1.wav: go left
speech/2.wav: Stop
```
<!-- /example -->

### Example 2

Batches.

<!-- example: NodeA/reference/datasets/SpeechFolder_2.cpp -->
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
  // In batches: the four fields a CTC loss needs.
  pluss::loader::DataLoader loader(folder, {.batch_size = 2});
  for (const auto& batch : loader) {
    for (std::size_t f = 0; f < batch.size(); ++f) std::cout << shape(batch.at(f)) << "\n";
  }
}
```

Output

```text
[2, 1, 4000]
[2, 7]
[2]
[2]
```
<!-- /example -->

### Example 3

Folders that are refused.

<!-- example: NodeA/reference/datasets/SpeechFolder_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

int main() {
  const auto attempt = [] {
    try {
      const sonic::SpeechFolder folder("speech", {.sample_rate = 8000});
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt();
  std::filesystem::create_directories("speech");
  attempt();
  sonic::save("speech/1.wav", tone(300.0, 800).reshape({1, 800}), 8000);
  attempt();
}
```

Output

```text
sonic::SpeechFolder: no folder speech
sonic::SpeechFolder: no WAV files in speech
sonic::SpeechFolder: speech/1.wav has no transcript speech/1.txt
```
<!-- /example -->

## See Also

- [`SpeechFolderOptions`](SpeechFolderOptions.md)
- [`ctc_decode`](../text/ctc_decode.md)

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 1
:hidden:

SpeechFolder/Introduction
SpeechFolder/files
SpeechFolder/get
SpeechFolder/size
SpeechFolder/texts
```
<!-- apiref:toctree:end -->
