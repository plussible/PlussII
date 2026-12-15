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
  const pluss::Series ramp = pluss::make_series({0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f});

  std::cout << values(sonic::deltas(ramp)) << "\n";
}
