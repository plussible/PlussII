#include <pluss/ai/insight.h>

#include <iostream>
#include <string>
#include <vector>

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
  const auto canvas = pluss::series::zeros({1, 8, 12}, pluss::ScalarType::UInt8);
  // width: 0 fills the shape; a positive width draws the outline that thick, along the shape's edge (half on each side).
  const std::vector<insight::draw::Point> square{{1, 1}, {9, 1}, {9, 7}, {1, 7}};
  std::cout << "filled\n" << art(insight::draw::polygon(canvas, square));
  std::cout << "width 1\n" << art(insight::draw::polygon(canvas, square, {.width = 1}));
  std::cout << "width 2\n" << art(insight::draw::polygon(canvas, square, {.width = 2}));
}
