# `pluss::ai::sonic::SpectrogramOptions`

How [`spectrogram`](spectrogram.md) cuts, windows and scales a waveform. The same options drive the inverse and the mel and cepstral features.

## Fields

### `n_fft`

`std::int64_t`, default 400. The frame length of the transform; the result has `n_fft / 2 + 1` rows. Longer frames separate close frequencies, shorter ones follow fast changes.

### `win_length`

`std::int64_t`, default 0, meaning `n_fft`. The samples the window covers, at most `n_fft`.

### `hop_length`

`std::int64_t`, default 0, meaning half the window. Samples from one frame to the next.

### `pad`

`std::int64_t`, default 0. Zeros added to both ends of the waveform before anything else.

### `window`

`pluss::ai::sonic::Window`, default `Hann`; the other choice is `Hamming`. The shape each frame is multiplied by.

### `power`

`std::optional<double>`, default 2. 2 gives energies, 1 magnitudes, and none the complex values.

### `normalize`

`pluss::ai::sonic::Normalize`, default `None`. `Window` divides by the window's root energy; `Frame` by the square root of the frame length.

### `center`

`bool`, default `true`. Frame `i` is centred on sample `i * hop_length`, with the ends filled in. `false` uses only whole frames inside the signal.

### `edges`

`pluss::ai::sonic::EdgeMode`, default `Reflect`; the other choice is `Zero`. How the ends are filled when `center` is on.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeA/reference/features/SpectrogramOptions_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::SpectrogramOptions o;
  std::cout << "n_fft " << o.n_fft << ", win_length " << o.win_length << ", hop_length " << o.hop_length << "\n";
  std::cout << "pad " << o.pad << ", power " << *o.power << ", center " << o.center << "\n";
  std::cout << "Hann " << (o.window == sonic::Window::Hann) << ", unscaled " << (o.normalize == sonic::Normalize::None)
            << ", reflected " << (o.edges == sonic::EdgeMode::Reflect) << "\n";
}
```

Output

```text
n_fft 400, win_length 0, hop_length 0
pad 0, power 2, center 1
Hann 1, unscaled 1, reflected 1
```
<!-- /example -->

### Example 2

The two windows.

<!-- example: NodeA/reference/features/SpectrogramOptions_2.cpp -->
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
  // The two windows leak differently into frequencies far from a tone.
  const pluss::Series wave = tone(1010.0, 8000);  // between two rows
  for (const auto& [name, window] : {std::pair{"Hann", sonic::Window::Hann}, std::pair{"Hamming", sonic::Window::Hamming}}) {
    const pluss::Series power = sonic::spectrogram(wave, {.window = window}).mean(-1);
    const float peak = power.max().item<float>();
    std::cout << name << ": 40 rows away " << power.select(0, 91).item<float>() / peak << " of the peak\n";
  }
}
```

Output

```text
Hann: 40 rows away 8.29675e-06 of the peak
Hamming: 40 rows away 9.47462e-06 of the peak
```
<!-- /example -->

### Example 3

Reusing the options for the inverse.

<!-- example: NodeA/reference/features/SpectrogramOptions_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <optional>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

int main() {
  // One options object for the way there and the way back.
  const pluss::Series wave = tone(440.0, 8000);
  const sonic::SpectrogramOptions frames{.n_fft = 512, .hop_length = 128, .power = std::nullopt};

  const pluss::Series spectrum = sonic::spectrogram(wave, frames);
  const pluss::Series back = sonic::inverse_spectrogram(spectrum, frames, wave.size(-1));

  std::cout << "largest difference below 0.00001: " << ((back - wave).abs().max().item<float>() < 1e-5f) << "\n";
}
```

Output

```text
largest difference below 0.00001: 1
```
<!-- /example -->

## See Also

- [`spectrogram`](spectrogram.md)
- [`inverse_spectrogram`](../synthesis/inverse_spectrogram.md)
