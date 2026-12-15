#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <array>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Another centre, and the bilinear mode.
  const auto image = numbers().slice(2, 0, 4);
  std::cout << values(insight::rotate(image, 90.0, {.center = std::array<double, 2>{1.0, 1.0}})) << "\n";
  std::cout << values(insight::rotate(image, 30.0, {.mode = insight::InterpolationMode::Bilinear})) << "\n";
}
