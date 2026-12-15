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
  const pluss::Series wave = tone(440.0, 800);
  for (const double factor : {0.0, -1.0}) {
    try {
      sonic::speed(wave, 8000, factor);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  }
}
