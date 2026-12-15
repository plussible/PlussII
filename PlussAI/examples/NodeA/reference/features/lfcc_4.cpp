#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <optional>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

int main() {
  const auto attempt = [](std::int64_t n, const sonic::SpectrogramOptions& o) {
    try {
      sonic::lfcc(tone(440.0, 800), 8000, {.n_lfcc = n, .n_filters = 40}, o);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(0, {});
  attempt(41, {});
  attempt(13, {.power = std::nullopt});
}
