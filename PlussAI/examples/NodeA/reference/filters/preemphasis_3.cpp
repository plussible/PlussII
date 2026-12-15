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
  const pluss::Series batch = pluss::make_series({1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f}).reshape({2, 3});
  std::cout << values(sonic::preemphasis(batch)) << "\n";
  try {
    sonic::preemphasis(batch.to(pluss::ScalarType::Int16));
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
