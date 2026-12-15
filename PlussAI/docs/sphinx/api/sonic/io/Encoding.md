# `pluss::ai::sonic::Encoding`

How samples are stored in a WAV file. [`save`](save.md) takes one; [`info`](info.md) reports one.

Fewer bits make a smaller file and a coarser sound. Use `Pcm16` for ordinary recordings, `Pcm24` or `Float32` for
material you will process further, and `Same` to leave the choice to the waveform's type.

## Fields

| Value | Stored as | Bytes per sample |
| --- | --- | --- |
| `Same` | follows the waveform's type, when saving | |
| `Pcm8` | unsigned 8-bit integer | 1 |
| `Pcm16` | signed 16-bit integer | 2 |
| `Pcm24` | signed 24-bit integer | 3 |
| `Pcm32` | signed 32-bit integer | 4 |
| `Float32` | 32-bit floating point | 4 |
| `Float64` | 64-bit floating point | 8 |

## Practical Examples

### Example 1

Every stored encoding, with the size of a file of 1000 samples.

<!-- example: NodeA/reference/io/Encoding_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <filesystem>
#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;
std::string name(sonic::Encoding e) {
  switch (e) {
    case sonic::Encoding::Same: return "Same";
    case sonic::Encoding::Pcm8: return "Pcm8";
    case sonic::Encoding::Pcm16: return "Pcm16";
    case sonic::Encoding::Pcm24: return "Pcm24";
    case sonic::Encoding::Pcm32: return "Pcm32";
    case sonic::Encoding::Float32: return "Float32";
    case sonic::Encoding::Float64: return "Float64";
  }
  return "?";
}

int main() {
  const pluss::Series wave = pluss::series::zeros({1, 1000}, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  for (const auto e : {sonic::Encoding::Pcm8, sonic::Encoding::Pcm16, sonic::Encoding::Pcm24,
                       sonic::Encoding::Pcm32, sonic::Encoding::Float32, sonic::Encoding::Float64}) {
    sonic::save("x.wav", wave, 8000, e);
    std::cout << name(sonic::info("x.wav").encoding) << " " << std::filesystem::file_size("x.wav") << " bytes\n";
  }
}
```

Output

```text
Pcm8 1044 bytes
Pcm16 2044 bytes
Pcm24 3044 bytes
Pcm32 4044 bytes
Float32 4044 bytes
Float64 8044 bytes
```
<!-- /example -->

### Example 2

What `Same` chooses, read back from the file.

<!-- example: NodeA/reference/io/Encoding_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;
std::string name(sonic::Encoding e) {
  switch (e) {
    case sonic::Encoding::Same: return "Same";
    case sonic::Encoding::Pcm8: return "Pcm8";
    case sonic::Encoding::Pcm16: return "Pcm16";
    case sonic::Encoding::Pcm24: return "Pcm24";
    case sonic::Encoding::Pcm32: return "Pcm32";
    case sonic::Encoding::Float32: return "Float32";
    case sonic::Encoding::Float64: return "Float64";
  }
  return "?";
}

int main() {
  // Same is the default: the waveform's type decides, and the file records what was chosen.
  const pluss::Series wave = pluss::make_series({0.0f, 0.5f});
  sonic::save("float.wav", wave, 8000, sonic::Encoding::Same);
  sonic::save("short.wav", wave.to(pluss::ScalarType::Int16), 8000);

  std::cout << name(sonic::info("float.wav").encoding) << "\n";
  std::cout << name(sonic::info("short.wav").encoding) << "\n";
}
```

Output

```text
Float32
Pcm16
```
<!-- /example -->

### Example 3

Rewrite a floating file as 16-bit.

<!-- example: NodeA/reference/io/Encoding_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;
std::string name(sonic::Encoding e) {
  switch (e) {
    case sonic::Encoding::Same: return "Same";
    case sonic::Encoding::Pcm8: return "Pcm8";
    case sonic::Encoding::Pcm16: return "Pcm16";
    case sonic::Encoding::Pcm24: return "Pcm24";
    case sonic::Encoding::Pcm32: return "Pcm32";
    case sonic::Encoding::Float32: return "Float32";
    case sonic::Encoding::Float64: return "Float64";
  }
  return "?";
}

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  using pluss::tils::OutputEngine;
  return x.is_floating_point()
             ? OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ")
             : OutputEngine::join(x.to(pluss::ScalarType::Int64).flatten().items<std::int64_t>(), " ");
}

int main() {
  // Re-write a file in a smaller encoding.
  sonic::save("master.wav", pluss::make_series({0.25f, -0.25f}), 48000);
  const sonic::Audio audio = sonic::load("master.wav");

  sonic::save("small.wav", audio.waveform, audio.sample_rate, sonic::Encoding::Pcm16);

  std::cout << name(sonic::info("master.wav").encoding) << " -> " << name(sonic::info("small.wav").encoding) << "\n";
  std::cout << values(sonic::load("small.wav").waveform) << "\n";
}
```

Output

```text
Float32 -> Pcm16
0.25 -0.25
```
<!-- /example -->

## See Also

- [`save`](save.md)
- [`info`](info.md)
