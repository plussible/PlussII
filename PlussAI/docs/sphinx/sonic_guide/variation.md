# Varying data and rebuilding sound

You have few recordings and want a model that copes with rooms, noise and levels it has not heard. Or a model has produced features and you want to hear them. This page covers both.

## How it works

Augmentation changes a clip while keeping what it says: an echo, added noise, another level, a hidden patch of its features. Going back to sound runs the feature chain in reverse. Each step loses something: mel bands lose frequency detail, and magnitudes lose phase, which has to be searched for again.

## Worked tour

### Make a harder example

One clean clip given a room, noise, a lower level and soft edges.

<!-- example: NodeA/guide/variation_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <string>

namespace sonic = pluss::ai::sonic;

// A pure tone at `rate` samples a second.
pluss::Series tone(double hertz, std::int64_t samples, std::int64_t rate) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / static_cast<double>(rate))).sin() * 0.5;
}

std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

int main() {
  // One recording, several training examples: room echo, noise, level.
  pluss::rng_seed(17);
  const pluss::Series clean = tone(440.0, 8000, 8000);
  const pluss::Series echo = pluss::make_series({1.0f}).unite({pluss::series::zeros({799}), pluss::make_series({0.4f})}, 0, true);
  const pluss::Series noise = pluss::series::randn({8000}, pluss::ScalarType::Float32);

  const pluss::Series room = sonic::fft_convolve(clean, echo).slice(0, 0, 8000);
  const pluss::Series noisy = sonic::add_noise(room, noise, 15.0);
  const pluss::Series soft = sonic::gain(noisy, -6.0);
  const pluss::Series ready = sonic::fade(soft, {.in_samples = 80, .out_samples = 80});

  std::cout << "noise ratio " << sonic::snr(noisy, room).item<float>() << " dB\n";
  std::cout << "height " << noisy.abs().max().item<float>() << " -> " << soft.abs().max().item<float>() << "\n";
  std::cout << shape(ready) << " ready\n";
}
```

Output

```text
noise ratio 15 dB
height 0.97121 -> 0.486758
[8000] ready
```
<!-- /example -->

The measured ratio is the one asked for, the level drops by the 6 decibels of the gain, and the length is unchanged.

### Hide parts of the features

A band of frequencies and a stretch of time are blanked, differently for each clip.

<!-- example: NodeA/guide/variation_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at `rate` samples a second.
pluss::Series tone(double hertz, std::int64_t samples, std::int64_t rate) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / static_cast<double>(rate))).sin() * 0.5;
}

int main() {
  // Hiding parts of the features, a different part for each clip of a batch.
  const pluss::Series clips = tone(440.0, 16000, 8000).reshape({2, 8000});
  const pluss::Series mel = sonic::mel_spectrogram(clips, 8000, {.n_fft = 256}, {.n_mels = 32});

  const pluss::Series hidden = sonic::mask_time(
      sonic::mask_frequency(mel, {.max_width = 8, .value = -1.0, .each = true, .seed = 3}),
      {.max_width = 20, .value = -1.0, .each = true, .seed = 4});

  for (std::int64_t i = 0; i < 2; ++i) {
    const auto cells = (hidden.select(0, i) == -1.0f).sum().item<std::int64_t>();
    std::cout << "clip " << i << ": " << cells << " of " << hidden.select(0, i).numel() << " cells hidden\n";
  }
}
```

Output

```text
clip 0: 672 of 2016 cells hidden
clip 1: 560 of 2016 cells hidden
```
<!-- /example -->

Each clip has its own share of cells hidden. Because the seeds are given, the same cells are hidden on every run.

### Listen to mel features

From mel bands to a linear spectrum, then to a waveform.

<!-- example: NodeA/guide/variation_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <string>

namespace sonic = pluss::ai::sonic;

// A pure tone at `rate` samples a second.
pluss::Series tone(double hertz, std::int64_t samples, std::int64_t rate) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / static_cast<double>(rate))).sin() * 0.5;
}

std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

int main() {
  // From mel bands back to something to listen to.
  const pluss::Series wave = tone(440.0, 8000, 8000);
  const sonic::SpectrogramOptions frames{.n_fft = 512, .power = 1.0};
  const sonic::MelOptions bands{.n_mels = 64};

  const pluss::Series mel = sonic::mel_spectrogram(wave, 8000, frames, bands);
  const pluss::Series linear = sonic::inverse_mel(mel, 257, 8000, bands);
  const pluss::Series rebuilt = sonic::griffin_lim(linear, frames, {.iterations = 64, .seed = 5, .length = 8000});

  const auto bin = sonic::spectrogram(rebuilt, {.n_fft = 4096}).mean(-1).argmax().item<std::int64_t>();
  std::cout << shape(mel) << " -> " << shape(linear) << " -> " << shape(rebuilt) << "\n";
  std::cout << "strongest frequency " << bin * 8000.0 / 4096 << " Hz\n";
  sonic::save("rebuilt.wav", rebuilt.reshape({1, 8000}), 8000);
}
```

Output

```text
[64, 32] -> [257, 32] -> [8000]
strongest frequency 451.172 Hz
```
<!-- /example -->

The rebuilt sound has its strongest frequency close to the 440 Hz it came from, though not exactly on it, since mel bands are wide.

## Decisions

- **How much noise.** Choose a range of ratios and draw from it, so that the model sees both clean and noisy clips.
- **One mask or one each.** Set `each` when batches are large, so the clips of a batch differ.
- **Rebuilding.** If you still have the complex spectrum, use `inverse_spectrogram`, which is exact. Use `griffin_lim` only when phases are gone.

## Pitfalls

### Comparing rebuilt sound sample by sample

A search for phases finds a waveform that sounds alike, not the same samples.

<!-- example: NodeA/guide/variation_4.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at `rate` samples a second.
pluss::Series tone(double hertz, std::int64_t samples, std::int64_t rate) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / static_cast<double>(rate))).sin() * 0.5;
}

int main() {
  // Pitfall: comparing a rebuilt waveform sample by sample. The sound is close, the phases are not.
  const pluss::Series wave = tone(440.0, 8000, 8000);
  const pluss::Series magnitude = sonic::spectrogram(wave, {.n_fft = 512, .power = 1.0});
  const pluss::Series rebuilt = sonic::griffin_lim(magnitude, {.n_fft = 512, .power = 1.0}, {.seed = 5, .length = 8000});

  const pluss::Series again = sonic::spectrogram(rebuilt, {.n_fft = 512, .power = 1.0});
  std::cout << "samples:    " << sonic::snr(rebuilt, wave).item<float>() << " dB\n";
  std::cout << "magnitudes: " << sonic::snr(again.flatten(), magnitude.flatten()).item<float>() << " dB\n";
}
```

Output

```text
samples:    -3.46379 dB
magnitudes: 17.5607 dB
```
<!-- /example -->

Sample by sample the ratio is below 0 dB although the magnitudes agree well. Judge a rebuilt sound on its spectrogram or by ear.

### Reading `snr_db` the wrong way round

The number is how far the signal stands above the noise, so smaller means noisier.

<!-- example: NodeA/guide/variation_5.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at `rate` samples a second.
pluss::Series tone(double hertz, std::int64_t samples, std::int64_t rate) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / static_cast<double>(rate))).sin() * 0.5;
}

int main() {
  // Pitfall: reading a small `snr_db` as little noise. It is the other way round.
  const pluss::Series clean = tone(440.0, 8000, 8000);
  const pluss::Series noise = pluss::series::randn({8000}, pluss::ScalarType::Float32, 3);

  // decibels are a ratio, so a small number means much noise
  for (const double snr_db : {40.0, 10.0, -5.0}) {
    const pluss::Series noisy = sonic::add_noise(clean, noise, snr_db);
    std::cout << snr_db << " dB: noise height " << (noisy - clean).abs().max().item<float>() << "\n";
  }
}
```

Output

```text
40 dB: noise height 0.0130989
10 dB: noise height 0.414224
-5 dB: noise height 2.32935
```
<!-- /example -->

The noise grows from barely visible at 40 dB to several times the signal's height at -5 dB.

## Where next

- [`fft_convolve`](../api/sonic/augment/fft_convolve.md), [`add_noise`](../api/sonic/augment/add_noise.md), [`gain`](../api/sonic/augment/gain.md), [`fade`](../api/sonic/augment/fade.md), [`FadeOptions`](../api/sonic/augment/FadeOptions.md), [`mask_frequency`](../api/sonic/augment/mask_frequency.md), [`mask_time`](../api/sonic/augment/mask_time.md), [`MaskOptions`](../api/sonic/augment/MaskOptions.md), [`snr`](../api/sonic/metrics/snr.md), [`mel_spectrogram`](../api/sonic/features/mel_spectrogram.md), [`inverse_mel`](../api/sonic/synthesis/inverse_mel.md), [`griffin_lim`](../api/sonic/synthesis/griffin_lim.md), [`GriffinLimOptions`](../api/sonic/synthesis/GriffinLimOptions.md), [`inverse_spectrogram`](../api/sonic/synthesis/inverse_spectrogram.md), [`save`](../api/sonic/io/save.md), [`spectrogram`](../api/sonic/features/spectrogram.md)
- Next guide: [Datasets for classification and speech](speech.md)
