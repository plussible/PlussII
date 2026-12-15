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
  // Pitfall: comparing a rebuilt waveform sample by sample. The sound is close, the phases are not.
  const pluss::Series wave = tone(440.0, 8000, 8000);
  const pluss::Series magnitude = sonic::spectrogram(wave, {.n_fft = 512, .power = 1.0});
  const pluss::Series rebuilt = sonic::griffin_lim(magnitude, {.n_fft = 512, .power = 1.0}, {.seed = 5, .length = 8000});

  const pluss::Series again = sonic::spectrogram(rebuilt, {.n_fft = 512, .power = 1.0});
  std::cout << "samples:    " << sonic::snr(rebuilt, wave).item<float>() << " dB\n";
  std::cout << "magnitudes: " << sonic::snr(again.flatten(), magnitude.flatten()).item<float>() << " dB\n";
}
