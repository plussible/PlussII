#include <pluss/ai/insight.h>
#include <pluss/tils.h>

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
  // One anchor per cell for one size and one ratio: a 2 x 2 grid gives 4 boxes.
  const auto anchors = insight::ops::grid_anchors(2, 2, 16.0, {16.0}, {1.0});
  std::cout << shape(anchors) << "\n" << values(anchors) << "\n";
}
