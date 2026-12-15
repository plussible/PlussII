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
  const pluss::Series features = pluss::series::ones({4, 8});

  const pluss::Series masked = sonic::mask_frequency(features, {.max_width = 3, .seed = 4});

  for (std::int64_t row = 0; row < 4; ++row) std::cout << values(masked.select(0, row)) << "\n";
}
