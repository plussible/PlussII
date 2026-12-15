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
  // The defaults change nothing.
  const insight::Boxes whole{pluss::make_series({16.0f, 16.0f, 48.0f, 48.0f}).reshape({1, 4}), 64, 64};
  std::cout << show_boxes(insight::random::affine(whole, {}, {}, 4)) << "\n";
}
