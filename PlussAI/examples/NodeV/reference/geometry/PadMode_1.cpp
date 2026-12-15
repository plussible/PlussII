#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // The four ways of filling new pixels, one column added on each side of a 1 x 3 row.
  const auto row = pluss::make_series({1.0f, 2.0f, 3.0f}).reshape({1, 1, 3});
  const std::vector<std::pair<std::string, insight::PadMode>> modes{
      {"Constant", insight::PadMode::Constant}, {"Reflect", insight::PadMode::Reflect},
      {"Replicate", insight::PadMode::Replicate}, {"Circular", insight::PadMode::Circular}};
  for (const auto& [name, mode] : modes) std::cout << name << ": " << values(insight::pad(row, {1, 1, 0, 0}, mode)) << "\n";
}
