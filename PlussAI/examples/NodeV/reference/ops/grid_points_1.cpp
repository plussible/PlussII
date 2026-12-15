#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // The centres of a 2 x 3 grid of cells 16 pixels apart: [6, 2] as (x, y), row by row.
  const auto points = insight::ops::grid_points(2, 3, 16.0);
  std::cout << shape(points) << "\n" << values(points) << "\n";
}
