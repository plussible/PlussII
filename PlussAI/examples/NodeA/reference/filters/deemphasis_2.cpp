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
  // It undoes preemphasis made with the same coefficient.
  const pluss::Series wave = pluss::make_series({0.1f, -0.4f, 0.8f, 0.2f});
  const pluss::Series lifted = sonic::preemphasis(wave, 0.9);

  std::cout << values(lifted) << "\n";
  std::cout << values(sonic::deemphasis(lifted, 0.9)) << "\n";
}
