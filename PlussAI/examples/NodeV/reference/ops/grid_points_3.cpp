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
  // On the CPU by default; a platform puts the points where the model is.
  const auto points = insight::ops::grid_points(1, 1, 16.0, pluss::pCPU);
  std::cout << values(points) << " on the CPU " << points.is_cpu() << "\n";
}
