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
  const pluss::Series x = pluss::make_series({0.0f, 0.01f, 1.0f, 100.0f});

  std::cout << "relative to 100 " << values(sonic::to_db(x, 2.0, 100.0)) << "\n";
  std::cout << "floor 0.01      " << values(sonic::to_db(x, 2.0, 1.0, 0.01)) << "\n";
}
