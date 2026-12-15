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
  const pluss::Series wave = pluss::make_series({1.0f, 1.0f, 1.0f, 1.0f, 1.0f});

  // Each sample less 0.97 of the one before: a steady signal almost vanishes.
  std::cout << values(sonic::preemphasis(wave)) << "\n";
  std::cout << values(sonic::preemphasis(wave, 0.5)) << "\n";
  std::cout << values(sonic::preemphasis(wave, 0.0)) << "\n";
}
