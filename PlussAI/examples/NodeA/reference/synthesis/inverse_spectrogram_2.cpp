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
  // Without a length the result covers what the frames do, which is a little short of the original.
  const pluss::Series wave = tone(440.0, 4000);
  const sonic::SpectrogramOptions frames{.n_fft = 256, .hop_length = 96, .power = std::nullopt};
  const pluss::Series spectrum = sonic::spectrogram(wave, frames);

  std::cout << "no length   " << sonic::inverse_spectrogram(spectrum, frames).size(-1) << "\n";
  std::cout << "length 4000 " << sonic::inverse_spectrogram(spectrum, frames, 4000).size(-1) << "\n";
}
