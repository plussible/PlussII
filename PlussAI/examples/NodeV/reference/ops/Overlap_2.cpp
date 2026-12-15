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
  // Plain gives 0 for every pair that does not touch; the others still tell which pair is closer.
  const auto a = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f}).reshape({1, 4});
  const auto candidates = pluss::make_series({20.0f, 0.0f, 30.0f, 10.0f, 50.0f, 0.0f, 60.0f, 10.0f}).reshape({2, 4});
  std::cout << "Plain       " << values(insight::ops::box_iou(a, candidates)) << "\n";
  std::cout << "Generalized " << values(insight::ops::box_iou(a, candidates, insight::ops::Overlap::Generalized)) << "\n";
}
