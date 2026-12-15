# `pluss::ai::sonic::AudioFolder`

A dataset of sound files sorted into one folder per class.

## Signature

```cpp
explicit pluss::ai::sonic::AudioFolder::AudioFolder(
    const std::string& root, pluss::ai::sonic::AudioFolderOptions options = {});
```

## Construction

Point it at a folder whose subfolders are the classes, such as `root/dog/1.wav` and `root/rain/7.wav`. WAV files are found at any depth below a class. Construction lists the files; their sound is read when a sample is asked for. It raises a `pluss::Error` when the folder is missing, has no subfolders, a class has no WAV file, or, without `options.sample_rate`, the files differ in rate.

## State

Classes are the subfolder names in sorted order, and files are sorted within each.

## Methods

| Method | What it gives |
| --- | --- |
| [`size`](AudioFolder/size.md) | The number of clips. |
| [`get`](AudioFolder/get.md) | One clip and its class number. |
| [`classes`](AudioFolder/classes.md) | The class names. |
| [`files`](AudioFolder/files.md) | The files, in order. |
| [`sample_rate`](AudioFolder/sample_rate.md) | The rate of every clip. |

## Changelog

- **0.0.7** -- first documented.

## Practical Examples

### Example 1

Listing a folder.

<!-- example: NodeA/reference/datasets/AudioFolder_1.cpp -->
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
  const sonic::AudioFolder folder("sounds", {.samples = 4000});

  std::cout << folder.size() << " clips at " << folder.sample_rate() << "\n";
  for (const auto& name : folder.classes()) std::cout << name << "\n";
}
```

Output

```text
3 clips at 8000
high
low
```
<!-- /example -->

### Example 2

Batches.

<!-- example: NodeA/reference/datasets/AudioFolder_2.cpp -->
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
  // In batches, with a loader.
  make_sounds();
  const sonic::AudioFolder folder("sounds", {.samples = 4000});
  pluss::loader::DataLoader loader(folder, {.batch_size = 2});
  for (const auto& batch : loader) {
    std::cout << "clips " << shape(batch.at(0)) << " labels " << shape(batch.at(1)) << "\n";
  }
}
```

Output

```text
clips [2, 1, 4000] labels [2]
clips [1, 1, 4000] labels [1]
```
<!-- /example -->

### Example 3

Folders that are refused.

<!-- example: NodeA/reference/datasets/AudioFolder_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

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

// Two classes of half-second sounds at 8000 samples a second, written as WAV files.
void make_sounds() {
  std::filesystem::create_directories("sounds/high");
  std::filesystem::create_directories("sounds/low");
  sonic::save("sounds/high/1.wav", tone(2000.0, 4000).reshape({1, 4000}), 8000);
  sonic::save("sounds/low/1.wav", tone(200.0, 4000).reshape({1, 4000}), 8000);
  sonic::save("sounds/low/2.wav", tone(300.0, 3000).reshape({1, 3000}), 8000);
}

int main() {
  const auto attempt = [](const std::string& root) {
    try {
      const sonic::AudioFolder folder(root);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt("nowhere");
  std::filesystem::create_directories("empty");
  attempt("empty");
  make_sounds();
  sonic::save("sounds/low/3.wav", tone(200.0, 1600).reshape({1, 1600}), 16000);
  attempt("sounds");
}
```

Output

```text
sonic::AudioFolder: no folder nowhere
sonic::AudioFolder: empty has no class subfolders
sonic::AudioFolder: sounds/low/3.wav is not at 8000 Hz like sounds/high/1.wav; set options.sample_rate to resample them to one rate.
```
<!-- /example -->

## See Also

- [`AudioFolderOptions`](AudioFolderOptions.md)
- [`SpeechFolder`](SpeechFolder.md)

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 1
:hidden:

AudioFolder/Introduction
AudioFolder/classes
AudioFolder/files
AudioFolder/get
AudioFolder/sample_rate
AudioFolder/size
```
<!-- apiref:toctree:end -->
