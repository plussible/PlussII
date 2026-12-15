#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // A wider window smooths the slope around a single step.
  const pluss::Series step = pluss::make_series({0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f});
  for (const std::int64_t window : {3, 5, 7}) {
    std::cout << window << ": " << values(sonic::deltas(step, window)) << "\n";
  }
}
