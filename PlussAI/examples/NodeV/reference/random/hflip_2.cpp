#include <pluss/ai/insight.h>

#include <cstdint>
#include <iostream>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

int main() {
  // probability 0 never flips and 1 always does.
  int never = 0, always = 0;
  for (std::uint64_t seed = 1; seed <= 20; ++seed) {
    never += !insight::random::hflip(numbers(), 0.0, seed).equal(numbers());
    always += !insight::random::hflip(numbers(), 1.0, seed).equal(numbers());
  }
  std::cout << "of 20 draws: " << never << " flipped at 0, " << always << " at 1\n";
}
