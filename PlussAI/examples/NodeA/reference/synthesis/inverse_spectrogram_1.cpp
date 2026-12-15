#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <optional>
#include <string>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

// The shape as text, e.g. [2, 40, 51].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  const pluss::Series wave = tone(440.0, 4000);
  const sonic::SpectrogramOptions frames{.n_fft = 256, .power = std::nullopt};

  const pluss::Series spectrum = sonic::spectrogram(wave, frames);
  const pluss::Series back = sonic::inverse_spectrogram(spectrum, frames, wave.size(-1));

  std::cout << shape(wave) << " -> " << shape(spectrum) << " -> " << shape(back) << "\n";
  std::cout << "largest difference below 0.00001: " << ((back - wave).abs().max().item<float>() < 1e-5f) << "\n";
}
