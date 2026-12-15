#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <utility>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

int main() {
  // The two windows leak differently into frequencies far from a tone.
  const pluss::Series wave = tone(1010.0, 8000);  // between two rows
  for (const auto& [name, window] : {std::pair{"Hann", sonic::Window::Hann}, std::pair{"Hamming", sonic::Window::Hamming}}) {
    const pluss::Series power = sonic::spectrogram(wave, {.window = window}).mean(-1);
    const float peak = power.max().item<float>();
    std::cout << name << ": 40 rows away " << power.select(0, 91).item<float>() / peak << " of the peak\n";
  }
}
