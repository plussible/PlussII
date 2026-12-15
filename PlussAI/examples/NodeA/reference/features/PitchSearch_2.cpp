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
  // Shorter frames give more values.
  for (const double seconds : {0.01, 0.02, 0.05}) {
    const pluss::Series p = sonic::detect_pitch(tone(200.0, 8000), 8000, {.frame_seconds = seconds, .smoothing = 5});
    std::cout << seconds << " s: " << p.size(-1) << " frames\n";
  }
}
