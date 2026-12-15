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
  // Nothing is clipped: values may leave -1..1.
  const pluss::Series loud = sonic::gain(tone(440.0, 800), 12.0);
  std::cout << "height " << loud.abs().max().item<float>() << "\n";
  std::cout << "clipped " << loud.clamp(-1.0, 1.0).abs().max().item<float>() << "\n";
}
