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
  // The usual input of a model: short frames, in decibels.
  const pluss::Series clips = tone(440.0, 16000).reshape({2, 1, 8000});

  const pluss::Series mel = sonic::mel_spectrogram(clips, 8000, {.n_fft = 256, .hop_length = 80}, {.n_mels = 32});
  const pluss::Series db = sonic::to_db(mel, 2.0, 1.0, 1e-10, 80.0);

  std::cout << shape(db) << "\n";
  std::cout << "range " << db.min().item<float>() << " to " << db.max().item<float>() << " dB\n";
}
