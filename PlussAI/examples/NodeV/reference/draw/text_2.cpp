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
  // scale makes every pixel of a letter a block; a newline starts a new line.
  const auto canvas = pluss::series::zeros({1, 20, 24}, pluss::ScalarType::UInt8);
  std::cout << art(insight::draw::text(canvas, "A\nB", {1, 1}, {}, 1));
  std::cout << "\n";
  std::cout << art(insight::draw::text(canvas, "A", {1, 1}, {}, 2));
}
