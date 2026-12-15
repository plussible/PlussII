#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone of height 1 at 8000 samples a second.
pluss::Series tone(double hertz) {
  const auto at = pluss::series::arange(0, 8000, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin();
}

int main() {
  const auto attempt = [](std::int64_t rate, double hertz, double q) {
    try {
      sonic::treble(tone(100.0), rate, 6.0, hertz, q);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(8000, 5000.0, 0.707);
  attempt(8000, 0.0, 0.707);
  attempt(8000, 1000.0, 0.0);
  attempt(0, 1000.0, 0.707);
}
