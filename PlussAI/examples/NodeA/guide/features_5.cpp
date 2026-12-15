#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at `rate` samples a second.
pluss::Series tone(double hertz, std::int64_t samples, std::int64_t rate) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / static_cast<double>(rate))).sin() * 0.5;
}

int main() {
  // Pitfall: asking for more mel bands than the frame length can fill leaves empty rows.
  const pluss::Series wave = tone(440.0, 8000, 8000);
  const auto empty = [&](std::int64_t n_fft) {
    const pluss::Series mel = sonic::mel_spectrogram(wave, 8000, {.n_fft = n_fft}, {.n_mels = 128});
    return (mel.amax({-1}, false) == 0.0f).sum().item<std::int64_t>();
  };
  std::cout << "n_fft 256: " << empty(256) << " empty bands\n";
  std::cout << "n_fft 2048: " << empty(2048) << " empty bands\n";
}
