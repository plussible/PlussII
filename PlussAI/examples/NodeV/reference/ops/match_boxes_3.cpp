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
  // keep_best: the target also takes the anchor that overlaps it most, even when that is low.
  const auto overlaps = pluss::make_series({0.3f, 0.2f, 0.1f}).reshape({1, 3});
  std::cout << "keep_best    " << values(insight::ops::match_boxes(overlaps, 0.5, 0.4, true)) << "\n";
  std::cout << "not kept     " << values(insight::ops::match_boxes(overlaps, 0.5, 0.4, false)) << "\n";
}
