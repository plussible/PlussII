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
  const auto attempt = [](const pluss::Series& s, const sonic::SpectrogramOptions& o, const sonic::GriffinLimOptions& g) {
    try {
      sonic::griffin_lim(s, o, g);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(sonic::spectrogram(tone(440.0, 800), {.n_fft = 256}), {.n_fft = 256, .power = std::nullopt}, {});
  attempt(sonic::spectrogram(tone(440.0, 800), {.n_fft = 256}), {.n_fft = 256, .center = false}, {});
  attempt(sonic::spectrogram(tone(440.0, 800), {.n_fft = 256}), {.n_fft = 256}, {.momentum = 1.0});
  attempt(tone(440.0, 800), {.n_fft = 256}, {});
}
