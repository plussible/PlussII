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
  const pluss::Series wave = tone(1000.0, 8000);
  const auto largest = [&](sonic::Normalize normalize) {
    return sonic::spectrogram(wave, {.power = 1.0, .normalize = normalize}).max().item<float>();
  };

  std::cout << "none   " << largest(sonic::Normalize::None) << "\n";
  std::cout << "window " << largest(sonic::Normalize::Window) << "\n";
  std::cout << "frame  " << largest(sonic::Normalize::Frame) << "\n";
}
