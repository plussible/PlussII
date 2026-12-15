#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // An image that is already grey is returned as it is; a batch converts all its pictures.
  const auto grey = insight::grayscale(pixels());
  std::cout << "already grey: " << insight::grayscale(grey).equal(grey) << "\n";
  const auto batch = pixels().unsqueeze(0);
  std::cout << "batch " << shape(insight::grayscale(batch)) << "\n";
}
