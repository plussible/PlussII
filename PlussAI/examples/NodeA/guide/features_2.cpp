#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <string>

namespace sonic = pluss::ai::sonic;

// A pure tone at `rate` samples a second.
pluss::Series tone(double hertz, std::int64_t samples, std::int64_t rate) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / static_cast<double>(rate))).sin() * 0.5;
}

std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

int main() {
  // What a model usually takes: mel bands in decibels, one matrix per clip.
  const pluss::Series clips = tone(200.0, 8000, 8000).unite({tone(2500.0, 8000, 8000)}, 0, true).reshape({2, 8000});

  const pluss::Series mel = sonic::mel_spectrogram(clips, 8000, {.n_fft = 256, .hop_length = 80}, {.n_mels = 32});
  const pluss::Series features = sonic::to_db(mel.unsqueeze(1), 2.0, 1.0, 1e-10, 80.0);

  std::cout << shape(features) << "\n";
  for (std::int64_t i = 0; i < 2; ++i) {
    const auto band = features.select(0, i).select(0, 0).mean(-1).argmax().item<std::int64_t>();
    std::cout << "clip " << i << ": strongest band " << band << "\n";
  }
}
