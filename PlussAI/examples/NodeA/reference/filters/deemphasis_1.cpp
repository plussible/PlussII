#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  const pluss::Series impulse = pluss::make_series({1.0f, 0.0f, 0.0f, 0.0f, 0.0f});

  std::cout << values(sonic::deemphasis(impulse)) << "\n";
  std::cout << values(sonic::deemphasis(impulse, 0.5)) << "\n";
}
