<!-- pluss-hand-authored -->

# `pluss::ai::sonic::resample`

Changes the sample rate of a waveform without changing how it sounds.

## Signature

```cpp
pluss::Series pluss::ai::sonic::resample(
    const pluss::Series& waveform, std::int64_t from, std::int64_t to,
    const pluss::ai::sonic::ResampleOptions& options = {});
```

## What It Does

Takes `[..., samples]` recorded at `from` samples a second and returns the same sound at `to` samples a second, by
band-limited interpolation. Call it when files or models disagree about the rate. Going to a lower rate removes what the
new rate cannot hold, everything above half of `to`. To change how fast a sound plays, use [`speed`](speed.md).

The result has `samples * to / from` samples, rounded up, and keeps the waveform's type and device. When the two rates
are equal the waveform is returned as it is. The call is differentiable.

## Parameters

`const pluss::Series& waveform`
: A floating waveform, `[samples]`, `[channels, samples]` or with more leading dimensions.

`std::int64_t from`
: The rate the waveform has now.

`std::int64_t to`
: The rate to convert to.

`const pluss::ai::sonic::ResampleOptions& options`
: How sharp the filter is. See [`ResampleOptions`](ResampleOptions.md).

## Returns

A waveform of the new length, with the same leading dimensions.

## Errors

A `pluss::Error` for a rate that is not positive, options out of range, or a waveform that is not floating.

## Practical Examples

### Example 1

Eight samples doubled and halved, so the values can be read.

<!-- example: NodeA/reference/transforms/resample_1.cpp -->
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
  const pluss::Series wave = pluss::make_series({0.0f, 0.5f, 1.0f, 0.5f, 0.0f, -0.5f, -1.0f, -0.5f});

  const pluss::Series up = sonic::resample(wave, 8000, 16000);
  const pluss::Series down = sonic::resample(wave, 8000, 4000);

  std::cout << wave.size(-1) << " samples: " << values(wave) << "\n";
  std::cout << up.size(-1) << " samples: " << values(up) << "\n";
  std::cout << down.size(-1) << " samples: " << values(down) << "\n";
}
```

Output

```text
8 samples: 0 0.5 1 0.5 0 -0.5 -1 -0.5
16 samples: -0.0006983563 0.16755939 0.5011312 0.855012 0.9990236 0.83664185 0.5005628 0.19900268 0 -0.19900268 -0.5005628 -0.83664185 -0.9990236 -0.85501194 -0.5011312 -0.16755939
4 samples: 0.10163665 0.83693117 0 -0.83693117
```
<!-- /example -->

### Example 2

The duration and the pitch of a tone are the same at the new rate.

<!-- example: NodeA/reference/transforms/resample_2.cpp -->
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
  // One second of a 440 Hz tone stays one second of a 440 Hz tone.
  const pluss::Series wave = tone(440.0, 8000);
  const pluss::Series finer = sonic::resample(wave, 8000, 11025);

  std::cout << "samples " << wave.size(-1) << " -> " << finer.size(-1) << "\n";
  std::cout << "seconds " << finer.size(-1) / 11025.0 << "\n";
  std::cout << "hertz " << std::lround(sonic::spectrogram(finer, {.n_fft = 4096}).mean(-1).argmax().item<std::int64_t>() * 11025.0 / 4096) << "\n";
}
```

Output

```text
samples 8000 -> 11025
seconds 1
hertz 439
```
<!-- /example -->

### Example 3

A lower rate removes the tones it cannot hold.

<!-- example: NodeA/reference/transforms/resample_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <utility>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

int main() {
  // Down to 4000 samples a second nothing above 2000 Hz can be kept, so a 3000 Hz tone is removed.
  const pluss::Series low = tone(500.0, 8000);
  const pluss::Series high = tone(3000.0, 8000);

  for (const auto& [name, wave] : {std::pair{"500 Hz", low}, std::pair{"3000 Hz", high}}) {
    const pluss::Series out = sonic::resample(wave, 8000, 4000);
    std::cout << name << " largest sample " << out.slice(-1, 100, 3900).abs().max().item<float>() << "\n";
  }
}
```

Output

```text
500 Hz largest sample 0.500077
3000 Hz largest sample 0.00107348
```
<!-- /example -->

### Example 4

The options change how much of a tone near the limit survives.

<!-- example: NodeA/reference/transforms/resample_4.cpp -->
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
  // The options trade sharpness for work: a wider filter and a lower cut-off.
  const pluss::Series wave = tone(1900.0, 8000);
  const sonic::ResampleOptions choices[] = {{}, {.filter_width = 32}, {.rolloff = 0.9}};

  for (const auto& options : choices) {
    const pluss::Series out = sonic::resample(wave, 8000, 4000, options);
    std::cout << "width " << options.filter_width << " rolloff " << options.rolloff << ": largest sample "
              << out.slice(-1, 100, 3900).abs().max().item<float>() << "\n";
  }
}
```

Output

```text
width 6 rolloff 0.99: largest sample 0.309914
width 32 rolloff 0.99: largest sample 0.482676
width 6 rolloff 0.9: largest sample 0.168684
```
<!-- /example -->

### Example 5

Equal rates, and the errors.

<!-- example: NodeA/reference/transforms/resample_5.cpp -->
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
  const pluss::Series wave = pluss::make_series({0.0f, 0.5f, -0.5f, 0.25f});
  std::cout << "same rate " << values(sonic::resample(wave, 8000, 8000)) << "\n";

  const auto attempt = [](const pluss::Series& x, std::int64_t from, sonic::ResampleOptions options) {
    try {
      sonic::resample(x, from, 4000, options);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(wave, 0, {});
  attempt(wave, 8000, {.rolloff = 1.5});
  attempt(wave.to(pluss::ScalarType::Int16), 8000, {});
}
```

Output

```text
same rate 0 0.5 -0.5 0.25
sonic::resample: sample rates must be positive.
sonic::resample: needs filter_width > 0 and 0 < rolloff <= 1.
sonic::resample: the waveform is int16; it must be floating. Load it normalised, or convert and scale it yourself.
```
<!-- /example -->

## See Also

- [`speed`](speed.md) -- change the playing speed, and with it the pitch.
- [`ResampleOptions`](ResampleOptions.md)
