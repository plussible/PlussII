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
  // The offsets (dx, dy, dw, dh) that turn the anchor into the box: here a box shifted 2 right and wider.
  const auto anchor = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f}).reshape({1, 4});
  const auto box = pluss::make_series({2.0f, 0.0f, 14.0f, 10.0f}).reshape({1, 4});
  std::cout << values(insight::ops::encode_boxes(box, anchor)) << "\n";
}
