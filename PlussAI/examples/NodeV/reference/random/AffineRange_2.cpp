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
  // Each field alone: a turn of up to 30 degrees, a move of up to a quarter of the width, a scale from 0.5 to 2, a shear of up to 20 degrees.
  const insight::Boxes whole{pluss::make_series({16.0f, 16.0f, 48.0f, 48.0f}).reshape({1, 4}), 64, 64};
  std::cout << "degrees   " << show_boxes(insight::random::affine(whole, {.degrees = 30.0}, {}, 4)) << "\n";
  std::cout << "translate " << show_boxes(insight::random::affine(whole, {.translate = {0.25, 0.25}}, {}, 4)) << "\n";
  std::cout << "scale     " << show_boxes(insight::random::affine(whole, {.scale = {0.5, 2.0}}, {}, 4)) << "\n";
  std::cout << "shear     " << show_boxes(insight::random::affine(whole, {.shear = 20.0}, {}, 4)) << "\n";
}
