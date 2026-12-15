#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Without scale the numbers are only converted: 200 stays 200.
  const auto as_float = insight::to_dtype(pixels(), pluss::ScalarType::Float32);
  std::cout << values(as_float) << "\n";
  // With scale the range follows the type: UInt8 0..255 becomes Float32 0..1.
  std::cout << values(insight::to_dtype(pixels(), pluss::ScalarType::Float32, true)) << "\n";
}
