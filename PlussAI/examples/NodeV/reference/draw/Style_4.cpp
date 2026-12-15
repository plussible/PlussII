#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // opacity: 1 covers what is underneath, 0 leaves it, in between mixes. Grey 100 under white at three opacities.
  const auto canvas = pluss::series::full({1, 1, 4}, 100.0, pluss::ScalarType::UInt8);
  const insight::draw::Point a{0, 0};
  for (const double opacity : {1.0, 0.5, 0.0}) {
    const auto out = insight::draw::line(canvas, {a, {4, 0}}, {.color = {200}, .opacity = opacity});
    std::cout << "opacity " << opacity << ": " << values(out) << "\n";
  }
}
