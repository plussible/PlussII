#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Three boxes as [3, 4] corners (x1, y1, x2, y2): A and B overlap a lot, C is far away.
pluss::Series boxes3() {
  return pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // One minus the overlap of each predicted box with its own target.
  const auto predicted = boxes3();
  const auto target = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 5.0f, 5.0f, 15.0f, 15.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
  std::cout << values(insight::ops::box_loss(predicted, target)) << "\n";
}
