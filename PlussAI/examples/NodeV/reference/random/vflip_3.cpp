#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The boxes as corner values, with the size of the picture they belong to.
std::string show_boxes(const insight::Boxes& b) {
  return pluss::tils::OutputEngine::join(b.xyxy.to(pluss::ScalarType::Float32).flatten().items<float>(), " ") + " in " +
         std::to_string(b.height) + " x " + std::to_string(b.width);
}

int main() {
  // A picture and its boxes with one seed are flipped together or not at all.
  const insight::Boxes top_left{pluss::make_series({0.0f, 0.0f, 2.0f, 1.0f}).reshape({1, 4}), 4, 6};
  for (const std::uint64_t seed : {1, 2, 3, 4}) {
    const bool flipped = !insight::random::vflip(numbers(), 0.5, seed).equal(numbers());
    std::cout << "seed " << seed << ": picture flipped " << flipped << ", " << show_boxes(insight::random::vflip(top_left, 0.5, seed)) << "\n";
  }
}
