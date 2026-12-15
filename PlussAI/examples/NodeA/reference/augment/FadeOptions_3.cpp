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
  // A 10 millisecond fade at each end of a clip at 8000 samples a second.
  const pluss::Series wave = tone(440.0, 4000);
  const pluss::Series smooth = sonic::fade(wave, {.in_samples = 80, .out_samples = 80, .shape = sonic::FadeShape::HalfSine});

  std::cout << "ends " << smooth.select(0, 0).item<float>() << " " << smooth.select(0, 3999).item<float>() << "\n";
  std::cout << "middle unchanged: " << ((smooth - wave).slice(0, 80, 3920).abs().max().item<float>() == 0.0f) << "\n";
}
