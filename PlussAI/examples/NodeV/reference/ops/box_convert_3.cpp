#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // No boxes in, no boxes out.
  const auto none = pluss::series::zeros({0, 4}, pluss::ScalarType::Float32);
  std::cout << shape(insight::ops::box_convert(none, insight::ops::BoxFormat::Xyxy, insight::ops::BoxFormat::Xywh)) << "\n";
}
