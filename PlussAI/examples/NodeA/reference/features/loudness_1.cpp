#include <pluss/ai/sonic.h>

#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

int main() {
  // One second of a 1000 Hz tone of height 0.5 at 48000 samples a second.
  const auto at = pluss::series::arange(0, 48000, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  const pluss::Series wave = ((at * (2.0 * std::numbers::pi * 1000.0 / 48000.0)).sin() * 0.5).reshape({1, 48000});

  std::cout << sonic::loudness(wave, 48000).item<float>() << " LKFS\n";
}
