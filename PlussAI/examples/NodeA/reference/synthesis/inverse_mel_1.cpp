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
  const pluss::Series wave = tone(1000.0, 4000);
  const pluss::Series mel = sonic::mel_spectrogram(wave, 8000, {.n_fft = 256}, {.n_mels = 40});

  const pluss::Series linear = sonic::inverse_mel(mel, 129, 8000, {.n_mels = 40});

  std::cout << shape(mel) << " -> " << shape(linear) << "\n";
  std::cout << "strongest row " << linear.mean(-1).argmax().item<std::int64_t>() << " (1000 Hz is row 32)\n";
  std::cout << "nothing negative: " << (linear.min().item<float>() >= 0.0f) << "\n";
}
