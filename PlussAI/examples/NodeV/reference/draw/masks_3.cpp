#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

int main() {
  // Opacity 0 leaves the picture as it was; a picture without masks too.
  std::cout << insight::draw::masks(pixels(), pluss::series::zeros({1, 1, 2}, pluss::ScalarType::Bool).logical_not(), 0.0).equal(pixels()) << "\n";
}
