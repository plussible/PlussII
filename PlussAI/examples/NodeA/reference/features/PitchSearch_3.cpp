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
  // A range that excludes the true pitch finds something else.
  const pluss::Series wave = tone(200.0, 8000);
  std::cout << sonic::detect_pitch(wave, 8000, {.low_hz = 85, .high_hz = 1000}).mean().item<float>() << " Hz\n";
  std::cout << sonic::detect_pitch(wave, 8000, {.low_hz = 250, .high_hz = 1000}).mean().item<float>() << " Hz\n";
}
