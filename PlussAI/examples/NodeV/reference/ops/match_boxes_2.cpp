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
  // -1 is background, -2 is left out of the loss: overlaps between the two thresholds.
  const auto overlaps = pluss::make_series({0.9f, 0.45f, 0.2f}).reshape({1, 3});
  std::cout << values(insight::ops::match_boxes(overlaps, 0.5, 0.4, false)) << "\n";
  std::cout << values(insight::ops::match_boxes(overlaps, 0.3, 0.1, false)) << "\n";
}
