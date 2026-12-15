#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Three boxes as [3, 4] corners (x1, y1, x2, y2): A and B overlap a lot, C is far away.
pluss::Series boxes3() {
  return pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
}

// How sure a detector is of each of the three boxes.
pluss::Series scores3() { return pluss::make_series({0.8f, 0.9f, 0.7f}); }

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // A and B overlap a lot, but if they are different classes both are kept.
  const auto same = pluss::make_series({0, 0, 1}).to(pluss::ScalarType::Int64);
  const auto different = pluss::make_series({0, 1, 1}).to(pluss::ScalarType::Int64);
  std::cout << "same class       " << values(insight::ops::batched_nms(boxes3(), scores3(), same, 0.5)) << "\n";
  std::cout << "different class  " << values(insight::ops::batched_nms(boxes3(), scores3(), different, 0.5)) << "\n";
}
