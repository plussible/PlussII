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
  // Pitfall: a filter given the wrong rate cuts at the wrong place.
  const pluss::Series note = tone(440.0, 16000, 16000);

  const auto height = [](const pluss::Series& x) { return x.slice(-1, 8000, 16000).abs().max().item<float>(); };
  std::cout << "told 16000 " << height(sonic::highpass(note, 16000, 300.0)) << "\n";
  std::cout << "told 8000  " << height(sonic::highpass(note, 8000, 300.0)) << "\n";
}
