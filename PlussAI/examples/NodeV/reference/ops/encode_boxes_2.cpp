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
  // weights scale the four offsets, as many detectors do to balance their losses.
  const auto anchor = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f}).reshape({1, 4});
  const auto box = pluss::make_series({2.0f, 0.0f, 14.0f, 10.0f}).reshape({1, 4});
  std::cout << values(insight::ops::encode_boxes(box, anchor, {10.0, 10.0, 5.0, 5.0})) << "\n";
}
