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
  // More zero crossings give a sharper edge between what is kept and what is removed.
  const pluss::Series wave = tone(2200.0, 8000);  // just above what 4000 samples a second can hold
  for (const std::int64_t width : {2, 6, 64}) {
    const pluss::Series out = sonic::resample(wave, 8000, 4000, {.filter_width = width});
    std::cout << "width " << width << ": left over " << out.slice(-1, 100, 3900).abs().max().item<float>() << "\n";
  }
}
