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
  // The mask says which pixels; the style says what colour. Here the pixels whose number is below 10.
  const auto canvas = pluss::series::zeros({1, 4, 6}, pluss::ScalarType::UInt8);
  const auto mask = pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({4, 6}).lt(10.0);
  std::cout << rows(insight::draw::paint(canvas, mask));
}
