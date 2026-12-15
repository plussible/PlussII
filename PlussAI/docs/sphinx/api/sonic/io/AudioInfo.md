# `pluss::ai::sonic::AudioInfo`

What a WAV file holds, as [`info`](info.md) reports it.

## Fields

### `sample_rate`

`std::int64_t`, default 0. Samples of each channel per second.

### `channels`

`std::int64_t`, default 0. 1 for mono, 2 for stereo.

### `samples`

`std::int64_t`, default 0. Samples per channel. Divide by `sample_rate` for the duration in seconds.

### `encoding`

[`Encoding`](Encoding.md), default `Same`. How the file stores each sample. A result of [`info`](info.md) always names a
definite encoding, never `Same`.

## Practical Examples

### Example 1

Take all four fields at once.

<!-- example: NodeA/reference/io/AudioInfo_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  sonic::save("a.wav", pluss::series::zeros({1, 800}, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)), 16000);

  const auto [sample_rate, channels, samples, encoding] = sonic::info("a.wav");

  std::cout << sample_rate << " " << channels << " " << samples << " "
            << (encoding == sonic::Encoding::Float32) << "\n";
}
```

Output

```text
16000 1 800 1
```
<!-- /example -->

### Example 2

Sort files by whether a model can use them unchanged.

<!-- example: NodeA/reference/io/AudioInfo_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  // Keep only the recordings a model can take as they are: mono, at 16000.
  const pluss::Series quiet = pluss::series::zeros({1, 100}, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  sonic::save("mono16.wav", quiet, 16000);
  sonic::save("mono8.wav", quiet, 8000);
  sonic::save("stereo16.wav", pluss::series::zeros({2, 100}, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)), 16000);

  for (const char* path : {"mono16.wav", "mono8.wav", "stereo16.wav"}) {
    const sonic::AudioInfo info = sonic::info(path);
    const bool ready = info.channels == 1 && info.sample_rate == 16000;
    std::cout << path << (ready ? " ready" : " needs converting") << "\n";
  }
}
```

Output

```text
mono16.wav ready
mono8.wav needs converting
stereo16.wav needs converting
```
<!-- /example -->

### Example 3

The values of a result that has not been filled in.

<!-- example: NodeA/reference/io/AudioInfo_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::AudioInfo empty;
  std::cout << empty.sample_rate << " " << empty.channels << " " << empty.samples << " "
            << (empty.encoding == sonic::Encoding::Same) << "\n";
}
```

Output

```text
0 0 0 1
```
<!-- /example -->

## See Also

- [`info`](info.md)
