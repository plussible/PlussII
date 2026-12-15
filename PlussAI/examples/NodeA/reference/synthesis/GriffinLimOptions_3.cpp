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
  // How far the spectrogram of the rebuilt sound is from the one given, as a share of it.
  const auto distance = [](const pluss::Series& rebuilt, const pluss::Series& target) {
    const pluss::Series again = sonic::spectrogram(rebuilt, {.n_fft = 256, .power = 1.0});
    return ((again - target).abs().sum() / target.sum()).item<float>();
  };
  const pluss::Series wave = tone(440.0, 4000) + tone(1230.0, 4000);
  const pluss::Series magnitude = sonic::spectrogram(wave, {.n_fft = 256, .power = 1.0});

  // A start from zero phase needs no seed; the same seed gives the same result.
  const sonic::GriffinLimOptions zero{.random_start = false, .length = 4000};
  std::cout << "zero start " << distance(sonic::griffin_lim(magnitude, {.n_fft = 256, .power = 1.0}, zero), magnitude) << "\n";

  const auto a = sonic::griffin_lim(magnitude, {.n_fft = 256, .power = 1.0}, {.seed = 11});
  const auto b = sonic::griffin_lim(magnitude, {.n_fft = 256, .power = 1.0}, {.seed = 11});
  std::cout << "same seed, same sound: " << ((a - b).abs().max().item<float>() == 0.0f) << "\n";
}
