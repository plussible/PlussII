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
  // The stride is the distance between cell centres, and also the size of a cell.
  std::cout << values(insight::ops::grid_points(1, 2, 8.0)) << "\n";
  std::cout << values(insight::ops::grid_points(1, 2, 32.0)) << "\n";
}
