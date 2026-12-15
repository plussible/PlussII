#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Three boxes as [3, 4] corners (x1, y1, x2, y2): A and B overlap a lot, C is far away.
pluss::Series boxes3() {
  return pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
}

// How sure a detector is of each of the three boxes.
pluss::Series scores3() { return pluss::make_series({0.8f, 0.9f, 0.7f}); }

int main() {
  // With one group for all boxes it is nms.
  const auto one = pluss::series::zeros({3}, pluss::ScalarType::Int64);
  std::cout << insight::ops::batched_nms(boxes3(), scores3(), one, 0.5).equal(insight::ops::nms(boxes3(), scores3(), 0.5)) << "\n";
}
