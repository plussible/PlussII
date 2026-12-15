# Turning sound into features

A model rarely takes raw samples. It takes a table of how much of each frequency is present over time, or a few numbers summarising that table. This page shows how to make those tables and check that they say what you expect.

## How it works

A spectrogram cuts the waveform into short overlapping frames and gives, for each frame, the energy at each frequency: `[..., n_fft / 2 + 1, frames]`. Mel features gather those rows into bands spaced the way pitch is heard. Decibels put the values on a logarithmic scale. Cepstral coefficients compress the shape of each frame into a handful of numbers.

## Worked tour

### Find the frequencies

Two sounds, a hum and a whistle, and the row of the spectrogram where each is strongest.

<!-- example: NodeA/guide/features_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <string>
#include <utility>

namespace sonic = pluss::ai::sonic;

// A pure tone at `rate` samples a second.
pluss::Series tone(double hertz, std::int64_t samples, std::int64_t rate) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / static_cast<double>(rate))).sin() * 0.5;
}

std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

int main() {
  // Two sounds to tell apart: a low hum and a high whistle.
  const pluss::Series hum = tone(200.0, 8000, 8000), whistle = tone(2500.0, 8000, 8000);

  for (const auto& [name, wave] : {std::pair{"hum", hum}, std::pair{"whistle", whistle}}) {
    const pluss::Series power = sonic::spectrogram(wave, {.n_fft = 256});
    const auto bin = power.mean(-1).argmax().item<std::int64_t>();
    std::cout << name << " " << shape(power) << " strongest near " << bin * 8000.0 / 256 << " Hz\n";
  }
}
```

Output

```text
hum [129, 63] strongest near 187.5 Hz
whistle [129, 63] strongest near 2500 Hz
```
<!-- /example -->

The strongest row lands at the tone's frequency, to within the spacing of the rows, which is the rate divided by `n_fft`.

### Make model input

A batch of clips becomes one decibel mel matrix each.

<!-- example: NodeA/guide/features_2.cpp -->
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
  // What a model usually takes: mel bands in decibels, one matrix per clip.
  const pluss::Series clips = tone(200.0, 8000, 8000).unite({tone(2500.0, 8000, 8000)}, 0, true).reshape({2, 8000});

  const pluss::Series mel = sonic::mel_spectrogram(clips, 8000, {.n_fft = 256, .hop_length = 80}, {.n_mels = 32});
  const pluss::Series features = sonic::to_db(mel.unsqueeze(1), 2.0, 1.0, 1e-10, 80.0);

  std::cout << shape(features) << "\n";
  for (std::int64_t i = 0; i < 2; ++i) {
    const auto band = features.select(0, i).select(0, 0).mean(-1).argmax().item<std::int64_t>();
    std::cout << "clip " << i << ": strongest band " << band << "\n";
  }
}
```

Output

```text
[2, 1, 32, 101]
clip 0: strongest band 3
clip 1: strongest band 25
```
<!-- /example -->

The shape is `[clips, 1, bands, frames]`, the form an image-like network takes, and the two clips peak in low and high bands.

### Compress to coefficients

Cepstral coefficients, stacked with how they change from frame to frame.

<!-- example: NodeA/guide/features_3.cpp -->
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
  // Fewer numbers per frame: cepstral coefficients, with how they change.
  const pluss::Series wave = tone(200.0, 4000, 8000).unite({tone(2500.0, 4000, 8000)}, 0, true);

  const pluss::Series c = sonic::mfcc(wave, 8000, {.n_mfcc = 13}, {.n_fft = 256}, {.n_mels = 32});
  const pluss::Series moves = sonic::deltas(c);
  const pluss::Series all = c.unite({moves}, 0, true);

  std::cout << "coefficients " << shape(c) << ", with deltas " << shape(all) << "\n";
  // the change is concentrated where the sound changes
  const auto frame = moves.abs().sum(0).argmax().item<std::int64_t>();
  std::cout << "largest change at " << frame * 128 / 8000.0 << " s\n";
}
```

Output

```text
coefficients [13, 63], with deltas [26, 63]
largest change at 0.512 s
```
<!-- /example -->

The deltas double the rows, and their largest value sits where the hum turns into the whistle.

### Measure a recording

Cut the noise before the voice, then measure loudness and pitch.

<!-- example: NodeA/guide/features_4.cpp -->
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
  // Measurements of a whole recording: how loud, what pitch, where the sound starts.
  const pluss::Series quiet = pluss::series::randn({8000}, pluss::ScalarType::Float32, 3) * 0.001;
  pluss::Series voice = tone(200.0, 8000, 8000);
  for (int k = 2; k <= 5; ++k) voice = voice + tone(200.0 * k, 8000, 8000) * (1.0 / k);
  const pluss::Series take = quiet.unite({voice * 0.5f}, 0, true);

  const pluss::Series speech = sonic::trim_silence(take, 8000);
  std::cout << "kept " << speech.size(-1) << " of " << take.size(-1) << " samples\n";
  std::cout << "loudness " << sonic::loudness(speech.reshape({1, speech.size(-1)}), 8000).item<float>() << " LKFS\n";
  std::cout << "pitch " << sonic::detect_pitch(voice, 8000, {.low_hz = 120}).mean().item<float>() << " Hz\n";
}
```

Output

```text
kept 8800 of 16000 samples
loudness -14.4198 LKFS
pitch 200 Hz
```
<!-- /example -->

Trimming removes most of the opening noise and keeps a short stretch before the voice, and the pitch is the 200 Hz the voice was built on.

## Decisions

- **Frame length.** A longer `n_fft` separates close frequencies and blurs quick changes. For speech, a few tens of milliseconds is usual.
- **Mel or cepstral.** Give a network decibel mel bands. Give a small or linear model cepstral coefficients, which are fewer numbers.
- **Energy or magnitude.** The default is energy. Whatever you choose, tell `to_db` the same with its `power` argument.

## Pitfalls

### More bands than the frames can fill

With short frames there are too few frequency rows for many narrow bands, and some bands receive nothing. A warning is also printed to the error stream.

<!-- example: NodeA/guide/features_5.cpp -->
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
  // Pitfall: asking for more mel bands than the frame length can fill leaves empty rows.
  const pluss::Series wave = tone(440.0, 8000, 8000);
  const auto empty = [&](std::int64_t n_fft) {
    const pluss::Series mel = sonic::mel_spectrogram(wave, 8000, {.n_fft = n_fft}, {.n_mels = 128});
    return (mel.amax({-1}, false) == 0.0f).sum().item<std::int64_t>();
  };
  std::cout << "n_fft 256: " << empty(256) << " empty bands\n";
  std::cout << "n_fft 2048: " << empty(2048) << " empty bands\n";
}
```

Output

```text
n_fft 256: 6 empty bands
n_fft 2048: 0 empty bands
```
<!-- /example -->

With `n_fft` 256 six of the 128 bands are always zero; with 2048 none are. Ask for fewer bands or use longer frames.

### Decibels with the wrong `power`

`to_db` multiplies by 10 for energies and by 20 for magnitudes, and it cannot tell them apart.

<!-- example: NodeA/guide/features_6.cpp -->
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
  // Pitfall: decibels taken with the wrong `power` are off by a factor of two.
  const pluss::Series magnitude = sonic::spectrogram(tone(440.0, 8000, 8000), {.power = 1.0});

  std::cout << "told magnitudes " << sonic::to_db(magnitude, 1.0).max().item<float>() << " dB\n";
  std::cout << "told energies   " << sonic::to_db(magnitude).max().item<float>() << " dB\n";
}
```

Output

```text
told magnitudes 33.9794 dB
told energies   16.9897 dB
```
<!-- /example -->

Told the truth, the peak reads twice as many decibels as when the magnitudes are treated as energies.

## Where next

- [`spectrogram`](../api/sonic/features/spectrogram.md), [`SpectrogramOptions`](../api/sonic/features/SpectrogramOptions.md), [`mel_spectrogram`](../api/sonic/features/mel_spectrogram.md), [`MelOptions`](../api/sonic/features/MelOptions.md), [`to_db`](../api/sonic/features/to_db.md), [`mfcc`](../api/sonic/features/mfcc.md), [`MfccOptions`](../api/sonic/features/MfccOptions.md), [`deltas`](../api/sonic/features/deltas.md), [`trim_silence`](../api/sonic/features/trim_silence.md), [`loudness`](../api/sonic/features/loudness.md), [`detect_pitch`](../api/sonic/features/detect_pitch.md), [`PitchSearch`](../api/sonic/features/PitchSearch.md)
- Next guide: [Varying data and rebuilding sound](variation.md)
