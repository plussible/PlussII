#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// The shape as text, e.g. [2, 40, 51].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Applied to each row of a feature matrix; twice for the change of the change.
  const pluss::Series features = pluss::make_series({0.0f, 1.0f, 4.0f, 9.0f, 16.0f, 5.0f, 5.0f, 5.0f, 5.0f, 5.0f}).reshape({2, 5});
  const pluss::Series first = sonic::deltas(features, 3);
  const pluss::Series second = sonic::deltas(first, 3);
  std::cout << shape(first) << "\n" << values(first) << "\n" << values(second) << "\n";
}
