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
  const auto canvas = pluss::series::zeros({1, 8, 12}, pluss::ScalarType::UInt8);
  // A concave shape (an arrow head) and one that crosses itself (an hourglass): a point is inside when a ray from it crosses the outline an odd number of times.
  std::cout << art(insight::draw::polygon(canvas, {{0, 0}, {12, 4}, {0, 8}, {4, 4}}));
  std::cout << "\n";
  std::cout << art(insight::draw::polygon(canvas, {{0, 0}, {12, 8}, {12, 0}, {0, 8}}));
}
