#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The boxes as corner values, with the size of the picture they belong to.
std::string show_boxes(const insight::Boxes& b) {
  return pluss::tils::OutputEngine::join(b.xyxy.to(pluss::ScalarType::Float32).flatten().items<float>(), " ") + " in " +
         std::to_string(b.height) + " x " + std::to_string(b.width);
}

int main() {
  // Several boxes in one object.
  const insight::Boxes two{pluss::make_series({0.0f, 0.0f, 2.0f, 2.0f, 3.0f, 1.0f, 6.0f, 4.0f}).reshape({2, 4}), 4, 6};
  std::cout << show_boxes(insight::vflip(two)) << "\n";
}
