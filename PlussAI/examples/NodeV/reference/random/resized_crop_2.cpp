#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The boxes as corner values, with the size of the picture they belong to.
std::string show_boxes(const insight::Boxes& b) {
  return pluss::tils::OutputEngine::join(b.xyxy.to(pluss::ScalarType::Float32).flatten().items<float>(), " ") + " in " +
         std::to_string(b.height) + " x " + std::to_string(b.width);
}

int main() {
  // A box in the middle of a 64 x 64 picture, as the boxes see the same random window.
  const insight::Boxes whole{pluss::make_series({24.0f, 24.0f, 40.0f, 40.0f}).reshape({1, 4}), 64, 64};
  for (const std::uint64_t seed : {1, 2, 3}) {
    std::cout << show_boxes(insight::random::resized_crop(whole, {32, 32}, {}, {}, seed)) << "\n";
  }
}
