#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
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
  const auto image = numbers();
  for (const std::uint64_t seed : {1, 2, 3}) {
    std::cout << values(insight::random::affine(image, {.degrees = 20.0, .translate = {0.2, 0.2}, .scale = {0.8, 1.2}, .shear = 10.0}, {}, seed)) << "\n";
  }
}
