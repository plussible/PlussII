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
  const auto attempt = [](const pluss::Series& estimate) {
    try {
      sonic::si_sdr(estimate, tone(440.0, 800));
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(tone(440.0, 400));
  attempt(tone(440.0, 800).to(pluss::ScalarType::Float64));
  attempt(pluss::series::ones({800}, pluss::Config{}.with_dtype(pluss::ScalarType::Int32)));
}
