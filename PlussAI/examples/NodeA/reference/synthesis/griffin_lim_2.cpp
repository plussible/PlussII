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
  // Energies work too: `power` tells the call what it was given.
  const pluss::Series wave = tone(440.0, 4000);
  const pluss::Series energy = sonic::spectrogram(wave, {.n_fft = 256});
  const pluss::Series rebuilt = sonic::griffin_lim(energy, {.n_fft = 256}, {.seed = 7});
  std::cout << shape(rebuilt) << " height " << rebuilt.abs().max().item<float>() << "\n";

  // A batch is handled row by row, and inverse_mel gives an input from mel bands.
  const pluss::Series clips = tone(440.0, 8000).reshape({2, 4000});
  const pluss::Series mel = sonic::mel_spectrogram(clips, 8000, {.n_fft = 256}, {.n_mels = 40});
  const pluss::Series linear = sonic::inverse_mel(mel, 129, 8000, {.n_mels = 40});
  std::cout << shape(sonic::griffin_lim(linear, {.n_fft = 256}, {.seed = 7})) << "\n";
}
