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
  // Decibels against the natural logarithm, in the first coefficient.
  const pluss::Series wave = tone(440.0, 8000);
  for (const bool natural : {false, true}) {
    const pluss::Series c = sonic::mfcc(wave, 8000, {.log_mels = natural}, {.n_fft = 256}, {.n_mels = 40});
    std::cout << natural << ": " << c.select(0, 0).mean().item<float>() << "\n";
  }
}
