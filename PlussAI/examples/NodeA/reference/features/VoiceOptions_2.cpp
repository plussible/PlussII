#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// Half a second of something voice-like at 8000 samples a second: a 200 Hz tone with its overtones.
pluss::Series voice() {
  const auto at = pluss::series::arange(0, 4000, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  pluss::Series sum = (at * 0.0f);
  for (int k = 1; k <= 6; ++k) sum = sum + (at * (2.0 * std::numbers::pi * 200.0 * k / 8000.0)).sin() * (0.3 / k);
  return sum;
}

// Faint noise, the same on every run.
pluss::Series quiet(std::int64_t samples) {
  return pluss::series::randn({samples}, pluss::ScalarType::Float32, 3) * 0.001;
}

int main() {
  // A trigger level set too high misses the speech altogether.
  const pluss::Series wave = quiet(8000).unite({voice()}, 0, true);
  for (const double level : {3.0, 7.0, 15.0, 100.0}) {
    std::cout << level << ": " << sonic::trim_silence(wave, 8000, {.trigger_level = level}).size(-1) << "\n";
  }
}
