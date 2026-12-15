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
  // The integer types use their whole range, so UInt8 and UInt16 convert by a factor of 257.
  const auto wide = insight::to_dtype(pixels(), pluss::ScalarType::UInt16, true);
  std::cout << values(wide) << "\n";
  std::cout << "back: " << values(insight::to_dtype(wide, pluss::ScalarType::UInt8, true)) << "\n";
}
