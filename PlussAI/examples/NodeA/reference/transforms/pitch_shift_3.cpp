#include <pluss/ai/sonic.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

// The strongest frequency of a sound at 8000 samples a second, in hertz.
long hertz_of(const pluss::Series& x) {
  const pluss::Series power = pluss::ai::sonic::spectrogram(x, {.n_fft = 4096}).mean(-1);
  return std::lround(power.argmax().item<std::int64_t>() * 8000.0 / 4096);
}

int main() {
  // The analysis frames can be chosen; a batch keeps its shape.
  const pluss::Series clips = tone(440.0, 16000).reshape({2, 8000});

  const pluss::Series out = sonic::pitch_shift(clips, 8000, 12, {.n_fft = 256, .win_length = 200, .hop_length = 50});

  std::cout << "[" << out.size(0) << ", " << out.size(1) << "]\n";
  std::cout << hertz_of(out.select(0, 0)) << " Hz, " << hertz_of(out.select(0, 1)) << " Hz\n";
}
