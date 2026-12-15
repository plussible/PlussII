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
  // All coefficients are divided by a[0]; `clip` holds the result to -1..1.
  const pluss::Series wave = pluss::make_series({1.0f, 1.0f, 1.0f});
  std::cout << values(sonic::lfilter(wave, {2.0, -1.0}, {2.0, 0.0})) << "\n";
  std::cout << values(sonic::lfilter(wave, {1.0, -0.5}, {1.0, 0.0}, true)) << "\n";
}
