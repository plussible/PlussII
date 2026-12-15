#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <string>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

// The shape as text, e.g. [2, 40, 51].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Frame length, window length, hop and padding set the size of the result.
  const pluss::Series wave = tone(1000.0, 8000);

  std::cout << shape(sonic::spectrogram(wave)) << "\n";
  std::cout << shape(sonic::spectrogram(wave, {.n_fft = 256})) << "\n";
  std::cout << shape(sonic::spectrogram(wave, {.n_fft = 512, .win_length = 200})) << "\n";
  std::cout << shape(sonic::spectrogram(wave, {.n_fft = 256, .hop_length = 64})) << "\n";
  std::cout << shape(sonic::spectrogram(wave, {.n_fft = 256, .pad = 400})) << "\n";
}
