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
  // A range leaves out what is outside it: a 100 Hz hum is not seen above 300 Hz.
  const pluss::Series hum = tone(100.0, 8000);
  const float all = sonic::mel_spectrogram(hum, 8000, {}, {.n_mels = 20}).sum().item<float>();
  const float above = sonic::mel_spectrogram(hum, 8000, {}, {.n_mels = 20, .f_min = 300.0, .f_max = 3400.0}).sum().item<float>();
  std::cout << "share left " << above / all << "\n";
}
