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
  // Energies, magnitudes, or the complex values themselves.
  const pluss::Series wave = tone(1000.0, 8000);

  const pluss::Series energy = sonic::spectrogram(wave);
  const pluss::Series magnitude = sonic::spectrogram(wave, {.power = 1.0});
  const pluss::Series complex = sonic::spectrogram(wave, {.power = std::nullopt});

  std::cout << energy.dtype() << " largest " << energy.max().item<float>() << "\n";
  std::cout << magnitude.dtype() << " largest " << magnitude.max().item<float>() << "\n";
  std::cout << complex.dtype() << " largest " << complex.abs().max().item<float>() << "\n";
}
