<!-- pluss-hand-authored -->

# `pluss::ai::sonic::load`

Reads a WAV file, or a stretch of one, into a waveform and its sample rate.

## Signature

```cpp
pluss::ai::sonic::Audio pluss::ai::sonic::load(
    const std::string& path, bool normalize = true, std::int64_t start = 0, std::int64_t count = -1);
```

## What It Does

Opens the file, reads the samples you ask for and returns them as an [`Audio`](Audio.md): a Series of shape
`[channels, samples]` on the CPU, and the number of samples that make one second. Call it when you want the sound
itself. To learn a file's rate, length or encoding without reading it, call [`info`](info.md).

With `normalize` on, integer files are converted to Float32 in -1..1, which is the form the rest of `sonic` expects.
A file that stores floating samples keeps its values as they are, in Float32 or Float64, so a file written with values
outside -1..1 gives those values back. To work on a GPU, move the waveform with `.to(...)`.

## Parameters

`const std::string& path`
: The WAV file to read. PCM of 8, 16, 24 or 32 bits and floating point of 32 or 64 bits are read.

`bool normalize`
: `true` (the default) gives floating samples. `false` gives the file's own values: UInt8 for 8 bits, Int16 for 16,
  Int32 for 24 and 32 (24-bit samples sit in the upper three bytes), Float32 or Float64 for floating files. Turn it off
  to copy samples exactly or to inspect what a file stores.

`std::int64_t start`
: The first sample of each channel to read, counted from 0. A start at or past the end gives a waveform with no
  samples.

`std::int64_t count`
: How many samples of each channel to read. `-1` (the default) reads to the end. Asking for more than remain reads what
  there is.

## Returns

An [`Audio`](Audio.md). The waveform always has two dimensions, also for a mono file.

## Errors

A `pluss::Error` is raised when the file cannot be opened, is not a WAV file, stores samples in another form, has a
broken header, or when `start` is negative or `count` is below -1.

## Practical Examples

### Example 1

The ordinary call: save a short sound, read it back, look at its rate, shape, type and values.

<!-- example: NodeA/reference/io/load_1.cpp -->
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
  sonic::save("beep.wav", pluss::make_series({0.0f, 0.5f, -0.5f, 0.25f}), 8000);

  const sonic::Audio audio = sonic::load("beep.wav");

  std::cout << "rate " << audio.sample_rate << "\n";
  std::cout << "shape " << audio.waveform.sizes() << "\n";
  std::cout << "type " << audio.waveform.dtype() << "\n";
  std::cout << values(audio.waveform) << "\n";
}
```

Output

```text
rate 8000
shape [1, 4]
type float32
0 0.5 -0.5 0.25
```
<!-- /example -->

### Example 2

Every encoding read both ways, to show what `normalize` changes for each.

<!-- example: NodeA/reference/io/load_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  using pluss::tils::OutputEngine;
  return x.is_floating_point()
             ? OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ")
             : OutputEngine::join(x.to(pluss::ScalarType::Int64).flatten().items<std::int64_t>(), " ");
}

int main() {
  const pluss::Series wave = pluss::make_series({0.0f, 0.5f, -0.5f});
  const struct {
    sonic::Encoding stored;
    const char* name;
  } files[] = {{sonic::Encoding::Pcm8, "pcm8"},       {sonic::Encoding::Pcm16, "pcm16"},
               {sonic::Encoding::Pcm24, "pcm24"},     {sonic::Encoding::Pcm32, "pcm32"},
               {sonic::Encoding::Float32, "float32"}, {sonic::Encoding::Float64, "float64"}};

  for (const auto& file : files) {
    const std::string path = std::string(file.name) + ".wav";
    sonic::save(path, wave, 8000, file.stored);

    const pluss::Series scaled = sonic::load(path).waveform;         // -1..1
    const pluss::Series kept = sonic::load(path, false).waveform;    // the file's own values

    std::cout << file.name << "\n";
    std::cout << "  scaled " << scaled.dtype() << ": " << values(scaled) << "\n";
    std::cout << "  kept   " << kept.dtype() << ": " << values(kept) << "\n";
  }
}
```

Output

```text
pcm8
  scaled float32: 0 0.5 -0.5
  kept   uint8: 128 192 64
pcm16
  scaled float32: 0 0.5 -0.5
  kept   int16: 0 16384 -16384
pcm24
  scaled float32: 0 0.5 -0.5
  kept   int32: 0 1073741824 -1073741824
pcm32
  scaled float32: 0 0.5 -0.5
  kept   int32: 0 1073741824 -1073741824
float32
  scaled float32: 0 0.5 -0.5
  kept   float32: 0 0.5 -0.5
float64
  scaled float64: 0 0.5 -0.5
  kept   float64: 0 0.5 -0.5
```
<!-- /example -->

### Example 3

`start` and `count`: a stretch from the middle, to the end, past the end.

<!-- example: NodeA/reference/io/load_3.cpp -->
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
  sonic::save("count.wav", pluss::make_series({0.0f, 0.1f, 0.2f, 0.3f, 0.4f, 0.5f}), 8000);

  std::cout << "middle   " << values(sonic::load("count.wav", true, 2, 3).waveform) << "\n";
  std::cout << "to end   " << values(sonic::load("count.wav", true, 4).waveform) << "\n";
  std::cout << "too many " << values(sonic::load("count.wav", true, 4, 100).waveform) << "\n";
  std::cout << "past end " << sonic::load("count.wav", true, 100).waveform.sizes() << "\n";
}
```

Output

```text
middle   0.2 0.3 0.4
to end   0.4 0.5
too many 0.4 0.5
past end [1, 0]
```
<!-- /example -->

### Example 4

The errors, each with its message.

<!-- example: NodeA/reference/io/load_4.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <fstream>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  sonic::save("ok.wav", pluss::make_series({0.0f, 0.5f}), 8000);
  std::ofstream("notes.wav") << "these are words, not sound";

  const auto attempt = [](const char* path, std::int64_t start, std::int64_t count) {
    try {
      sonic::load(path, true, start, count);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt("missing.wav", 0, -1);
  attempt("notes.wav", 0, -1);
  attempt("ok.wav", -1, -1);
  attempt("ok.wav", 0, -2);
}
```

Output

```text
sonic: cannot open 'missing.wav'.
sonic: 'notes.wav' is not a WAV file. Only WAV is supported yet.
sonic::load: start must be >= 0 and count >= -1.
sonic::load: start must be >= 0 and count >= -1.
```
<!-- /example -->

## See Also

- [`info`](info.md) -- the file's rate, channels, length and encoding.
- [`save`](save.md) -- write a waveform.
- [`Audio`](Audio.md) -- what `load` returns.
