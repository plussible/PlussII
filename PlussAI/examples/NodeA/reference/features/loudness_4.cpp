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
  const auto attempt = [](const pluss::Series& x) {
    try {
      sonic::loudness(x, 8000);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(tone(1000.0, 8000));
  attempt(tone(1000.0, 48000).reshape({6, 8000}));
  attempt(tone(1000.0, 3000).reshape({1, 3000}));
  attempt(tone(1000.0, 8000).reshape({1, 8000}).to(pluss::ScalarType::Int16));
}
