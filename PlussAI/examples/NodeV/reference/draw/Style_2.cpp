#include <pluss/ai/insight.h>

#include <cstdint>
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
  // color: one value for every channel, or one for each. A red rectangle on a black picture of three channels.
  const auto canvas = pluss::series::zeros({3, 2, 4}, pluss::ScalarType::UInt8);
  const auto out = insight::draw::polygon(canvas, {{0, 0}, {2, 0}, {2, 2}, {0, 2}}, {.color = {255, 0, 0}});
  for (std::int64_t c = 0; c < 3; ++c) std::cout << "channel " << c << "\n" << rows(out, c);
}
