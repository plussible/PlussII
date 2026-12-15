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
  const pluss::Series wave = tone(440.0, 800);
  sonic::SpectrogramOptions frames{.n_fft = 256, .hop_length = 64, .power = std::nullopt};
  const pluss::Series spectrum = sonic::spectrogram(wave, frames);

  const auto attempt = [](const pluss::Series& x, double rate, std::int64_t hop) {
    try {
      sonic::time_stretch(x, rate, hop);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(wave, 2.0, 64);
  attempt(sonic::spectrogram(wave, {.n_fft = 256}), 2.0, 64);
  attempt(spectrum, 0.0, 64);
  attempt(spectrum, 2.0, 0);
}
