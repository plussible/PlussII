#include <pluss/ai/insight.h>

#include <cstdint>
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
  // A colour for the picture's three channels, here yellow, and its boxes from a detector's result.
  const auto canvas = pluss::series::zeros({3, 6, 10}, pluss::ScalarType::UInt8);
  const auto boxes = pluss::make_series({1.0f, 1.0f, 9.0f, 5.0f}).reshape({1, 4});
  const auto out = insight::draw::boxes(canvas, boxes, {.color = {255, 255, 0}, .width = 1});
  for (std::int64_t c = 0; c < 3; ++c) std::cout << "channel " << c << "\n" << art(out.select(0, c).unsqueeze(0));
}
