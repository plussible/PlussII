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
  // Two tones near the top of the range, which linear bands keep apart better than mel bands.
  const auto difference = [](const pluss::Series& a, const pluss::Series& b) { return (a - b).abs().mean().item<float>(); };
  const pluss::Series x = tone(3200.0, 8000), y = tone(3400.0, 8000);
  std::cout << "lfcc " << difference(sonic::lfcc(x, 8000, {.n_lfcc = 20, .n_filters = 40}), sonic::lfcc(y, 8000, {.n_lfcc = 20, .n_filters = 40})) << "\n";
  std::cout << "mfcc " << difference(sonic::mfcc(x, 8000, {.n_mfcc = 20}, {}, {.n_mels = 40}), sonic::mfcc(y, 8000, {.n_mfcc = 20}, {}, {.n_mels = 40})) << "\n";
}
