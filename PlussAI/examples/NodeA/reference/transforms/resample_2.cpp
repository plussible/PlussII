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
  // One second of a 440 Hz tone stays one second of a 440 Hz tone.
  const pluss::Series wave = tone(440.0, 8000);
  const pluss::Series finer = sonic::resample(wave, 8000, 11025);

  std::cout << "samples " << wave.size(-1) << " -> " << finer.size(-1) << "\n";
  std::cout << "seconds " << finer.size(-1) / 11025.0 << "\n";
  std::cout << "hertz " << std::lround(sonic::spectrogram(finer, {.n_fft = 4096}).mean(-1).argmax().item<std::int64_t>() * 11025.0 / 4096) << "\n";
}
