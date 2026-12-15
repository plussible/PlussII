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
  for (const double hertz : {100.0, 1000.0, 3900.0}) {
    std::cout << hertz << " Hz -> " << level(sonic::deemphasis(tone(hertz))) << "\n";
  }
  try {
    sonic::deemphasis(tone(100.0).to(pluss::ScalarType::Int32));
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
