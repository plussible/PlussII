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
  const pluss::Series wave = quiet(8000).unite({voice()}, 0, true);

  std::cout << "default        " << sonic::trim_silence(wave, 8000).size(-1) << "\n";
  std::cout << "0.2 s of lead  " << sonic::trim_silence(wave, 8000, {.lead_time = 0.2}).size(-1) << "\n";
  std::cout << "very demanding " << sonic::trim_silence(wave, 8000, {.trigger_level = 100.0}).size(-1) << "\n";
  std::cout << "noise only     " << sonic::trim_silence(quiet(8000), 8000).size(-1) << "\n";
}
