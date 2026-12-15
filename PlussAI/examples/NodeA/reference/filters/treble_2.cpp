#include <pluss/ai/sonic.h>

#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone of height 1 at 8000 samples a second.
pluss::Series tone(double hertz) {
  const auto at = pluss::series::arange(0, 8000, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin();
}

// The height of a tone once the filter has settled.
float level(const pluss::Series& x) { return x.slice(-1, 4000).abs().max().item<float>(); }

int main() {
  // Moving the corner changes which tones are affected.
  for (const double corner : {1500.0, 2500.0}) {
    std::cout << "corner " << corner << ": " << level(sonic::treble(tone(1000.0), 8000, 12.0, corner)) << "\n";
  }
  // q shapes the step between the two sides.
  std::cout << "q 2: " << level(sonic::treble(tone(1000.0), 8000, 12.0, 1000.0, 2.0)) << "\n";
}
