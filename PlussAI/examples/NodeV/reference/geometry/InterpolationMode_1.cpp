#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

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
  // The four modes on the same 2 x 3 picture, enlarged to 4 x 6.
  const auto small = numbers().slice(1, 0, 2).slice(2, 0, 3);
  const std::vector<std::pair<std::string, insight::InterpolationMode>> modes{
      {"Nearest", insight::InterpolationMode::Nearest}, {"NearestExact", insight::InterpolationMode::NearestExact},
      {"Bilinear", insight::InterpolationMode::Bilinear}, {"Bicubic", insight::InterpolationMode::Bicubic}};
  for (const auto& [name, mode] : modes) {
    std::cout << name << ": " << values(insight::resize(small, {4, 6}, {.mode = mode}).select(1, 1)) << "\n";
  }
}
