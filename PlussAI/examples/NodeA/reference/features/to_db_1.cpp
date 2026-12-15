#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  const pluss::Series values_in = pluss::make_series({0.001f, 0.1f, 1.0f, 10.0f, 100.0f});

  std::cout << "energies   " << values(sonic::to_db(values_in)) << "\n";
  std::cout << "magnitudes " << values(sonic::to_db(values_in, 1.0)) << "\n";
}
