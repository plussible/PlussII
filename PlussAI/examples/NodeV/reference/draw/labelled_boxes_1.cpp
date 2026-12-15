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
  // A box with a name: a tag of the box's colour above it, with the name in black or white, whichever reads better.
  const auto canvas = pluss::series::zeros({1, 24, 40}, pluss::ScalarType::UInt8);
  const auto boxes = pluss::make_series({4.0f, 12.0f, 36.0f, 22.0f}).reshape({1, 4});
  std::cout << art(insight::draw::labelled_boxes(canvas, boxes, {"cat"}));
}
