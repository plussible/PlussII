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
  // A right shape at the wrong level, a little noise, and a different signal.
  const pluss::Series truth = tone(440.0, 8000);
  std::cout << "half as loud " << sonic::si_sdr(truth * 0.5f, truth).item<float>() << " dB\n";
  std::cout << "little noise " << sonic::si_sdr(truth + quiet(8000), truth).item<float>() << " dB\n";
  std::cout << "other tone   " << sonic::si_sdr(tone(880.0, 8000), truth).item<float>() << " dB\n";
}
