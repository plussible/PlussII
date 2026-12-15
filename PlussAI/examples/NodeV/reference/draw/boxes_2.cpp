#include <pluss/ai/insight.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Channel 0 of a picture as characters: # where the value is above 0, . elsewhere.
std::string art(const pluss::Series& image) {
  const auto plane = image.select(0, 0).to(pluss::ScalarType::Float32).contiguous();
  const auto v = plane.flatten().items<float>();
  std::string out;
  for (std::int64_t r = 0; r < plane.size(0); ++r) {
    for (std::int64_t c = 0; c < plane.size(1); ++c) out += v[r * plane.size(1) + c] > 0 ? '#' : '.';
    out += "\n";
  }
  return out;
}

int main() {
  // width 0 fills, and several boxes are drawn in one call.
  const auto canvas = pluss::series::zeros({1, 10, 14}, pluss::ScalarType::UInt8);
  const auto boxes = pluss::make_series({0.0f, 0.0f, 5.0f, 4.0f, 7.0f, 5.0f, 14.0f, 10.0f}).reshape({2, 4});
  std::cout << art(insight::draw::boxes(canvas, boxes, {.width = 0}));
}
