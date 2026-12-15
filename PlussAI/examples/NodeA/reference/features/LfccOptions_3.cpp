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
  // A range that leaves out a low hum changes the coefficients much less when the hum is added.
  const pluss::Series voice_like = tone(1500.0, 8000);
  const pluss::Series humming = voice_like + tone(60.0, 8000);
  for (const double f_min : {0.0, 300.0}) {
    const sonic::LfccOptions o{.n_lfcc = 13, .n_filters = 40, .f_min = f_min};
    const pluss::Series change = sonic::lfcc(voice_like, 8000, o) - sonic::lfcc(humming, 8000, o);
    std::cout << "f_min " << f_min << ": change " << change.abs().mean().item<float>() << "\n";
  }
}
