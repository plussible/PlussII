#include <pluss/ai/insight.h>

#include <iomanip>
#include <iostream>
#include <sstream>

namespace insight = pluss::ai::insight;

// A mask of 4 x 6 pixels with three separate objects (two of them touch at a corner).
pluss::Series blobs() {
  return pluss::make_series({1, 1, 0, 0, 0, 0,
                             1, 1, 0, 0, 1, 1,
                             0, 0, 0, 0, 1, 1,
                             0, 0, 1, 1, 0, 0}).reshape({4, 6}).to(pluss::ScalarType::UInt8);
}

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
  // Own colours and full opacity: the first mask red, the second blue.
  const auto canvas = pluss::series::zeros({3, 4, 6}, pluss::ScalarType::UInt8);
  const auto objects = insight::ops::connected_components(blobs());
  const auto masks = pluss::series::pile({objects.eq(1), objects.eq(3)}, 0);
  const auto out = insight::draw::masks(canvas, masks, 1.0, {{255, 0, 0}, {0, 0, 255}});
  std::cout << "red\n" << rows(out, 0) << "blue\n" << rows(out, 2);
}
