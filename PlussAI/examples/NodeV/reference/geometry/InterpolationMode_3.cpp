#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Masks of class numbers need a nearest mode: smoothing would invent classes that are not there.
  const auto classes = pluss::make_series({0, 0, 4, 4}).reshape({1, 1, 4}).to(pluss::ScalarType::UInt8);
  std::cout << "Nearest  " << values(insight::resize(classes, {1, 8}, {.mode = insight::InterpolationMode::Nearest})) << "\n";
  std::cout << "Bilinear " << values(insight::resize(classes, {1, 8}, {.mode = insight::InterpolationMode::Bilinear})) << "\n";
}
