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

// Faint noise, the same on every run.
pluss::Series quiet(std::int64_t samples) {
  return pluss::series::randn({samples}, pluss::ScalarType::Float32, 3) * 0.001;
}

int main() {
  // A shorter noise is repeated to the waveform's length first.
  const pluss::Series clean = tone(440.0, 8000);
  const pluss::Series short_noise = quiet(3000);
  const pluss::Series noise = short_noise.unite({short_noise, short_noise}, 0, true).slice(0, 0, 8000);
  std::cout << sonic::snr(sonic::add_noise(clean, noise, 10.0), clean).item<float>() << " dB\n";
}
