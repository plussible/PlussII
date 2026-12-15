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
