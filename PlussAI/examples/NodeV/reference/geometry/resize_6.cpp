#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The boxes of a picture of 4 x 6 pixels: one from (1, 1) to (4, 3).
insight::Boxes boxes_of() {
  return insight::Boxes{pluss::make_series({1.0f, 1.0f, 4.0f, 3.0f}).reshape({1, 4}), 4, 6};
}

// The boxes as corner values, with the size of the picture they belong to.
std::string show_boxes(const insight::Boxes& b) {
  return pluss::tils::OutputEngine::join(b.xyxy.to(pluss::ScalarType::Float32).flatten().items<float>(), " ") + " in " +
         std::to_string(b.height) + " x " + std::to_string(b.width);
}

int main() {
  // Boxes follow: the picture goes from 4 x 6 to 8 x 12, so every coordinate doubles.
  std::cout << show_boxes(boxes_of()) << "\n";
  std::cout << show_boxes(insight::resize(boxes_of(), {8, 12})) << "\n";
  std::cout << show_boxes(insight::resize(boxes_of(), 8)) << "\n";
}
