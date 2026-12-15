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
  // Scale about the middle: 2 enlarges, 0.5 shrinks.
  const auto image = pluss::series::arange(0, 16, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 4}).to(pluss::ScalarType::UInt8);
  std::cout << values(insight::affine(image, 0.0, {0.0, 0.0}, 2.0, {0.0, 0.0})) << "\n";
  std::cout << values(insight::affine(image, 0.0, {0.0, 0.0}, 0.5, {0.0, 0.0})) << "\n";
}
