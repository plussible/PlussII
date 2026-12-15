#include <pluss/ai/insight.h>

#include <cstdint>
#include <iostream>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

int main() {
  // Which seeds flip the picture, with the default probability of 0.5.
  for (std::uint64_t seed = 1; seed <= 8; ++seed) {
    std::cout << "seed " << seed << ": " << !insight::random::vflip(numbers(), 0.5, seed).equal(numbers()) << "\n";
  }
}
