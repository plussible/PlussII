#include <pluss/ai/sonic.h>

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

int main() {
  const auto attempt = [](const pluss::Series& x, const sonic::VoiceOptions& o) {
    try {
      sonic::trim_silence(x, 8000, o);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(voice(), {.measure_rate = 0.0});
  attempt(voice(), {.highpass_hz = 5000.0, .lowpass_hz = 100.0});
  attempt(voice().reshape({1, 1, 4000}), {});
}
