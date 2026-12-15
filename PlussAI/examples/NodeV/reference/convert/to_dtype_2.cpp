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
  // Float32 0..1 back to UInt8: with scale the whole 0..255 range is used.
  const auto unit = pluss::make_series({0.0f, 0.25f, 0.5f, 1.0f}).reshape({1, 2, 2});
  std::cout << values(insight::to_dtype(unit, pluss::ScalarType::UInt8, true)) << "\n";
  // Without it the values are cut to integers: 0.25 becomes 0.
  std::cout << values(insight::to_dtype(unit, pluss::ScalarType::UInt8)) << "\n";
}
