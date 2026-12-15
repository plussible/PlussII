#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Three boxes as [3, 4] corners (x1, y1, x2, y2): A and B overlap a lot, C is far away.
pluss::Series boxes3() {
  return pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
}

int main() {
  // What is really there has no scores: the field is left empty.
  insight::ops::Objects truth{boxes3(), pluss::make_series({1, 1, 2}).to(pluss::ScalarType::Int64), {}};
  std::cout << "scores defined: " << truth.scores.defined() << "\n";
}
