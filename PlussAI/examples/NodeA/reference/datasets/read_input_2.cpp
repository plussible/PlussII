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
  sonic::save("clip.wav", tone(440.0, 4000).reshape({1, 4000}), 8000);

  std::int64_t rate = 0;
  std::cout << shape(sonic::read_input("clip.wav", {.sample_rate = 16000}, &rate)) << " at " << rate << "\n";
  std::cout << shape(sonic::read_input("clip.wav", {.samples = 6000})) << "\n";
  std::cout << shape(sonic::read_input("clip.wav", {.samples = 1000})) << "\n";
  const pluss::Series features = sonic::read_input(
      "clip.wav", {.transform = [](const pluss::Series& x) { return sonic::mel_spectrogram(x, 8000, {.n_fft = 256}, {.n_mels = 20}); }});
  std::cout << shape(features) << "\n";
}
