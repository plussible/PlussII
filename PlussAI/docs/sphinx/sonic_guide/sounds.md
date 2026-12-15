# Working with sound files

You have a recording and want it in a state a program or a model can use: read it, clean it, bring it to one rate, and write the result. This page takes a noisy take through those steps.

## How it works

A waveform is a floating `Series` shaped `[channels, samples]`, with values from -1 to 1. It does not carry its sample rate: you pass the rate to every call that needs it, so keep the two together. Every filter and transform works along the last dimension, keeps the other dimensions, and runs on the device the waveform is on.

## Worked tour

### Write and read a file

Start by making a stereo take with a low hum on it, then read it back and ask what the file holds.

<!-- example: NodeA/guide/sound_1.cpp -->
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
  // Make a recording to work with: a 440 Hz note with a 50 Hz mains hum, in stereo at 16000 samples a second.
  const pluss::Series note = tone(440.0, 16000, 16000) + tone(50.0, 16000, 16000) * 0.6f;
  sonic::save("take.wav", note.reshape({1, 16000}).expand({2, 16000}), 16000);

  const sonic::Audio take = sonic::load("take.wav");
  const sonic::AudioInfo about = sonic::info("take.wav");

  std::cout << shape(take.waveform) << " " << take.waveform.dtype() << " at " << take.sample_rate << " Hz\n";
  std::cout << about.channels << " channels, " << about.samples << " samples, Float32 " << std::boolalpha << (about.encoding == sonic::Encoding::Float32) << "\n";
}
```

Output

```text
[2, 16000] float32 at 16000 Hz
2 channels, 16000 samples, Float32 true
```
<!-- /example -->

`load` gives the samples and the rate together. `info` reads only the header, and shows that a floating signal was written as Float32.

### Clean it and change the rate

Remove what lies below the note with a high-pass filter, then resample. The check reads the spectrum: how far the note stands above the hum.

<!-- example: NodeA/guide/sound_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <cmath>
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
  const pluss::Series note = tone(440.0, 16000, 16000) + tone(50.0, 16000, 16000) * 0.6f;

  // Clean it: one channel, hum removed, then bring it to the rate a model wants.
  const pluss::Series mono = note.reshape({1, 16000});
  const pluss::Series cleaned = sonic::highpass(mono, 16000, 150.0);
  const pluss::Series smaller = sonic::resample(cleaned, 16000, 8000);

  // How far the note stands above the hum, read from the two places in the spectrum.
  const auto above_hum = [](const pluss::Series& x) {
    const pluss::Series power = sonic::spectrogram(x.flatten(), {.n_fft = 4096}).mean(-1);
    const float hum = power.slice(0, 0, 30).max().item<float>();    // below 117 Hz
    const float note = power.slice(0, 100, 130).max().item<float>();  // around 440 Hz
    return 10.0f * std::log10(note / hum);
  };
  std::cout << "before " << above_hum(mono) << " dB, after " << above_hum(cleaned) << " dB\n";
  std::cout << shape(cleaned) << " -> " << shape(smaller) << "\n";

  sonic::save("clean.wav", smaller, 8000);
  std::cout << sonic::info("clean.wav").sample_rate << " Hz written\n";
}
```

Output

```text
before 3.9941 dB, after 22.7684 dB
[1, 16000] -> [1, 8000]
8000 Hz written
```
<!-- /example -->

The note's lead over the hum grows many times over after filtering, and resampling to half the rate halves the number of samples.

### Change speed or pitch

Speed changes pitch and length together. A pitch shift moves the pitch and keeps the length.

<!-- example: NodeA/guide/sound_3.cpp -->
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
  // Speed changes pitch and length together; the other two change one and keep the other.
  const pluss::Series note = tone(440.0, 8000, 8000).reshape({1, 8000});

  const pluss::Series faster = sonic::speed(note, 8000, 1.25);
  const pluss::Series higher = sonic::pitch_shift(note, 8000, 4.0);

  const auto hertz = [](const pluss::Series& x) {
    const pluss::Series spectrum = sonic::spectrogram(x, {.n_fft = 4096}).mean(-1);
    return spectrum.flatten().argmax().item<std::int64_t>() * 8000.0 / 4096;
  };
  std::cout << "original   " << note.size(-1) << " samples, " << hertz(note) << " Hz\n";
  std::cout << "speed 1.25 " << faster.size(-1) << " samples, " << hertz(faster) << " Hz\n";
  std::cout << "4 semitones " << higher.size(-1) << " samples, " << hertz(higher) << " Hz\n";
}
```

Output

```text
original   8000 samples, 439.453 Hz
speed 1.25 6400 samples, 548.828 Hz
4 semitones 8000 samples, 554.688 Hz
```
<!-- /example -->

Playing 1.25 times as fast shortens the clip and raises the note by the same factor. Four semitones is nearly the same rise with the length unchanged.

## Decisions

- **Which way to change speed.** Use `speed` when you want what a faster tape would do, for instance to vary training data. Use `time_stretch` to change only the length and `pitch_shift` to change only the pitch.
- **What to write.** Keep Float32 while you are still processing. Write 16-bit integers when another program needs them, after making sure nothing passes -1..1.
- **Where to resample.** Resample once, after filtering, to the rate your model or player wants.

## Pitfalls

### Saving a loud signal as integers

Integers cannot hold values past -1..1, so the peaks are cut off without an error.

<!-- example: NodeA/guide/sound_4.cpp -->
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
  // Pitfall: saving a signal that goes past -1..1 as 16-bit integers flattens its peaks.
  const pluss::Series loud = sonic::gain(tone(440.0, 8000, 8000), 12.0).reshape({1, 8000});

  sonic::save("loud.wav", loud, 8000, sonic::Encoding::Pcm16);
  const float kept = sonic::load("loud.wav").waveform.abs().max().item<float>();

  std::cout << "height before " << loud.abs().max().item<float>() << ", in the file " << kept << "\n";

  sonic::save("float.wav", loud, 8000);  // a floating signal is written as floats unless you say otherwise
  std::cout << "as Float32 " << sonic::load("float.wav").waveform.abs().max().item<float>() << "\n";
}
```

Output

```text
height before 1.99054, in the file 1
as Float32 1.99054
```
<!-- /example -->

The 16-bit file holds a height of about 1 where the signal had about 2. The same signal written as floats keeps it. Lower the level with `gain` before writing integers.

### Telling a call the wrong rate

A filter turns your frequency into a share of the rate, so a wrong rate moves the cut.

<!-- example: NodeA/guide/sound_5.cpp -->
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
  // Pitfall: a filter given the wrong rate cuts at the wrong place.
  const pluss::Series note = tone(440.0, 16000, 16000);

  const auto height = [](const pluss::Series& x) { return x.slice(-1, 8000, 16000).abs().max().item<float>(); };
  std::cout << "told 16000 " << height(sonic::highpass(note, 16000, 300.0)) << "\n";
  std::cout << "told 8000  " << height(sonic::highpass(note, 8000, 300.0)) << "\n";
}
```

Output

```text
told 16000 0.4536
told 8000  0.236038
```
<!-- /example -->

The same request removes more of the note when the call is told half the true rate, because the cut then sits an octave higher.

## Where next

- Files: [`load`](../api/sonic/io/load.md), [`save`](../api/sonic/io/save.md), [`info`](../api/sonic/io/info.md), [`Audio`](../api/sonic/io/Audio.md), [`AudioInfo`](../api/sonic/io/AudioInfo.md), [`Encoding`](../api/sonic/io/Encoding.md)
- Processing: [`highpass`](../api/sonic/filters/highpass.md), [`resample`](../api/sonic/transforms/resample.md), [`speed`](../api/sonic/transforms/speed.md), [`time_stretch`](../api/sonic/transforms/time_stretch.md), [`pitch_shift`](../api/sonic/transforms/pitch_shift.md), [`gain`](../api/sonic/augment/gain.md), [`spectrogram`](../api/sonic/features/spectrogram.md)
- Next guide: [Turning sound into features](features.md)
