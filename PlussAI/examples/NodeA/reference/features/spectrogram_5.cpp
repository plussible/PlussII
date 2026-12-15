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
  // Where frames sit, and how the two ends are filled.
  const pluss::Series wave = tone(1000.0, 8000);

  const pluss::Series centred = sonic::spectrogram(wave);
  const pluss::Series inside = sonic::spectrogram(wave, {.center = false});
  const pluss::Series zeros = sonic::spectrogram(wave, {.edges = sonic::EdgeMode::Zero});

  std::cout << "centred " << centred.size(-1) << " frames, inside only " << inside.size(-1) << "\n";
  std::cout << "first frame, reflected ends " << centred.select(-1, 0).max().item<float>() << "\n";
  std::cout << "first frame, zero ends      " << zeros.select(-1, 0).max().item<float>() << "\n";
}
