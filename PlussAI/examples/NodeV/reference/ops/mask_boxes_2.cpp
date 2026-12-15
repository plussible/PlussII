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
  // An empty mask has a box of zeros.
  const auto empty = pluss::series::zeros({1, 4, 6}, pluss::ScalarType::Bool);
  std::cout << values(insight::ops::mask_boxes(empty)) << "\n";
}
