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
  // y[t] = 0.5 x[t] + 0.5 x[t-1]: the average of two neighbours.
  const pluss::Series wave = pluss::make_series({1.0f, 0.0f, 1.0f, 0.0f, 1.0f});
  std::cout << values(sonic::lfilter(wave, {1.0, 0.0}, {0.5, 0.5})) << "\n";

  // y[t] = x[t] + 0.5 y[t-1]: what went before fades.
  const pluss::Series impulse = pluss::make_series({1.0f, 0.0f, 0.0f, 0.0f, 0.0f});
  std::cout << values(sonic::lfilter(impulse, {1.0, -0.5}, {1.0, 0.0})) << "\n";
}
