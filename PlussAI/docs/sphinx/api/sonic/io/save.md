<!-- pluss-hand-authored -->

# `pluss::ai::sonic::save`

Writes a waveform to a WAV file.

## Signature

```cpp
void pluss::ai::sonic::save(
    const std::string& path, const pluss::Series& waveform, std::int64_t sample_rate,
    pluss::ai::sonic::Encoding encoding = pluss::ai::sonic::Encoding::Same);
```

## What It Does

Writes `[channels, samples]`, or `[samples]` as one channel, to `path`, replacing a file already there. The waveform may
live on any device; it is brought to the CPU for writing.

With the default encoding the file keeps the waveform's type. Name an [`Encoding`](Encoding.md) to store it another way.
Floating samples written to an integer encoding are read as -1..1: they are scaled to the encoding's full range and
rounded, and values outside the range are held at its ends. Floating encodings store values unchanged. Integer samples
are written only in the encoding that matches their type (UInt8 as `Pcm8`, Int16 as `Pcm16`, Int32 as `Pcm32` or
`Pcm24`); convert them to a floating type in -1..1 to store them another way.

## Parameters

`const std::string& path`
: Where to write. The folder must exist.

`const pluss::Series& waveform`
: `[channels, samples]` or `[samples]`, with 1 to 65535 channels.

`std::int64_t sample_rate`
: Samples per second, stored in the file. It must be positive.

`pluss::ai::sonic::Encoding encoding`
: How each sample is stored. `Same` (the default) follows the waveform: UInt8 gives `Pcm8`, Int16 `Pcm16`, Int32
  `Pcm32`, Float64 `Float64`, and Float32, Float16 and BFloat16 give `Float32`.

## Errors

A `pluss::Error` is raised for a shape that is not one or two dimensions, a channel count outside 1 to 65535, a sample
rate that is not positive, a type with no WAV form, integer samples named into a different encoding, NaN samples written
to an integer encoding, a result of 4 GB or more, and a path that cannot be written.

## Practical Examples

### Example 1

One channel from a one-dimensional Series, two from a two-dimensional one.

<!-- example: NodeA/reference/io/save_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <string>
#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  using pluss::tils::OutputEngine;
  return x.is_floating_point()
             ? OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ")
             : OutputEngine::join(x.to(pluss::ScalarType::Int64).flatten().items<std::int64_t>(), " ");
}

int main() {
  const pluss::Series mono = pluss::make_series({0.0f, 0.5f, -0.5f});
  const pluss::Series stereo = pluss::make_series({0.0f, 0.5f, -0.5f, 1.0f, -1.0f, 0.25f}).reshape({2, 3});

  sonic::save("mono.wav", mono, 8000);
  sonic::save("stereo.wav", stereo, 44100);

  for (const char* path : {"mono.wav", "stereo.wav"}) {
    const sonic::Audio audio = sonic::load(path);
    std::cout << path << " " << audio.sample_rate << " " << audio.waveform.sizes() << "\n";
    std::cout << values(audio.waveform) << "\n";
  }
}
```

Output

```text
mono.wav 8000 [1, 3]
0 0.5 -0.5
stereo.wav 44100 [2, 3]
0 0.5 -0.5 1 -1 0.25
```
<!-- /example -->

### Example 2

What `Same` writes for each waveform type.

<!-- example: NodeA/reference/io/save_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <string>
#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  using pluss::tils::OutputEngine;
  return x.is_floating_point()
             ? OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ")
             : OutputEngine::join(x.to(pluss::ScalarType::Int64).flatten().items<std::int64_t>(), " ");
}

int main() {
  // Without an encoding the file keeps the waveform's own type.
  const pluss::Series wave = pluss::make_series({0.0f, 0.5f});
  const struct {
    pluss::ScalarType type;
    pluss::Series samples;
  } cases[] = {
      {pluss::ScalarType::UInt8, pluss::make_series({128, 192}).to(pluss::ScalarType::UInt8)},
      {pluss::ScalarType::Int16, pluss::make_series({0, 16384}).to(pluss::ScalarType::Int16)},
      {pluss::ScalarType::Int32, pluss::make_series({0, 1073741824}).to(pluss::ScalarType::Int32)},
      {pluss::ScalarType::Float32, wave},
      {pluss::ScalarType::Float64, wave.to(pluss::ScalarType::Float64)},
      {pluss::ScalarType::Float16, wave.to(pluss::ScalarType::Float16)},
      {pluss::ScalarType::BFloat16, wave.to(pluss::ScalarType::BFloat16)},
  };
  for (const auto& c : cases) {
    sonic::save("kept.wav", c.samples, 8000);
    std::cout << c.type << " -> " << values(sonic::load("kept.wav", false).waveform) << "\n";
  }
}
```

Output

```text
uint8 -> 128 192
int16 -> 0 16384
int32 -> 0 1073741824
float32 -> 0 0.5
float64 -> 0 0.5
float16 -> 0 0.5
bfloat16 -> 0 0.5
```
<!-- /example -->

### Example 3

Every encoding for the same Float64 samples: the size of the file and how far the values move. The error is measured on the loaded waveform, which is Float32 for every integer and `Float32` file, so it stops falling beyond 24 bits.

<!-- example: NodeA/reference/io/save_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <filesystem>
#include <iomanip>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  // The same floating samples in every encoding: fewer bits, more rounding.
  const pluss::Series wave = pluss::make_series({0.1234567, -0.7654321});
  const struct {
    sonic::Encoding encoding;
    const char* name;
  } encodings[] = {{sonic::Encoding::Pcm8, "Pcm8"},       {sonic::Encoding::Pcm16, "Pcm16"},
                   {sonic::Encoding::Pcm24, "Pcm24"},     {sonic::Encoding::Pcm32, "Pcm32"},
                   {sonic::Encoding::Float32, "Float32"}, {sonic::Encoding::Float64, "Float64"}};

  std::cout << std::setprecision(8);
  for (const auto& e : encodings) {
    sonic::save("same.wav", wave, 8000, e.encoding);
    const pluss::Series back = sonic::load("same.wav").waveform.to(pluss::ScalarType::Float64);
    std::cout << e.name << ": bytes " << std::filesystem::file_size("same.wav") << ", largest error "
              << (back.flatten() - wave).abs().max().item<double>() << "\n";
  }
}
```

Output

```text
Pcm8: bytes 46, largest error 0.0015433
Pcm16: bytes 48, largest error 1.3096484e-05
Pcm24: bytes 50, largest error 1.9369507e-08
Pcm32: bytes 52, largest error 1.9369507e-08
Float32: bytes 52, largest error 1.9369507e-08
Float64: bytes 60, largest error 0
```
<!-- /example -->

### Example 4

What happens to values outside -1..1.

<!-- example: NodeA/reference/io/save_4.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <string>
#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  using pluss::tils::OutputEngine;
  return x.is_floating_point()
             ? OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ")
             : OutputEngine::join(x.to(pluss::ScalarType::Int64).flatten().items<std::int64_t>(), " ");
}

int main() {
  // Values outside -1..1 are held at the ends in integer files and kept as they are in floating files.
  const pluss::Series loud = pluss::make_series({-1.5f, -1.0f, 1.0f, 1.5f});

  sonic::save("integer.wav", loud, 8000, sonic::Encoding::Pcm16);
  sonic::save("floating.wav", loud, 8000, sonic::Encoding::Float32);

  std::cout << "Pcm16   " << values(sonic::load("integer.wav", false).waveform) << "\n";
  std::cout << "Float32 " << values(sonic::load("floating.wav").waveform) << "\n";
}
```

Output

```text
Pcm16   -32768 -32768 32767 32767
Float32 -1.5 -1 1 1.5
```
<!-- /example -->

### Example 5

The errors, each with its message.

<!-- example: NodeA/reference/io/save_5.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

int main() {
  const pluss::Series wave = pluss::make_series({0.0f, 0.5f});
  const auto attempt = [](const std::string& path, const pluss::Series& x, std::int64_t rate, sonic::Encoding e) {
    try {
      sonic::save(path, x, rate, e);
    } catch (const pluss::Error& error) {
      std::cout << error.message() << "\n";
    }
  };
  using sonic::Encoding;
  attempt("a.wav", pluss::make_series({1, 2}), 8000, Encoding::Same);
  attempt("a.wav", wave.to(pluss::ScalarType::Int16), 8000, Encoding::Pcm24);
  attempt("a.wav", wave.reshape({1, 1, 2}), 8000, Encoding::Same);
  attempt("a.wav", wave, 0, Encoding::Same);
  attempt("a.wav", pluss::make_series({std::nanf(""), 0.5f}), 8000, Encoding::Pcm16);
  attempt("no/such/folder/a.wav", wave, 8000, Encoding::Same);
}
```

Output

```text
sonic::save: int64 samples have no WAV form; convert them to a floating type, UInt8, Int16 or Int32.
sonic::save: integer samples are written in their own encoding; convert them to floating -1..1 to store another.
sonic::save: expected [channels, samples] or [samples].
sonic::save: the sample rate must be positive.
sonic::save: an integer encoding cannot store NaN samples.
sonic::save: cannot write 'no/such/folder/a.wav'.
```
<!-- /example -->

## See Also

- [`load`](load.md) -- read a file back.
- [`Encoding`](Encoding.md) -- the choices of storage.
