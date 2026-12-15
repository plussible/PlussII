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
  // Three copies of each training clip, slightly slower, unchanged and slightly faster.
  const pluss::Series clips = tone(440.0, 16000).reshape({2, 8000});

  for (const double factor : {0.9, 1.0, 1.1}) {
    const pluss::Series out = sonic::speed(clips, 8000, factor);
    std::cout << factor << " -> [" << out.size(0) << ", " << out.size(1) << "]\n";
  }
}
