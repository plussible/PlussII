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
  // A period that is not near a whole number of samples can be read as twice as long, halving the pitch.
  // A lower limit close to the pitches you expect rules that out.
  const pluss::Series wave = tone(555.0, 8000);

  std::cout << "low_hz 85  " << sonic::detect_pitch(wave, 8000).mean().item<float>() << " Hz\n";
  std::cout << "low_hz 300 " << sonic::detect_pitch(wave, 8000, {.low_hz = 300}).mean().item<float>() << " Hz\n";
}
