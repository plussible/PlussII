#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

int main() {
  // A full turn is no turn, so +0.5 and -0.5 give the same colours.
  std::cout << insight::adjust_hue(pixels(), 0.5).equal(insight::adjust_hue(pixels(), -0.5)) << "\n";
}
