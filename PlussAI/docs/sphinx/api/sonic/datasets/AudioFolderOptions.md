# `pluss::ai::sonic::AudioFolderOptions`

How clips are prepared by [`AudioFolder`](AudioFolder.md) and [`read_input`](read_input.md).

## Fields

### `sample_rate`

`std::int64_t`, default 0. Resample every file to this rate. 0 keeps the files' own, which `AudioFolder` then requires to agree.

### `samples`

`std::int64_t`, default 0. Cut or pad with silence to this many samples so that clips batch. 0 keeps each length.

### `mono`

`bool`, default `true`. Average the channels into one.

### `transform`

`std::function<pluss::Series(const pluss::Series&)>`, empty by default. Applied to each clip last, for features or augmentation.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeA/reference/datasets/AudioFolderOptions_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::AudioFolderOptions o;
  std::cout << "rate " << o.sample_rate << ", samples " << o.samples << ", mono " << o.mono << ", transform " << static_cast<bool>(o.transform) << "\n";
}
```

Output

```text
rate 0, samples 0, mono 1, transform 0
```
<!-- /example -->

### Example 2

Mono and stereo.

<!-- example: NodeA/reference/datasets/AudioFolderOptions_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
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

int main() {
  // Two channels kept, or averaged into one.
  const pluss::Series stereo = tone(440.0, 800).reshape({1, 800}).expand({2, 800});
  sonic::save("stereo.wav", stereo, 8000);
  std::cout << shape(sonic::read_input("stereo.wav")) << "\n";
  std::cout << shape(sonic::read_input("stereo.wav", {.mono = false})) << "\n";
}
```

Output

```text
[1, 800]
[2, 800]
```
<!-- /example -->

### Example 3

Rate, length and transform together.

<!-- example: NodeA/reference/datasets/AudioFolderOptions_3.cpp -->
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
  make_sounds();  // the third file is shorter than the others
  const sonic::AudioFolder folder("sounds", {.sample_rate = 4000, .samples = 1500,
                                             .transform = [](const pluss::Series& x) { return sonic::gain(x, -6.0); }});
  for (std::int64_t i = 0; i < folder.size(); ++i) {
    const pluss::Series clip = folder.get(i).at(0);
    std::cout << shape(clip) << " height " << clip.abs().max().item<float>() << "\n";
  }
}
```

Output

```text
[1, 1, 1500] height 0.117085
[1, 1, 1500] height 0.250546
[1, 1, 1500] height 0.250465
```
<!-- /example -->

## See Also

- [`AudioFolder`](AudioFolder.md)
- [`read_input`](read_input.md)
