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
  // A box with no width or height has area 0, as a box cut away by a transform does.
  const auto flat = pluss::make_series({5.0f, 5.0f, 5.0f, 9.0f, 0.0f, 0.0f, 2.0f, 3.0f}).reshape({2, 4});
  std::cout << values(insight::ops::box_area(flat)) << "\n";
}
