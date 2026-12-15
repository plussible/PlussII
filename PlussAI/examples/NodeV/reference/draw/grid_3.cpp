#include <pluss/ai/insight.h>

#include <iomanip>
#include <iostream>
#include <sstream>

namespace insight = pluss::ai::insight;

// Channel `channel` of a picture as rows of numbers.
std::string rows(const pluss::Series& image, std::int64_t channel = 0) {
  const auto plane = image.select(0, channel).to(pluss::ScalarType::Float32).contiguous();
  const auto v = plane.flatten().items<float>();
  std::ostringstream out;
  for (std::int64_t r = 0; r < plane.size(0); ++r) {
    for (std::int64_t c = 0; c < plane.size(1); ++c) out << std::setw(4) << static_cast<int>(v[r * plane.size(1) + c]);
    out << "\n";
  }
  return out.str();
}

int main() {
  // padding and fill: no gap, then a white one of 1 pixel.
  const auto pictures = pluss::series::full({2, 1, 2, 2}, 100.0, pluss::ScalarType::UInt8);
  std::cout << rows(insight::draw::grid(pictures, 2, 0));
  std::cout << rows(insight::draw::grid(pictures, 2, 1, 255.0));
}
