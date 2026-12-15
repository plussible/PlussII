# `pluss::ai::sonic::SpeechFolderOptions`

How [`SpeechFolder`](SpeechFolder.md) prepares recordings and transcripts.

## Fields

### `sample_rate`

`std::int64_t`, default 16000. Every file is resampled to this.

### `samples`

`std::int64_t`, default 0, meaning the longest clip in the folder. Clips are padded or cut to this.

### `alphabet`

`pluss::ai::sonic::Alphabet`, the default one. Turns transcripts into class numbers.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeA/reference/datasets/SpeechFolderOptions_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::SpeechFolderOptions o;
  std::cout << o.sample_rate << " Hz, samples " << o.samples << ", " << o.alphabet.classes() << " classes\n";
}
```

Output

```text
16000 Hz, samples 0, 29 classes
```
<!-- /example -->

### Example 2

Clip length.

<!-- example: NodeA/reference/datasets/SpeechFolderOptions_2.cpp -->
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
  const sonic::SpeechFolder longest("speech", {.sample_rate = 8000});
  const sonic::SpeechFolder fixed("speech", {.sample_rate = 8000, .samples = 3000});
  std::cout << shape(longest.get(1).at(0)) << " " << shape(fixed.get(1).at(0)) << "\n";
  std::cout << shape(sonic::SpeechFolder("speech").get(0).at(0)) << " at the default rate\n";
}
```

Output

```text
[1, 1, 4000] [1, 1, 3000]
[1, 1, 8000] at the default rate
```
<!-- /example -->

### Example 3

An alphabet that is too small.

<!-- example: NodeA/reference/datasets/SpeechFolderOptions_3.cpp -->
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
  // An alphabet must have every character of the transcripts.
  make_speech();
  try {
    const sonic::SpeechFolder folder("speech", {.sample_rate = 8000, .alphabet = sonic::Alphabet("abc ")});
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
```

Output

```text
sonic::Alphabet: 'g' in "go left" is not one of the letters "abc ". Give an alphabet that has it, or clean the transcripts.
```
<!-- /example -->

## See Also

- [`SpeechFolder`](SpeechFolder.md)
- [`Alphabet`](../text/Alphabet.md)
