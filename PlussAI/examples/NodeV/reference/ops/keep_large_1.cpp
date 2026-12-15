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
  // Positions of the boxes at least 5 pixels wide and tall.
  const auto boxes = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 0.0f, 0.0f, 3.0f, 10.0f, 5.0f, 5.0f, 12.0f, 11.0f}).reshape({3, 4});
  std::cout << values(insight::ops::keep_large(boxes, 5.0)) << "\n";
}
