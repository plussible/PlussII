#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <array>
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
  // The same weights must be used both ways.
  const std::array<double, 4> weights{10.0, 10.0, 5.0, 5.0};
  const auto offsets = insight::ops::encode_boxes(boxes3(), boxes3().slice(0, 0, 1).expand({3, 4}).contiguous(), weights);
  std::cout << values(insight::ops::decode_boxes(offsets, boxes3().slice(0, 0, 1).expand({3, 4}).contiguous(), weights)) << "\n";
}
