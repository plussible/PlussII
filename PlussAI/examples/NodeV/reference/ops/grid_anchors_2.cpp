#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Several ratios (height over width) and sizes (the square root of the area) give a box of each kind per cell.
  const auto anchors = insight::ops::grid_anchors(1, 1, 16.0, {16.0, 32.0}, {0.5, 1.0, 2.0});
  std::cout << shape(anchors) << "\n";
  for (std::int64_t i = 0; i < anchors.size(0); ++i) std::cout << values(anchors.select(0, i)) << "\n";
}
