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
  // Higher tones land in higher bands.
  for (const double hertz : {200.0, 800.0, 3200.0}) {
    const pluss::Series mel = sonic::mel_spectrogram(tone(hertz, 8000), 8000, {}, {.n_mels = 20});
    std::cout << hertz << " Hz -> band " << mel.mean(-1).argmax().item<std::int64_t>() << "\n";
  }
}
