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
  const auto attempt = [](const sonic::PitchSearch& s) {
    try {
      sonic::detect_pitch(tone(200.0, 800), 8000, s);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt({.low_hz = 0});
  attempt({.low_hz = 400, .high_hz = 300});
  attempt({.high_hz = 100});
  attempt({.smoothing = 200});
}
