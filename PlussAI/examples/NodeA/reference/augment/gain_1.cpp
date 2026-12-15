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
  const pluss::Series wave = pluss::make_series({0.25f, -0.5f});

  std::cout << values(sonic::gain(wave, 6.0)) << "\n";
  std::cout << values(sonic::gain(wave, -20.0)) << "\n";
  std::cout << values(sonic::gain(wave, 0.0)) << "\n";
}
