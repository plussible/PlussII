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
  // Nearest and NearestExact differ when the sizes do not divide evenly.
  const auto row = pluss::series::arange(0, 5, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 1, 5}).to(pluss::ScalarType::UInt8);
  std::cout << "Nearest      " << values(insight::resize(row, {1, 3}, {.mode = insight::InterpolationMode::Nearest})) << "\n";
  std::cout << "NearestExact " << values(insight::resize(row, {1, 3}, {.mode = insight::InterpolationMode::NearestExact})) << "\n";
}
