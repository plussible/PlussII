#include <pluss/ai/sonic.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

// The strongest frequency of a sound at 8000 samples a second, in hertz.
long hertz_of(const pluss::Series& x) {
  const pluss::Series power = pluss::ai::sonic::spectrogram(x, {.n_fft = 4096}).mean(-1);
  return std::lround(power.argmax().item<std::int64_t>() * 8000.0 / 4096);
}

int main() {
  const pluss::Series wave = tone(440.0, 8000);
  sonic::SpectrogramOptions frames{.n_fft = 256, .hop_length = 64, .power = std::nullopt};

  const pluss::Series spectrum = sonic::spectrogram(wave, frames);
  const pluss::Series faster = sonic::time_stretch(spectrum, 2.0, frames.hop_length);
  const pluss::Series back = sonic::inverse_spectrogram(faster, frames);

  std::cout << "frames " << spectrum.size(-1) << " -> " << faster.size(-1) << "\n";
  std::cout << "samples " << wave.size(-1) << " -> " << back.size(-1) << "\n";
  std::cout << "hertz " << hertz_of(back) << "\n";
}
