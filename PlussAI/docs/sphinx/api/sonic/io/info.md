<!-- pluss-hand-authored -->

# `pluss::ai::sonic::info`

Reports what a WAV file holds without reading its samples.

## Signature

```cpp
pluss::ai::sonic::AudioInfo pluss::ai::sonic::info(const std::string& path);
```

## What It Does

Reads only the file's header and returns its sample rate, number of channels, samples per channel and encoding. Use it
to check files before loading them, to pick out the ones a model can take, or to plan reading a long recording in
blocks with [`load`](load.md). If a file was cut off while being written, `samples` counts what is actually there.

## Parameters

`const std::string& path`
: The WAV file to look at.

## Returns

An [`AudioInfo`](AudioInfo.md).

## Errors

A `pluss::Error` is raised when the file cannot be opened, is not a WAV file, or its header is broken or names a form
of samples that is not read.

## Practical Examples

### Example 1

Every field of the result, and the duration computed from two of them.

<!-- example: NodeA/reference/io/info_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  sonic::save("tone.wav", pluss::series::zeros({2, 16000}, pluss::Config{}.with_dtype(pluss::ScalarType::Int16)), 8000);

  const sonic::AudioInfo info = sonic::info("tone.wav");

  std::cout << "rate " << info.sample_rate << "\n";
  std::cout << "channels " << info.channels << "\n";
  std::cout << "samples " << info.samples << "\n";
  std::cout << "seconds " << static_cast<double>(info.samples) / static_cast<double>(info.sample_rate) << "\n";
  std::cout << "16-bit " << (info.encoding == sonic::Encoding::Pcm16) << "\n";
}
```

Output

```text
rate 8000
channels 2
samples 16000
seconds 2
16-bit 1
```
<!-- /example -->

### Example 2

Use the length to read a recording block by block.

<!-- example: NodeA/reference/io/info_2.cpp -->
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
  // Ten samples, read four at a time: info() says how far to go without loading the file.
  sonic::save("long.wav", pluss::series::arange(0, 10, pluss::Config{}.with_dtype(pluss::ScalarType::Int16)), 8000);

  const std::int64_t samples = sonic::info("long.wav").samples;
  constexpr std::int64_t block = 4;
  for (std::int64_t start = 0; start < samples; start += block) {
    std::cout << values(sonic::load("long.wav", false, start, block).waveform) << "\n";
  }
}
```

Output

```text
0 1 2 3
4 5 6 7
8 9
```
<!-- /example -->

### Example 3

A file that is absent and one that is not a whole WAV file.

<!-- example: NodeA/reference/io/info_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <fstream>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  std::ofstream("broken.wav") << "RIFF";

  for (const char* path : {"missing.wav", "broken.wav"}) {
    try {
      sonic::info(path);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  }
}
```

Output

```text
sonic: cannot open 'missing.wav'.
sonic: 'broken.wav' is not a WAV file.
```
<!-- /example -->

## See Also

- [`load`](load.md) -- read the samples.
- [`AudioInfo`](AudioInfo.md) -- the fields of the result.
