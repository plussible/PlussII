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
  // Change the spectrum on the way: keep only the rows below 1000 Hz of a two-tone mixture.
  const pluss::Series low = tone(440.0, 8000), mixture = low + tone(3000.0, 8000);
  const sonic::SpectrogramOptions frames{.n_fft = 512, .power = std::nullopt};

  const pluss::Series spectrum = sonic::spectrogram(mixture, frames);
  const pluss::Series kept = spectrum.masked_fill(
      pluss::series::arange(0, 257, pluss::Config{}.with_dtype(pluss::ScalarType::Int64)).ge(64).reshape({257, 1}), 0.0);
  const pluss::Series filtered = sonic::inverse_spectrogram(kept, frames, 8000);

  std::cout << "against the low tone " << sonic::snr(filtered, low).item<float>() << " dB\n";
}
