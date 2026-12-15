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
  // bins_per_octave sets the size of one step: 12 gives semitones, 1 gives octaves.
  const pluss::Series wave = tone(440.0, 8000);
  std::cout << hertz_of(sonic::pitch_shift(wave, 8000, 1, {.bins_per_octave = 1})) << " Hz\n";
  std::cout << hertz_of(sonic::pitch_shift(wave, 8000, 12)) << " Hz\n";
}
