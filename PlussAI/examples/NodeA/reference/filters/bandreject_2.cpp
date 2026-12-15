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
  // A larger q makes the band narrower: watch a tone beside the centre.
  for (const double q : {0.5, 0.707, 2.0, 8.0}) {
    std::cout << "q " << q << ": " << level(sonic::bandreject(tone(1200.0), 8000, 1000.0, q)) << "\n";
  }
}
