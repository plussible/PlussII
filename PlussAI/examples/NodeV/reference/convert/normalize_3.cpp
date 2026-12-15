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
  // Normalizing a batch applies the same channel values to every picture.
  const auto batch = pluss::series::ones({2, 3, 1, 2}, pluss::ScalarType::Float32);
  const auto out = insight::normalize(batch, {0.0, 0.5, 1.0}, {1.0, 1.0, 1.0});
  std::cout << shape(out) << "\n" << values(out) << "\n";
}
